#include "../Inc/scheduler.h"
#include "../Inc/sched_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "app_log.h"
#include <string.h>

typedef struct {
    TaskHandle_t handle;
    uint32_t Q;              /* Server budget in ticks */
    uint32_t P;              /* Server period in ticks */
    int32_t q;               /* Current budget in ticks */
    TickType_t d;            /* Current absolute deadline */
    UBaseType_t normal_prio; /* Registered priority */
    uint8_t throttled;       /* Status flag */
} cbs_server_t;

static cbs_server_t cbs_servers[MAX_SCHED_TASKS];
static int cbs_server_count = 0;
static uint8_t cbs_running = 0;

/* Task that was running when the most recent SysTick fired. Sampled from
 * vApplicationTickHook() (ISR context, BEFORE the context switch to the
 * Sched_Daemon), so it identifies the real application task that consumed the
 * last tick of CPU — NOT the high-priority daemon. Charging this handle is what
 * makes CBS budget accounting actually work. */
static volatile TaskHandle_t cbs_running_at_tick = NULL;

void cbs_note_running(TaskHandle_t handle)
{
    cbs_running_at_tick = handle;
}

void cbs_init(void)
{
    cbs_server_count = 0;
    cbs_running = 0;
}

int cbs_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us)
{
    if (cbs_server_count >= MAX_SCHED_TASKS) return -1;
    
    cbs_servers[cbs_server_count].handle = handle;
    cbs_servers[cbs_server_count].P = pdMS_TO_TICKS(period_ms);
    if (cbs_servers[cbs_server_count].P == 0) {
        cbs_servers[cbs_server_count].P = 1;
    }
    
    /* Convert WCET from microseconds to ticks (1 tick = 1ms at 1000Hz tick rate) */
    uint32_t budget_ticks = (wcet_us + 999) / 1000;
    if (budget_ticks == 0) {
        budget_ticks = 1;
    }
    cbs_servers[cbs_server_count].Q = budget_ticks;
    cbs_servers[cbs_server_count].q = (int32_t)budget_ticks;
    cbs_servers[cbs_server_count].d = 0;
    
    /* Save current priority as the normal priority to restore to */
    cbs_servers[cbs_server_count].normal_prio = uxTaskPriorityGet(handle);
    cbs_servers[cbs_server_count].throttled = 0;
    
    LOG_DEBUG("[SCHED] CBS registered task %s: Budget = %u ticks, Period = %u ticks, Prio = %d\r\n",
           pcTaskGetName(handle), (unsigned)budget_ticks, (unsigned)cbs_servers[cbs_server_count].P, (int)cbs_servers[cbs_server_count].normal_prio);
           
    cbs_server_count++;
    return 0;
}

int cbs_start(void)
{
    if (cbs_server_count == 0) return 0;
    TickType_t now = xTaskGetTickCount();
    for (int i = 0; i < cbs_server_count; i++) {
        cbs_servers[i].q = (int32_t)cbs_servers[i].Q;
        cbs_servers[i].d = now + cbs_servers[i].P;
        cbs_servers[i].throttled = 0;
        /* Ensure normal priority is applied initially */
        vTaskPrioritySet(cbs_servers[i].handle, cbs_servers[i].normal_prio);
    }
    cbs_running = 1;
    LOG_DEBUG("[SCHED] CBS isolation scheduler started with %d tasks\r\n", cbs_server_count);
    return 0;
}

void cbs_periodic_update(void)
{
    if (!cbs_running || cbs_server_count == 0) return;

    TickType_t now = xTaskGetTickCount();

    /* 1) Check for replenishment (deadline reached) */
    for (int i = 0; i < cbs_server_count; i++) {
        if ((TickType_t)(now - cbs_servers[i].d) < (TickType_t)(portMAX_DELAY / 2)) {
            /* Replenish budget */
            cbs_servers[i].q = (int32_t)cbs_servers[i].Q;
            cbs_servers[i].d = cbs_servers[i].d + cbs_servers[i].P;
            
            /* Unthrottle if throttled */
            if (cbs_servers[i].throttled) {
                cbs_servers[i].throttled = 0;
                vTaskPrioritySet(cbs_servers[i].handle, cbs_servers[i].normal_prio);
                LOG_DEBUG("[SCHED] CBS Replenished task %s, priority restored to %d\r\n",
                       pcTaskGetName(cbs_servers[i].handle), (int)cbs_servers[i].normal_prio);
            }
        }
    }

    /* 2) Decrement budget of the task that actually consumed the last tick.
     * Sampled in the tick hook before the switch to this daemon (see
     * cbs_running_at_tick) — using xTaskGetCurrentTaskHandle() here would always
     * return the daemon itself and never charge any application task. */
    TaskHandle_t running_task = cbs_running_at_tick;
    if (running_task != NULL) {
        for (int i = 0; i < cbs_server_count; i++) {
            if (cbs_servers[i].handle == running_task && !cbs_servers[i].throttled) {
                cbs_servers[i].q--;
                if (cbs_servers[i].q <= 0) {
                    /* Budget exhausted! Throttle the task by setting its priority to idle */
                    cbs_servers[i].throttled = 1;
                    vTaskPrioritySet(cbs_servers[i].handle, tskIDLE_PRIORITY);
                    LOG_DEBUG("[SCHED] CBS Budget Exhausted for task %s! Throttled to priority %d\r\n",
                           pcTaskGetName(cbs_servers[i].handle), (int)tskIDLE_PRIORITY);
                }
                break;
            }
        }
    }
}

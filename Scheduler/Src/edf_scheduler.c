#include "../Inc/scheduler.h"
#include "../Inc/sched_config.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "app_log.h"
#include <string.h>
#include <stdlib.h>

typedef struct {
    TaskHandle_t handle;
    uint32_t period_ticks;
    TickType_t last_release_tick;
    TickType_t next_release_tick;
} edf_task_t;

static edf_task_t edf_tasks[MAX_SCHED_TASKS];
static int edf_task_count = 0;
static uint8_t edf_running = 0;

void edf_init(void)
{
    edf_task_count = 0;
    edf_running = 0;
}

int edf_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us)
{
    (void)wcet_us;
    if (edf_task_count >= MAX_SCHED_TASKS) return -1;
    edf_tasks[edf_task_count].handle = handle;
    edf_tasks[edf_task_count].period_ticks = pdMS_TO_TICKS(period_ms);
    if (edf_tasks[edf_task_count].period_ticks == 0) {
        edf_tasks[edf_task_count].period_ticks = 1;
    }
    edf_tasks[edf_task_count].last_release_tick = 0;
    edf_tasks[edf_task_count].next_release_tick = 0;
    edf_task_count++;
    return 0;
}

int edf_start(void)
{
    if (edf_task_count == 0) return 0;
    TickType_t now = xTaskGetTickCount();
    for (int i = 0; i < edf_task_count; i++) {
        edf_tasks[i].last_release_tick = now;
        edf_tasks[i].next_release_tick = now + edf_tasks[i].period_ticks;
    }
    edf_running = 1;
    LOG_DEBUG("[SCHED] EDF dynamic scheduler started with %d tasks\r\n", edf_task_count);
    return 0;
}

static int compare_edf(const void *a, const void *b)
{
    const edf_task_t *ta = a;
    const edf_task_t *tb = b;
    TickType_t now = xTaskGetTickCount();
    TickType_t rem_a = ta->next_release_tick - now;
    TickType_t rem_b = tb->next_release_tick - now;
    if (rem_a < rem_b) return -1;
    if (rem_a > rem_b) return 1;
    return 0;
}

void edf_periodic_update(void)
{
    if (!edf_running || edf_task_count == 0) return;

    TickType_t now = xTaskGetTickCount();
    
    /* 1) Update release times of tasks that reached their next period */
    for (int i = 0; i < edf_task_count; i++) {
        /* check if period boundary crossed */
        if ((TickType_t)(now - edf_tasks[i].next_release_tick) < (TickType_t)(portMAX_DELAY / 2)) {
            edf_tasks[i].last_release_tick = edf_tasks[i].next_release_tick;
            edf_tasks[i].next_release_tick = edf_tasks[i].last_release_tick + edf_tasks[i].period_ticks;
        }
    }

    /* 2) Copy and sort tasks by remaining time to deadline (absolute deadline) */
    edf_task_t sorted[MAX_SCHED_TASKS];
    memcpy(sorted, edf_tasks, edf_task_count * sizeof(edf_task_t));
    qsort(sorted, edf_task_count, sizeof(edf_task_t), compare_edf);

    /* 3) Apply priorities dynamically */
    for (int i = 0; i < edf_task_count; i++) {
        /* Earliest deadline gets tskIDLE_PRIORITY + 10 + edf_task_count */
        UBaseType_t prio = (UBaseType_t)(tskIDLE_PRIORITY + 10 + (edf_task_count - i));
        if (uxTaskPriorityGet(sorted[i].handle) != prio) {
            vTaskPrioritySet(sorted[i].handle, prio);
        }
    }
}

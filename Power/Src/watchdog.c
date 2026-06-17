/**
 ******************************************************************************
 * @file    : watchdog.c
 * @brief   : Watchdog Manager (WdgM-like) implementation.
 ******************************************************************************
 */
#include "watchdog.h"
#include "bsp_iwdg.h"
#include "fault.h"
#include "fault_codes.h"
#include "app_log.h"

#include "FreeRTOS.h"
#include "task.h"

/* Supervisor cadence. MUST be larger than the period of every monitored task,
 * and smaller than the IWDG timeout (~2 s). Monitored tasks here run every
 * <= 50 ms, so 500 ms gives a wide safety margin. */
#define WDG_CHECK_PERIOD_MS   500u
#define WDG_SUPERVISOR_PRIO   (configMAX_PRIORITIES - 2)
#define WDG_SUPERVISOR_STACK  256u

typedef struct {
    const char    *name;
    volatile uint32_t counter;   /* incremented by the task each cycle */
    uint32_t       last_seen;     /* snapshot taken by the supervisor */
    uint8_t        used;
} wdg_entry_t;

static wdg_entry_t s_tasks[WDG_MAX_TASKS];
static int         s_task_count = 0;
static uint8_t     s_started    = 0u;

void Watchdog_Init(void)
{
    for (int i = 0; i < (int)WDG_MAX_TASKS; ++i) {
        s_tasks[i].name      = NULL;
        s_tasks[i].counter   = 0u;
        s_tasks[i].last_seen = 0u;
        s_tasks[i].used      = 0u;
    }
    s_task_count = 0;
    s_started    = 0u;
}

int Watchdog_RegisterTask(const char *name)
{
    if (s_task_count >= (int)WDG_MAX_TASKS) {
        return WDG_INVALID_ID;
    }
    int id = s_task_count++;
    s_tasks[id].name      = name;
    s_tasks[id].counter   = 0u;
    s_tasks[id].last_seen = 0u;
    s_tasks[id].used      = 1u;
    return id;
}

void Watchdog_Kick(int id)
{
    if (id >= 0 && id < s_task_count) {
        s_tasks[id].counter++;
    }
}

static void watchdog_supervisor_task(void *argument)
{
    (void)argument;
    TickType_t last_wake = xTaskGetTickCount();

    /* Seed the snapshots so the first check has a baseline. */
    for (int i = 0; i < s_task_count; ++i) {
        s_tasks[i].last_seen = s_tasks[i].counter;
    }

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(WDG_CHECK_PERIOD_MS));

        uint8_t all_alive = 1u;
        for (int i = 0; i < s_task_count; ++i) {
            uint32_t c = s_tasks[i].counter;
            if (c == s_tasks[i].last_seen) {
                /* Task did not check in during the whole window -> stalled. */
                all_alive = 0u;
                LOG_DEBUG("[WDG] Task '%s' STALLED (counter stuck at %lu)\r\n",
                          (s_tasks[i].name ? s_tasks[i].name : "?"),
                          (unsigned long)c);
            }
            s_tasks[i].last_seen = c;
        }

        if (all_alive) {
            /* Healthy: feed the dog. */
            BSP_IWDG_Refresh();
        } else {
            /* A monitored task is hung. Flag it FATAL and STOP refreshing so the
             * IWDG performs a controlled hardware reset within its timeout. */
            Fault_Report(FAULT_WATCHDOG_TASK_STALL, FAULT_SEVERITY_FATAL);
            /* Intentionally no BSP_IWDG_Refresh() here. */
        }
    }
}

void Watchdog_Start(void)
{
    if (s_started) {
        return;
    }
    s_started = 1u;

    BSP_IWDG_Init();   /* start the hardware watchdog (~2 s) */

    if (xTaskCreate(watchdog_supervisor_task, "WDG_Supervisor",
                    WDG_SUPERVISOR_STACK, NULL,
                    WDG_SUPERVISOR_PRIO, NULL) != pdPASS) {
        /* If the supervisor cannot be created, the IWDG (already started) will
         * reset the board shortly — which is the safe outcome. */
        LOG_DEBUG("[WDG] FAILED to create supervisor task!\r\n");
    } else {
        LOG_DEBUG("[WDG] Watchdog manager started (%d tasks, %ums window)\r\n",
                  s_task_count, (unsigned)WDG_CHECK_PERIOD_MS);
    }
}

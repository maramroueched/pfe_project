#include <stdio.h>
#include "app_log.h"
#include <stdlib.h>
#include <math.h>
#include "../Inc/scheduler.h"
#include "../Inc/sched_config.h"
#include "../../Fault/Inc/fault_manager.h"
#include "../../Fault/Inc/fault.h"
#include "../../Fault/Inc/fault_codes.h"

typedef struct {
    TaskHandle_t handle;
    uint32_t period_ms;
    uint32_t wcet_us;
} rm_task_t;

static rm_task_t tasks[MAX_SCHED_TASKS];
static int task_count = 0;

void rm_init(void)
{
    task_count = 0;
}

int rm_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us)
{
    if (task_count >= MAX_SCHED_TASKS) return -1;
    tasks[task_count].handle = handle;
    tasks[task_count].period_ms = period_ms;
    tasks[task_count].wcet_us = wcet_us;
    task_count++;
    return 0;
}

static int compare_period(const void *a, const void *b)
{
    const rm_task_t *ta = a;
    const rm_task_t *tb = b;
    if (ta->period_ms < tb->period_ms) return -1;
    if (ta->period_ms > tb->period_ms) return 1;
    return 0;
}

/* Start RM scheduler: perform utilization test and set static priorities */
int rm_start(void)
{
    if (task_count == 0) return 0;

    /* Compute utilization U = sum(Ci/Ti) */
    double U = 0.0;
    for (int i = 0; i < task_count; ++i) {
        double Ci = (double)tasks[i].wcet_us / 1e6;
        double Ti = (double)tasks[i].period_ms / 1000.0;
        U += Ci / Ti;
    }

    double n = (double)task_count;
    double bound = n * (pow(2.0, 1.0 / n) - 1.0);

    LOG_DEBUG("[SCHED] RM utilization U = %.4f (Bound = %.4f)\r\n", U, bound);

    if (U > bound) {
        /* Admission test failed */
        LOG_DEBUG("[SCHED] RM Admission Test Failed! U = %.4f > Bound = %.4f\r\n", U, bound);
        Fault_Report(FAULT_SCHEDULER_ADMISSION_FAIL, FAULT_SEVERITY_FATAL);
        return -1;
    }

    /* Assign priorities: shorter period -> higher priority.
     * We base priorities at osPriorityNormal (FreeRTOS native = 24) so that
     * RM tasks are always scheduled above the idle/default infrastructure
     * tasks (which must run at osPriorityBelowNormal = 20 or lower). */
    rm_task_t sorted[MAX_SCHED_TASKS];
    for (int i = 0; i < task_count; ++i) sorted[i] = tasks[i];
    qsort(sorted, task_count, sizeof(rm_task_t), compare_period);

    /* RM base priority in FreeRTOS native units.
     * osPriorityNormal maps to (tskIDLE_PRIORITY + 24) for CMSIS-RTOS2
     * with configMAX_PRIORITIES = 56. */
    const UBaseType_t RM_BASE_PRIO = (UBaseType_t)(tskIDLE_PRIORITY + 24u);

    /* Highest priority value assigned to shortest period task */
    for (int i = 0; i < task_count; ++i) {
        /* sorted[0] = shortest period -> highest prio = RM_BASE_PRIO + (task_count - 1) */
        UBaseType_t prio = RM_BASE_PRIO + (UBaseType_t)(task_count - 1 - i);
        vTaskPrioritySet(sorted[i].handle, prio);
        LOG_DEBUG("[SCHED] RM Set Task %s priority to %d\r\n", pcTaskGetName(sorted[i].handle), (int)prio);
    }

    return 0;
}

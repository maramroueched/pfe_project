#include "../Inc/scheduler.h"
#include "../Inc/sched_config.h"
#include "../../Config/app_config.h"
#include "../../Config/task_priorities.h"
#include <stdio.h>
#include <string.h>

/* Internal backend entry points. */
void rm_init(void);
int rm_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int rm_start(void);

void edf_init(void);
int edf_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int edf_start(void);
void edf_periodic_update(void);

void cbs_init(void);
int cbs_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int cbs_start(void);
void cbs_periodic_update(void);

static scheduler_mode_t current_mode = SCHEDULER_MODE_RM;

void Scheduler_SetMode(scheduler_mode_t mode)
{
    current_mode = mode;
}

scheduler_mode_t Scheduler_GetMode(void)
{
    return current_mode;
}

void Scheduler_Init(void)
{
    /* Map app_config policy selectors to runtime mode */
#if defined(SCHED_POLICY_EDF) && SCHED_POLICY_EDF
    current_mode = SCHEDULER_MODE_EDF;
#elif defined(SCHED_POLICY_CBS) && SCHED_POLICY_CBS
    current_mode = SCHEDULER_MODE_CBS;
#else
    current_mode = SCHEDULER_MODE_RM;
#endif

    printf("[SCHED] Scheduler_Init. Mode selected: %d\r\n", (int)current_mode);

    switch (current_mode) {
    case SCHEDULER_MODE_RM:
        rm_init();
        break;
    case SCHEDULER_MODE_EDF:
        edf_init();
        break;
    case SCHEDULER_MODE_CBS:
        cbs_init();
        break;
    }

#if defined(ENABLE_SCHEDULER_MONITOR) && ENABLE_SCHEDULER_MONITOR
    wcet_monitor_init();
#endif
}

static int get_task_id_by_name(const char *name)
{
    if (strcmp(name, DETECTEUR_PLUIE_TASK_NAME) == 0) return TASK_DETECTEUR_PLUIE;
    if (strcmp(name, VERROUILLAGE_TASK_NAME) == 0)    return TASK_VERROUILLAGE;
    if (strcmp(name, HEADLIGHT_TASK_NAME) == 0)       return TASK_HEADLIGHT;
    if (strcmp(name, LIGHTING_TASK_NAME) == 0)        return TASK_LIGHTING;
    if (strcmp(name, INDICATOR_TASK_NAME) == 0)       return TASK_INDICATOR;
    if (strcmp(name, HORN_TASK_NAME) == 0)            return TASK_HORN;
    return -1;
}

int Scheduler_RegisterTask(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us)
{
    if (handle == NULL) return -1;
    
    const char *name = pcTaskGetName(handle);
    int id = get_task_id_by_name(name);
    if (id >= 0) {
        wcet_monitor_register_task_period((sched_task_id_t)id, period_ms);
    }
    
    switch (current_mode) {
    case SCHEDULER_MODE_RM:
        return rm_register_task(handle, period_ms, wcet_us);
    case SCHEDULER_MODE_EDF:
        return edf_register_task(handle, period_ms, wcet_us);
    case SCHEDULER_MODE_CBS:
        return cbs_register_task(handle, period_ms, wcet_us);
    default:
        return -1;
    }
}

static void scheduler_daemon_task(void *argument)
{
    (void)argument;
    TickType_t xLastWakeTime = xTaskGetTickCount();
    printf("[SCHED] Daemon task started\r\n");
    
    for (;;) {
        if (current_mode == SCHEDULER_MODE_EDF) {
            edf_periodic_update();
        } else if (current_mode == SCHEDULER_MODE_CBS) {
            cbs_periodic_update();
        }
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(1));
    }
}

int Scheduler_Start(void)
{
    int ret = -1;
    switch (current_mode) {
    case SCHEDULER_MODE_RM:
        ret = rm_start();
        break;
    case SCHEDULER_MODE_EDF:
        ret = edf_start();
        break;
    case SCHEDULER_MODE_CBS:
        ret = cbs_start();
        break;
    }

    if (ret == 0) {
        /* If dynamic scheduling is active, create the high-priority daemon */
        if (current_mode == SCHEDULER_MODE_EDF || current_mode == SCHEDULER_MODE_CBS) {
            xTaskCreate(scheduler_daemon_task, "Sched_Daemon", 256, NULL, configMAX_PRIORITIES - 1, NULL);
        }

#if defined(ENABLE_SCHEDULER_MONITOR) && ENABLE_SCHEDULER_MONITOR
        wcet_monitor_start_reporting();
#endif
    }
    return ret;
}

int RM_RegisterTask(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us)
{
    return rm_register_task(handle, period_ms, wcet_us);
}

UBaseType_t map_priority(int app_prio)
{
    return (UBaseType_t)(tskIDLE_PRIORITY + app_prio);
}

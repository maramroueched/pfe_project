#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

#include "rm_scheduler.h"
#include "edf_scheduler.h"
#include "cbs_scheduler.h"
#include "wcet_monitor.h"

typedef enum {
	SCHEDULER_MODE_RM = 0,
	SCHEDULER_MODE_EDF = 1,
	SCHEDULER_MODE_CBS = 2
} scheduler_mode_t;

/* Public Scheduler API */
void Scheduler_Init(void);
int Scheduler_RegisterTask(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int Scheduler_Start(void);
void Scheduler_SetMode(scheduler_mode_t mode);
scheduler_mode_t Scheduler_GetMode(void);

/* Rate-monotonic register helper */
int RM_RegisterTask(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);

/* Utility to map relative priority to absolute FreeRTOS priority */
UBaseType_t map_priority(int app_prio);

#endif /* SCHEDULER_H */

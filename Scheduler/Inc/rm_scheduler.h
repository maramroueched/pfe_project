#ifndef RM_SCHEDULER_H
#define RM_SCHEDULER_H

#include "FreeRTOS.h"
#include "task.h"

void rm_init(void);
int rm_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int rm_start(void);

#endif /* RM_SCHEDULER_H */

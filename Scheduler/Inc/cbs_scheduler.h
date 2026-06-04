#ifndef CBS_SCHEDULER_H
#define CBS_SCHEDULER_H

#include "FreeRTOS.h"
#include "task.h"

void cbs_init(void);
int cbs_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int cbs_start(void);
void cbs_periodic_update(void);

#endif /* CBS_SCHEDULER_H */

#ifndef EDF_SCHEDULER_H
#define EDF_SCHEDULER_H

#include "FreeRTOS.h"
#include "task.h"

void edf_init(void);
int edf_register_task(TaskHandle_t handle, uint32_t period_ms, uint32_t wcet_us);
int edf_start(void);
void edf_periodic_update(void);

#endif /* EDF_SCHEDULER_H */

#ifndef TASK_H
#define TASK_H

#include "FreeRTOS.h"

#define tskIDLE_PRIORITY 0u
#define pcTaskGetName(h) "task"

#ifndef TASK_STUBS_DEFINED
#define TASK_STUBS_DEFINED
void vTaskPrioritySet(TaskHandle_t h, UBaseType_t p);
#endif

#endif /* TASK_H */

#ifndef SEMPHR_H
#define SEMPHR_H

#include "FreeRTOS.h"

#ifndef SEMAPHORE_HANDLE_T_DEFINED
#define SEMAPHORE_HANDLE_T_DEFINED
typedef void *SemaphoreHandle_t;
#endif

#ifndef SEMPHR_STUBS_DEFINED
#define SEMPHR_STUBS_DEFINED
SemaphoreHandle_t xSemaphoreCreateMutex(void);
BaseType_t xSemaphoreTake(SemaphoreHandle_t xMutex, uint32_t xTicksToWait);
void xSemaphoreGive(SemaphoreHandle_t xMutex);
#endif

#endif /* SEMPHR_H */

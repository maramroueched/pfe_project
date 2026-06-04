#ifndef FREERTOS_H
#define FREERTOS_H

#include <stdint.h>

#ifndef TASK_HANDLE_T_DEFINED
#define TASK_HANDLE_T_DEFINED
typedef void * TaskHandle_t;
#endif

#ifndef UBASE_TYPE_T_DEFINED
#define UBASE_TYPE_T_DEFINED
typedef unsigned int UBaseType_t;
#endif

#ifndef BASE_TYPE_T_DEFINED
#define BASE_TYPE_T_DEFINED
typedef int BaseType_t;
#endif

#define pdTRUE  1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) (ms)

#endif /* FREERTOS_H */

#ifndef CMSIS_OS2_H
#define CMSIS_OS2_H

#include <stdint.h>

#ifndef OS_STATUS_T_DEFINED
#define OS_STATUS_T_DEFINED
typedef int osStatus_t;
#endif

#define osOK 0

#ifndef CMSIS_OS2_STUBS_DEFINED
#define CMSIS_OS2_STUBS_DEFINED
uint32_t osKernelGetTickCount(void);
#endif

#endif /* CMSIS_OS2_H */

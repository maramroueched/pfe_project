#ifndef ACM_SAFETY_H
#define ACM_SAFETY_H

#include "cmsis_os2.h"

osStatus_t acm_safety_init(void);
osStatus_t acm_safety_start(void);
osStatus_t acm_safety_stop(void);
void       acm_safety_task(void *argument);

#endif /* ACM_SAFETY_H */

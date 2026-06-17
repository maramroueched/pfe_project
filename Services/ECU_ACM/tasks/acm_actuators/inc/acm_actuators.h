#ifndef ACM_ACTUATORS_H
#define ACM_ACTUATORS_H

#include "cmsis_os2.h"

osStatus_t acm_actuators_init(void);
osStatus_t acm_actuators_start(void);
osStatus_t acm_actuators_stop(void);
void       acm_actuators_task(void *argument);

#endif /* ACM_ACTUATORS_H */

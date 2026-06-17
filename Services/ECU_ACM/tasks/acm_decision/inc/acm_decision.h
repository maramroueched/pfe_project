#ifndef ACM_DECISION_H
#define ACM_DECISION_H

#include "cmsis_os2.h"

osStatus_t acm_decision_init(void);
osStatus_t acm_decision_start(void);
osStatus_t acm_decision_stop(void);
void       acm_decision_task(void *argument);

#endif /* ACM_DECISION_H */

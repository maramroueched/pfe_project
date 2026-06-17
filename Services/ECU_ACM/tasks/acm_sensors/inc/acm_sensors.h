#ifndef ACM_SENSORS_H
#define ACM_SENSORS_H

#include "cmsis_os2.h"

/* API — même pattern que detecteur_de_pluie */
osStatus_t acm_sensors_init(void);
osStatus_t acm_sensors_start(void);
osStatus_t acm_sensors_stop(void);
void       acm_sensors_task(void *argument);

#endif /* ACM_SENSORS_H */

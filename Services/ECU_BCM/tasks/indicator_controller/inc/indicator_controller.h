#ifndef INDICATOR_CONTROLLER_H
#define INDICATOR_CONTROLLER_H

#include "cmsis_os2.h"

osStatus_t indicator_controller_init(void);
osStatus_t indicator_controller_start(void);
osStatus_t indicator_controller_stop(void);
void BCM_Task_IndicatorController(void *pvParameters);

#endif /* INDICATOR_CONTROLLER_H */
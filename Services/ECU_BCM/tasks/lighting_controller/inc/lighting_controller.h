#ifndef LIGHTING_CONTROLLER_H
#define LIGHTING_CONTROLLER_H

#include "cmsis_os2.h"

osStatus_t lighting_controller_init(void);
osStatus_t lighting_controller_start(void);
osStatus_t lighting_controller_stop(void);
void BCM_Task_LightingController(void *pvParameters);

#endif /* LIGHTING_CONTROLLER_H */
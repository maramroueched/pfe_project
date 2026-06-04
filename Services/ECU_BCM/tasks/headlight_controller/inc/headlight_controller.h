#ifndef HEADLIGHT_CONTROLLER_H
#define HEADLIGHT_CONTROLLER_H

#include "cmsis_os2.h"

osStatus_t headlight_controller_init(void);
osStatus_t headlight_controller_start(void);
osStatus_t headlight_controller_stop(void);
void BCM_Task_HeadlightController(void *pvParameters);

#endif /* HEADLIGHT_CONTROLLER_H */
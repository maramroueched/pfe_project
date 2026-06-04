#ifndef HORN_CONTROLLER_H
#define HORN_CONTROLLER_H

#include "cmsis_os2.h"

osStatus_t horn_controller_init(void);
osStatus_t horn_controller_start(void);
osStatus_t horn_controller_stop(void);
void BCM_Task_HornController(void *pvParameters);

#endif /* HORN_CONTROLLER_H */
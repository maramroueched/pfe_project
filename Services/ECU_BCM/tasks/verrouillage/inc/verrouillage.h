#ifndef VERROUILLAGE_H
#define VERROUILLAGE_H

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

osStatus_t verrouillage_init(void);
osStatus_t verrouillage_start(void);
osStatus_t verrouillage_stop(void);


void BCM_Task_DoorLockController(void *pvParameters);

#endif
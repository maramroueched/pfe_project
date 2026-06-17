/**
  ******************************************************************************
  * @file    : seat_joystick.h
  * @brief   : SEAT Joystick Task — velocity-mode servo control + buttons
  ******************************************************************************
  */

#ifndef SEAT_JOYSTICK_H
#define SEAT_JOYSTICK_H

#include "cmsis_os2.h"

osStatus_t seat_joystick_init(void);
osStatus_t seat_joystick_start(void);
osStatus_t seat_joystick_stop(void);
void       seat_joystick_task(void *argument);

#endif /* SEAT_JOYSTICK_H */

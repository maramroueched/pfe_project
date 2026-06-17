/**
  ******************************************************************************
  * @file    : seat_profiles.h
  * @brief   : SEAT Profiles Task — deferred Flash save/load
  ******************************************************************************
  */

#ifndef SEAT_PROFILES_H
#define SEAT_PROFILES_H

#include "cmsis_os2.h"

osStatus_t seat_profiles_init(void);
osStatus_t seat_profiles_start(void);
osStatus_t seat_profiles_stop(void);
void       seat_profiles_task(void *argument);

#endif /* SEAT_PROFILES_H */

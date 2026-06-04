/**
  ******************************************************************************
  * @file           : power_manager.h
  * @brief          : Power Manager Header
  ******************************************************************************
  */

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include "cmsis_os2.h"

typedef enum {
    POWER_STATE_OFF   = 0,
    POWER_STATE_ON    = 1,
    POWER_STATE_SLEEP = 2,
    POWER_STATE_FAULT = 3
} power_state_t;

/* Application-level facade */
void Power_Init(void);

void power_manager_init(void);
void power_request_on(void);
void power_request_sleep(void);
void power_request_off(void);
power_state_t power_get_state(void);

#endif /* POWER_MANAGER_H */

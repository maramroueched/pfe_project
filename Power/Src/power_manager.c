/**
  ******************************************************************************
  * @file           : power_manager.c
  * @brief          : Power Manager Implementation
  ******************************************************************************
  */

#include <stdio.h>
#include "../Inc/power_manager.h"

/* Internal power sequence entry points implemented in power_sequences.c */
void power_sequence_on(void);
void power_sequence_sleep(void);
void power_sequence_off(void);

static power_state_t current_state = POWER_STATE_OFF;

void Power_Init(void)
{
    power_manager_init();
}

void power_manager_init(void)
{
    current_state = POWER_STATE_OFF;
    printf("[POWER] power_manager_init\r\n");
}

void power_request_on(void)
{
    power_sequence_on();
    current_state = POWER_STATE_ON;
    printf("[POWER] request ON\r\n");
}

void power_request_sleep(void)
{
    power_sequence_sleep();
    current_state = POWER_STATE_SLEEP;
    printf("[POWER] request SLEEP\r\n");
}

void power_request_off(void)
{
    power_sequence_off();
    current_state = POWER_STATE_OFF;
    printf("[POWER] request OFF\r\n");
}

power_state_t power_get_state(void)
{
    return current_state;
}

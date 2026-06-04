/**
  ******************************************************************************
  * @file           : power_sequences.c
  * @brief          : Power Sequences Implementation
  *                   Centralized ON / SLEEP / OFF output sequences.
  *                   Uses BSP — does not include HAL directly.
  ******************************************************************************
  */

#include "../Inc/power_manager.h"
#include "../../Drivers/BSP/inc/bsp_gpio.h"

/*
 * Centralized power sequences:
 * - ON:    prepare GPIO/actuators for runtime
 * - SLEEP: put non-essential outputs in safe state
 * - OFF:   shut down outputs cleanly
 */

void power_sequence_on(void)
{
    BSP_DoorRelay_Off();
}

void power_sequence_sleep(void)
{
    BSP_Headlight_Set(0);
    BSP_RearLight_Set(0);
    BSP_InteriorLight_Set(0);
    BSP_IndicatorLeft_Set(0);
    BSP_IndicatorRight_Set(0);
    BSP_Buzzer_Set(0);
    BSP_DoorRelay_Off();
}

void power_sequence_off(void)
{
    power_sequence_sleep();
}

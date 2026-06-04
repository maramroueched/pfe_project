/**
  ******************************************************************************
  * @file           : rain_sensor.c
  * @brief          : Rain Sensor Driver Implementation
  * @description    : MH-RD rain sensor driver for STM32F407VG
  *                   Connected to PE0 (Digital Output)
  *                   Hardware access via BSP only — HAL is NOT included here.
  ******************************************************************************
  * @attention
  * Copyright (c) 2026
  * All rights reserved.
  ******************************************************************************
  */

#include "rain_sensor.h"
/* bsp_gpio.h is already included through rain_sensor.h */

/* Private variables ---------------------------------------------------------*/
static bool rain_sensor_initialized = false;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Initialize the rain sensor
 *        GPIO initialisation is delegated entirely to the BSP.
 * @retval RAIN_SENSOR_OK if successful, RAIN_SENSOR_ERROR otherwise
 */
rain_sensor_status_t rain_sensor_init(void)
{
    if (rain_sensor_initialized) {
        return RAIN_SENSOR_OK;
    }

    /* GPIO clock and pin configuration are handled by BSP_GPIO_Init(),
     * which must have been called before any driver init.
     * Nothing extra to do here; just mark as initialised. */
    rain_sensor_initialized = true;

    return RAIN_SENSOR_OK;
}

/**
 * @brief Read the rain sensor state via the BSP abstraction
 * @retval Current rain sensor state
 */
rain_state_t rain_sensor_read(void)
{
    if (!rain_sensor_initialized) {
        return RAIN_NOT_DETECTED;
    }

    /* BSP_RainSensor_IsActive() returns 1 when rain is detected */
    return (BSP_RainSensor_IsActive() != 0U) ? RAIN_DETECTED : RAIN_NOT_DETECTED;
}

/**
 * @brief Check if rain is detected
 * @retval true if rain detected, false otherwise
 */
bool rain_sensor_is_raining(void)
{
    return (rain_sensor_read() == RAIN_DETECTED);
}

/**
 * @brief Deinitialize the rain sensor
 * @retval RAIN_SENSOR_OK if successful
 */
rain_sensor_status_t rain_sensor_deinit(void)
{
    rain_sensor_initialized = false;
    return RAIN_SENSOR_OK;
}

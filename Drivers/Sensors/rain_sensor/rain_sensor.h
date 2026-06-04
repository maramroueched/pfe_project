/**
  ******************************************************************************
  * @file           : rain_sensor.h
  * @brief          : Rain Sensor Driver Header
  * @description    : MH-RD rain sensor driver for STM32F407VG
  *                   Connected to PE0 (Digital Output)
  *                   Accesses hardware exclusively through BSP — never directly
  *                   via HAL.
  ******************************************************************************
  * @attention
  * Copyright (c) 2026
  * All rights reserved.
  ******************************************************************************
  */

#ifndef RAIN_SENSOR_H
#define RAIN_SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
/* Only BSP is allowed here — NO stm32f4xx_hal.h */
#include "../../BSP/inc/bsp_gpio.h"
#include <stdbool.h>
#include <stdint.h>

/* Exported types ------------------------------------------------------------*/
/**
 * @brief Rain sensor state enumeration
 */
typedef enum {
    RAIN_NOT_DETECTED = 0,
    RAIN_DETECTED     = 1
} rain_state_t;

/**
 * @brief Generic driver status (mirrors BSP convention, HAL-free)
 */
typedef enum {
    RAIN_SENSOR_OK    = 0,
    RAIN_SENSOR_ERROR = 1
} rain_sensor_status_t;

/* Exported functions --------------------------------------------------------*/
/**
 * @brief Initialize the rain sensor
 * @retval RAIN_SENSOR_OK if successful, RAIN_SENSOR_ERROR otherwise
 */
rain_sensor_status_t rain_sensor_init(void);

/**
 * @brief Read the rain sensor state via BSP
 * @retval Current rain sensor state
 */
rain_state_t rain_sensor_read(void);

/**
 * @brief Check if rain is detected
 * @retval true if rain detected, false otherwise
 */
bool rain_sensor_is_raining(void);

/**
 * @brief Deinitialize the rain sensor
 * @retval RAIN_SENSOR_OK if successful
 */
rain_sensor_status_t rain_sensor_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* RAIN_SENSOR_H */

/**
  ******************************************************************************
  * @file           : ecu_bcm.c
  * @brief          : Body Control Module (BCM) ECU Implementation
  * @description    : Main control module for vehicle body functions
  *                   Manages rain detection and wiper-related services
  ******************************************************************************
  * @attention
  * Copyright (c) 2026
  * All rights reserved.
  ******************************************************************************
  */
#include "tim.h"
#include <stdio.h>
#include "ecu_bcm.h"
#include "detecteur_de_pluie.h"
#include "verrouillage.h"
#include "headlight_controller.h"
#include "lighting_controller.h"
#include "indicator_controller.h"
#include "horn_controller.h"
#include "rain_wiper.h"

/* Private types -------------------------------------------------------------*/
/**
 * @brief BCM context structure
 */
typedef struct {
    TIM_HandleTypeDef *wiper_timer;
} bcm_context_t;

/* Private variables ---------------------------------------------------------*/
static bcm_context_t bcm_ctx = {
    .wiper_timer = NULL
};

static bcm_status_t bcm_status = {
    .state = BCM_STATE_IDLE,
    .rain_status = RAIN_NOT_DETECTED,
    .servo_angle = 0,
    .task_counter = 0,
    .error_counter = 0
};

/* Private function prototypes -----------------------------------------------*/
static HAL_StatusTypeDef bcm_hardware_init(void);
static void bcm_refresh_status(void);

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Initialize BCM ECU
 * @param tim_handle Pointer to TIM_HandleTypeDef for servo control
 * @retval osStatus_t from CMSIS-RTOS
 */
osStatus_t ecu_bcm_init(void)
{
    printf("[BCM] init start\r\n");

    bcm_ctx.wiper_timer = &htim3;

    if (bcm_hardware_init() != HAL_OK) {
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }

    if (rain_wiper_init() != WIPER_OK) {
        printf("[BCM] init error: rain_wiper_init failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] rain_wiper_init ok\r\n");

    if (rain_sensor_init() != RAIN_SENSOR_OK) {
        printf("[BCM] init error: rain_sensor_init failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] rain_sensor_init ok\r\n");

    if (detecteur_de_pluie_init() != osOK) {
        printf("[BCM] init error: detecteur_de_pluie_init failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] detecteur_de_pluie_init ok\r\n");

    if (verrouillage_init() != osOK) {
    bcm_status.state = BCM_STATE_ERROR;
    bcm_status.error_counter++;
    return osError;
}
    printf("[BCM] verrouillage_init ok\r\n");

    if (headlight_controller_init() != osOK) {
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] headlight_controller_init ok\r\n");

    if (lighting_controller_init() != osOK) {
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] lighting_controller_init ok\r\n");

    if (indicator_controller_init() != osOK) {
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] indicator_controller_init ok\r\n");

    if (horn_controller_init() != osOK) {
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] horn_controller_init ok\r\n");

    bcm_status.state = BCM_STATE_IDLE;
    bcm_refresh_status();

    return osOK;
}

/**
 * @brief Start BCM tasks
 * @retval osStatus_t from CMSIS-RTOS
 */
osStatus_t ecu_bcm_start_tasks(void)
{
    if (bcm_status.state != BCM_STATE_IDLE) {
        return osErrorResource;
    }

    if (detecteur_de_pluie_start() != osOK) {
        printf("[BCM] start error: detecteur_de_pluie_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] detecteur_de_pluie_start ok\r\n");

    if (verrouillage_start() != osOK) {
        printf("[BCM] start error: verrouillage_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] verrouillage_start ok\r\n");

    if (headlight_controller_start() != osOK) {
        printf("[BCM] start error: headlight_controller_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] headlight_controller_start ok\r\n");

    if (lighting_controller_start() != osOK) {
        printf("[BCM] start error: lighting_controller_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] lighting_controller_start ok\r\n");

    if (indicator_controller_start() != osOK) {
        printf("[BCM] start error: indicator_controller_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] indicator_controller_start ok\r\n");

    if (horn_controller_start() != osOK) {
        printf("[BCM] start error: horn_controller_start failed\r\n");
        bcm_status.state = BCM_STATE_ERROR;
        bcm_status.error_counter++;
        return osError;
    }
    printf("[BCM] horn_controller_start ok\r\n");

    bcm_status.state = BCM_STATE_RUNNING;
    return osOK;
}

/**
 * @brief Stop BCM RTOS task
 * @retval osStatus_t from CMSIS-RTOS
 */
osStatus_t ecu_bcm_stop(void)
{
    if (bcm_status.state != BCM_STATE_RUNNING) {
        return osErrorResource;
    }

    if (detecteur_de_pluie_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    if (verrouillage_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    if (headlight_controller_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    if (lighting_controller_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    if (indicator_controller_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    if (horn_controller_stop() != osOK) {
        bcm_status.error_counter++;
        return osError;
    }

    bcm_status.state = BCM_STATE_STOPPED;
    return osOK;
}

/**
 * @brief Get BCM current status
 * @retval Pointer to BCM status structure
 */
const bcm_status_t* ecu_bcm_get_status(void)
{
    bcm_refresh_status();
    return &bcm_status;
}

/**
 * @brief Get BCM operational state
 * @retval Current BCM state
 */
bcm_state_t ecu_bcm_get_state(void)
{
    return bcm_status.state;
}

/**
 * @brief Get last detected rain status
 * @retval Last rain state
 */
rain_state_t ecu_bcm_get_rain_status(void)
{
    bcm_refresh_status();
    return bcm_status.rain_status;
}

/* Private functions ---------------------------------------------------------*/

/**
 * @brief Initialize BCM hardware (sensors and actuators)
 * @retval HAL_OK if successful
 */
static HAL_StatusTypeDef bcm_hardware_init(void)
{
    if (bcm_ctx.wiper_timer == NULL) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

/**
 * @brief Refresh BCM status from live hardware
 */
static void bcm_refresh_status(void)
{
    bcm_status.rain_status = rain_sensor_read();
    bcm_status.servo_angle = rain_wiper_get_angle();
}
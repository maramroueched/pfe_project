/**
  ******************************************************************************
  * @file           : ecu_bcm.h
  * @brief          : Body Control Module (BCM) ECU Header
  * @description    : Main control module for vehicle body functions
  *                   Handles rain detection and windshield wiper control.
  *                   Does NOT include stm32f4xx_hal.h directly.
  ******************************************************************************
  * @attention
  * Copyright (c) 2026
  * All rights reserved.
  ******************************************************************************
  */

#ifndef ECU_BCM_H
#define ECU_BCM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
/* No stm32f4xx_hal.h here — SWC must not depend on HAL directly */
#include <stdint.h>
#include "cmsis_os2.h"
/* Driver includes: each driver exposes only BSP-level types */
#include "rain_sensor.h"
#include "rain_wiper.h"
#include "task_priorities.h"

/* Defines -------------------------------------------------------------------*/
#define BCM_TASK_STACK_SIZE     256
#define BCM_TASK_PRIORITY       osPriorityAboveNormal
#define BCM_TASK_PERIOD_MS      100    /* Task runs every 100ms */

#define RAIN_DEBOUNCE_COUNT     3
#define RAIN_DEBOUNCE_PERIOD_MS 50

#define SERVO_MOVEMENT_STEP     5      /* Degrees per movement step */
#define SERVO_MOVEMENT_DELAY_MS 50     /* Delay between movement steps */

/* Exported types ------------------------------------------------------------*/
/**
 * @brief BCM ECU operational states
 */
typedef enum {
    BCM_STATE_IDLE    = 0,
    BCM_STATE_RUNNING = 1,
    BCM_STATE_ERROR   = 2,
    BCM_STATE_STOPPED = 3
} bcm_state_t;

/**
 * @brief BCM ECU status structure
 *        wiper angle stored as uint16_t — no HAL type needed.
 */
typedef struct {
    bcm_state_t  state;
    rain_state_t rain_status;
    uint16_t     servo_angle;
    uint32_t     task_counter;
    uint32_t     error_counter;
} bcm_status_t;

/* Exported functions --------------------------------------------------------*/
osStatus_t          ecu_bcm_init(void);
osStatus_t          ecu_bcm_start_tasks(void);
osStatus_t          ecu_bcm_stop(void);
const bcm_status_t *ecu_bcm_get_status(void);
bcm_state_t         ecu_bcm_get_state(void);
rain_state_t        ecu_bcm_get_rain_status(void);
void                detecteur_de_pluie_task(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* ECU_BCM_H */

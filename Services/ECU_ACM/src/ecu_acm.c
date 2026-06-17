/**
 ******************************************************************************
 * @file    : ecu_acm.c
 * @brief   : Airbag Control Module -- Service principal
 * @note    : Conforme R1 — appels HAL remplacés par des appels BSP.
 ******************************************************************************
 */

#include "ecu_acm.h"
#include "acm_actuators.h"
#include "acm_decision.h"
#include "acm_safety.h"
#include "acm_sensors.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "app_log.h"   /* R6: LOG_DEBUG macro */
#include <stdio.h>
#include <string.h>

/* ============================================================
 * VARIABLES GLOBALES PARTAGEES (definitions)
 * ============================================================ */
volatile ACM_SensorData_t acm_sensor_data = {0};
volatile ACM_DecisionData_t acm_decision_data = {0};
volatile ACM_SafetyData_t acm_safety_data = {0};

/* Mutexes partages avec les sous-taches */
osMutexId_t g_acm_mutex_adc = NULL;
osMutexId_t g_acm_mutex_i2c = NULL;

/* Tick de demarrage capture dans acm_sensors_task pour le debounce 3 sec */
volatile uint32_t acm_startup_tick = 0u;

/* ============================================================
 * ETAT INTERNE
 * ============================================================ */
static acm_status_t acm_status = {.state = ACM_STATE_IDLE,
                                  .crash_detected = 0,
                                  .airbag_deployed = 0,
                                  .seatbelt_warning = 0,
                                  .system_status = 0,
                                  .task_counter = 0,
                                  .error_counter = 0};

/* ============================================================
 * FONCTIONS PRIVEES
 * ============================================================ */
static void acm_refresh_status(void) {
  acm_status.crash_detected = acm_decision_data.crash_detected;
  acm_status.airbag_deployed = acm_decision_data.airbag_deployed;
  acm_status.seatbelt_warning = acm_decision_data.seatbelt_warning;
  acm_status.system_status = acm_safety_data.system_status;
}

/* ============================================================
 * API PUBLIQUE
 * ============================================================ */

/**
 * @brief Initialise le materiel ACM et prepare les sous-taches.
 */
osStatus_t ecu_acm_init(void) {
  LOG_DEBUG("[ACM] ========== INIT START ==========\r\n");

  /* 1) GPIO via BSP */
  BSP_ACM_GPIO_Init();

  /* 2) Mutexes ADC et I2C */
  g_acm_mutex_adc = osMutexNew(NULL);
  g_acm_mutex_i2c = osMutexNew(NULL);
  if (g_acm_mutex_adc == NULL || g_acm_mutex_i2c == NULL) {
    LOG_DEBUG("[ACM] ERREUR: creation mutex echouee\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] Mutexes ADC/I2C crees\r\n");

  /* 3) MPU6050 probe is deferred -- will run on first acm_sensors_task cycle */
  acm_safety_data.mpu6050_ok = 0u; /* assume degraded until probe completes */

  /* 4) Init tick de watchdog */
  acm_sensor_data.last_update_tick = 0u;

  /* 5) Init des sous-taches */
  if (acm_sensors_init() != osOK) {
    LOG_DEBUG("[ACM] init error: acm_sensors_init failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_sensors_init ok\r\n");

  if (acm_decision_init() != osOK) {
    LOG_DEBUG("[ACM] init error: acm_decision_init failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_decision_init ok\r\n");

  if (acm_actuators_init() != osOK) {
    LOG_DEBUG("[ACM] init error: acm_actuators_init failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_actuators_init ok\r\n");

  if (acm_safety_init() != osOK) {
    LOG_DEBUG("[ACM] init error: acm_safety_init failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_safety_init ok\r\n");

  acm_status.state = ACM_STATE_IDLE;
  LOG_DEBUG("[ACM] ========== INIT COMPLETE ==========\r\n");
  return osOK;
}

/**
 * @brief Demarre toutes les taches FreeRTOS ACM.
 */
osStatus_t ecu_acm_start_tasks(void) {
  if (acm_status.state != ACM_STATE_IDLE) {
    return osErrorResource;
  }

  if (acm_sensors_start() != osOK) {
    LOG_DEBUG("[ACM] start error: acm_sensors_start failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_sensors_start ok\r\n");

  if (acm_decision_start() != osOK) {
    LOG_DEBUG("[ACM] start error: acm_decision_start failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_decision_start ok\r\n");

  if (acm_actuators_start() != osOK) {
    LOG_DEBUG("[ACM] start error: acm_actuators_start failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_actuators_start ok\r\n");

  if (acm_safety_start() != osOK) {
    LOG_DEBUG("[ACM] start error: acm_safety_start failed\r\n");
    acm_status.state = ACM_STATE_ERROR;
    acm_status.error_counter++;
    return osError;
  }
  LOG_DEBUG("[ACM] acm_safety_start ok\r\n");

  acm_status.state = ACM_STATE_RUNNING;
  return osOK;
}

/**
 * @brief Arrete toutes les taches ACM.
 */
osStatus_t ecu_acm_stop(void) {
  if (acm_status.state != ACM_STATE_RUNNING) {
    return osErrorResource;
  }

  if (acm_sensors_stop() != osOK) {
    acm_status.error_counter++;
    return osError;
  }
  if (acm_decision_stop() != osOK) {
    acm_status.error_counter++;
    return osError;
  }
  if (acm_actuators_stop() != osOK) {
    acm_status.error_counter++;
    return osError;
  }
  if (acm_safety_stop() != osOK) {
    acm_status.error_counter++;
    return osError;
  }

  acm_status.state = ACM_STATE_STOPPED;
  return osOK;
}

const acm_status_t *ecu_acm_get_status(void) {
  acm_refresh_status();
  return &acm_status;
}

acm_state_t ecu_acm_get_state(void) { return acm_status.state; }

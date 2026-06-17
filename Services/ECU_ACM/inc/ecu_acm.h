/**
  ******************************************************************************
  * @file           : ecu_acm.h
  * @brief          : Airbag Control Module (ACM) ECU Header
  * @description    : Service ACM — architecture identique à ECU_BCM.
  *                   Gestion : MPU6050, FSR, piézo, ceinture, relais airbag.
  ******************************************************************************
  */

#ifndef ECU_ACM_H
#define ECU_ACM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"
#include "task_priorities.h"
/* ACM definitions */
#define ACM_MPU6050_MAX_FAILS        10u      /* Consecutive I2C failures before sensor disabled */

/* Accelerometer scale factor for ±8g range: 4096 LSB/g
 *   ±2g  → 16384 LSB/g  (default, too small for crash testing by hand)
 *   ±4g  →  8192 LSB/g
 *   ±8g  →  4096 LSB/g  ← active
 *   ±16g →  2048 LSB/g
 * Must match MPU6050_REG_ACCEL_CONFIG value written in acm_try_mpu6050().
 */
#define ACM_ACC_SCALE_LSB_PER_G      4096.0f  /* ±8g */
/* LEDs et buzzer */
#define ACM_PORT_BUZZER              GPIOD
#define ACM_PIN_BUZZER               GPIO_PIN_0
#define ACM_PORT_LED_CRASH           GPIOD
#define ACM_PIN_LED_CRASH            GPIO_PIN_1
#define ACM_PORT_LED_NOMINAL         GPIOD
#define ACM_PIN_LED_NOMINAL          GPIO_PIN_2
#define ACM_PORT_LED_AIRBAG          GPIOD
#define ACM_PIN_LED_AIRBAG           GPIO_PIN_3
/* LED Piézo (PD4) */
#define ACM_PORT_LED_PIEZO           GPIOD
#define ACM_PIN_LED_PIEZO            GPIO_PIN_4

/* ============================================================
 * SEUILS ET CONSTANTES DE DÉCISION
 * Centralisés dans Config/acm_config.h (couche ECU Configuration).
 * ============================================================ */
#include "acm_config.h"

/* ============================================================
 * STRUCTURES DE DONNÉES PARTAGÉES ENTRE LES TÂCHES
 * ============================================================ */
typedef struct {
    /* Accéléromètre */
    float    acc_x;
    float    acc_y;
    float    acc_z;
    float    acc_magnitude;
    float    acc_filtered;       /* Magnitude filtrée IIR */

    /* FSR siège */
    uint16_t fsr_value;
    uint8_t  seat_occupied;      /* 1=occupé, 0=vide */

    /* Piézo choc latéral */
    uint16_t piezo_value;        /* Valeur pic (decay 95 %) */
    int16_t  piezo_delta;        /* Delta entre deux lectures */
    uint8_t  piezo_shock_detected; /* 1=choc détecté ce cycle */

    /* Ceinture */
    uint8_t  seatbelt_attached;  /* 1=attachée, 0=détachée */

    /* Watchdog */
    uint32_t last_update_tick;
} ACM_SensorData_t;

typedef struct {
    /* Crash frontal */
    uint8_t  crash_detected;
    uint8_t  crash_validation_count; /* Compteur de cycles consécutifs validés */
    uint32_t crash_timestamp;
    uint8_t  airbag_armed;           /* Crash validé, en attente déploiement airbag */

    /* Choc latéral */
    uint8_t  lateral_impact;

    /* Airbag */
    uint8_t  airbag_deployed;
    uint8_t  pretensioner_activated;

    /* Ceinture */
    uint8_t  seatbelt_warning;

    /* Commandes actionneurs (écrits par decision, lus par actuators) */
    uint8_t  cmd_pretensioner;       /* 1=activer relais pretensionneur */
    uint8_t  cmd_airbag;             /* 1=activer relais airbag */
    uint8_t  cmd_buzzer;             /* 1=buzzer ON */
    uint8_t  cmd_led_crash;          /* 1=LED rouge crash ON */
    uint8_t  cmd_led_airbag;         /* 1=LED airbag ON */
    uint8_t  cmd_led_piezo;          /* 1=LED piézo ON */

    /* Confiance crash (legacy, gardé pour compatibilité DataBus) */
    float    crash_confidence;
} ACM_DecisionData_t;

typedef struct {
    uint8_t  sensor_failure;
    uint8_t  mpu6050_ok;
    uint8_t  system_status;     /* 0=normal 1=alerte 2=mode_sûr */
    uint32_t watchdog_tick;
} ACM_SafetyData_t;

/* ============================================================
 * ÉTAT OPÉRATIONNEL — même pattern que BCM
 * ============================================================ */
typedef enum {
    ACM_STATE_IDLE    = 0,
    ACM_STATE_RUNNING = 1,
    ACM_STATE_ERROR   = 2,
    ACM_STATE_STOPPED = 3
} acm_state_t;

typedef struct {
    acm_state_t state;
    uint8_t     crash_detected;
    uint8_t     airbag_deployed;
    uint8_t     seatbelt_warning;
    uint8_t     system_status;
    uint32_t    task_counter;
    uint32_t    error_counter;
} acm_status_t;

/* ============================================================
 * API PUBLIQUE — même pattern que ecu_bcm
 * ============================================================ */
osStatus_t          ecu_acm_init(void);
osStatus_t          ecu_acm_start_tasks(void);
osStatus_t          ecu_acm_stop(void);
const acm_status_t *ecu_acm_get_status(void);
acm_state_t         ecu_acm_get_state(void);

#ifdef __cplusplus
}
#endif

#endif /* ECU_ACM_H */

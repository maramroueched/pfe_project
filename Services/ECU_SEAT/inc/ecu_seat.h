/**
  ******************************************************************************
  * @file           : ecu_seat.h
  * @brief          : Seat Control Module (SEAT) ECU Header
  * @description    : Service SEAT — même architecture que ECU_BCM.
  *                   Gestion : servo dossier, joystick, profils Flash, OLED,
  *                   réception occupation depuis ACM via DataBus.
  *
  *                   Brochage :
  *                     PA0  — Joystick Y   (ADC1_IN0)
  *                     PA1  — Joystick X   (ADC1_IN1)
  *                     PA7  — Servo dossier (TIM3_CH2, PWM 50 Hz)
  *                     PB12 — Bouton P1    (input pull-up, actif bas)
  *                     PB13 — Bouton P2
  *                     PB14 — Bouton P3
  *                     PB6  — OLED SCL    (I2C1)
  *                     PB7  — OLED SDA    (I2C1)
  *                     PD12 — LED statut  (output PP)
  ******************************************************************************
  */
 
#ifndef ECU_SEAT_H
#define ECU_SEAT_H
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"
#include "task_priorities.h"
 
/* ============================================================
 * SEAT CONFIGURATION
 * ============================================================ */
#define SEAT_SERVO_MAX_ANGLE    180u
 
/* Joystick hardware calibration */
#define SEAT_JOY_CENTER         2960u   // Measured from your hardware (was 2048)
 
/* Flash profile storage */
#define PROFILE_COUNT           3u
#define FLASH_SECTOR_PROFILES   11u    /* Last sector of STM32F407 1MB Flash */
#define FLASH_ADDR_PROFILES     0x080E0000UL
#define PROFILE_STRIDE          12u    /* 3 × uint32_t: dos, assise, magic */
#define PROFILE_MAGIC           0xA5A5A5A5UL
 
/* ============================================================
 * DATA TYPES
 * ============================================================ */
 
/** @brief One memory profile */
typedef struct {
    uint16_t angle_dossier;   /**< Saved backrest angle (0-180°) */
    uint16_t angle_assise;    /**< Saved seat tilt angle (reserved) */
    bool     valid;           /**< True if profile was saved */
} SeatProfile_t;
 
/** @brief SEAT seat-mode state machine */
typedef enum {
    SEAT_MODE_MANUAL,         /**< Joystick velocity control */
    SEAT_MODE_PROFILE_MOVE,   /**< Auto-moving toward profile target */
    SEAT_MODE_PROFILE_HOLD    /**< Profile position reached & displayed */
} SeatMode_t;
 
/** @brief Shared state exported to sub-tasks */
typedef struct {
    SeatMode_t    mode;
    uint16_t      current_angle;
    uint16_t      target_angle;
    uint8_t       active_profile;  /**< 1-3, 0 = manual */
    bool          seat_occupied;   /**< From ACM via DataBus */
    bool          flash_pending;
    uint8_t       flash_idx;
    uint16_t      flash_dos;
    SeatProfile_t profiles[PROFILE_COUNT];
    uint16_t      fsr_from_acm;
    uint8_t       acm_seat_occupied;
    uint32_t      joy_center_cal;  /**< Calibrated joystick centre */
} SeatShared_t;
 
/* Shared state is accessible ONLY to SEAT sub-tasks via ecu_seat_internal.h (R2) */
 
/* ============================================================
 * SEAT ECU OPERATIONAL STATE
 * ============================================================ */
typedef enum {
    SEAT_STATE_IDLE    = 0,
    SEAT_STATE_RUNNING = 1,
    SEAT_STATE_ERROR   = 2,
    SEAT_STATE_STOPPED = 3
} seat_state_t;
 
typedef struct {
    seat_state_t state;
    uint16_t     current_angle;
    uint8_t      active_profile;
    uint8_t      seat_occupied;
    uint32_t     task_counter;
    uint32_t     error_counter;
} seat_status_t;
 
/* ============================================================
 * PUBLIC API — same pattern as ecu_bcm
 * ============================================================ */
osStatus_t           ecu_seat_init(void);
osStatus_t           ecu_seat_start_tasks(void);
osStatus_t           ecu_seat_stop(void);
const seat_status_t *ecu_seat_get_status(void);
seat_state_t         ecu_seat_get_state(void);
 
/* Servo helper (shared with sub-tasks) */
void Servo_SetAngle(uint16_t angle);
void seat_debug_print(void);  /* SWV status block — call from any task */
 
#ifdef __cplusplus
}
#endif
 
#endif /* ECU_SEAT_H */
 

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Activation des services */
#define ENABLE_BCM 1
#define ENABLE_ACM 0
#define ENABLE_SEAT 1
#define ENABLE_CAN 0   /* Désactivé : pas de bus CAN physique connecté (HAL_CAN_Start bloque) */
#define ENABLE_VSS 1
#define ENABLE_ECS 1

/* CAN bus — hardware bxCAN listen-only (500 kbit/s) */
#define CAN_BUS_BITRATE_KBPS        500u
#define CAN_LOG_UNKNOWN_IDS         1
#define CAN_INACTIVITY_TIMEOUT_MS   30000u

/* MPU6050 accelerometer presence (I2C).
 * Set to 0 when the sensor is absent/miswired: ACM_Sensors then uses a constant
 * 1g model and performs NO I2C access, so it never blocks ~53 ms on a timeout
 * and the WCET measurements stay stable. Set back to 1 once the wiring is fixed. */
/* BME280 environmental sensor (I2C) — ECU_ECS.
 * Set to 0 when absent/miswired: ECS uses a constant cabin model, NO I2C access,
 * so WCET stays stable. Set to 1 once BME280 is wired (SDO→GND = 0x76). */
#define ECS_BME280_PRESENT  0

#define ACM_MPU6050_PRESENT 0   /* MPU6050 absent/mauvais câblage (WHO_AM_I=0x70≠0x68).
                                  * Avec 0 → modèle 1g constant, AUCUN accès I2C,
                                  * plus de blocage ~212ms/re-probe → IWDG stable.
                                  * Remettre à 1 une fois le câblage I2C corrigé. */

#define ENABLE_FAULT_MANAGER 1
#define ENABLE_POWER_MANAGER 1
#define ENABLE_SCHEDULER_MONITOR 1  // Mesure WCET — désactivable en release

/* Politique d'ordonnancement (un seul actif) */
//#define SCHED_POLICY_RM         1   // Rate Monotonic (défaut)
// #define SCHED_POLICY_EDF     1   // Earliest Deadline First
 #define SCHED_POLICY_CBS     1   // Constant Bandwidth Server

/* Logging / debug */
#define APP_DEBUG_PRINTF 1

/* ── Per-service log filters ─────────────────────────────────────────────
 * Set to 1 to enable, 0 to silence. APP_DEBUG_PRINTF=0 silences ALL.
 * Currently: VSS only — change to 1 to re-enable other services.         */
#define APP_LOG_GENERIC 0   /* LOG_DEBUG() générique — BCM/ACM/SEAT/APP  */
#define APP_LOG_BCM     0   /* [BCM] body control messages               */
#define APP_LOG_ACM     0   /* [ACM] airbag/crash messages               */
#define APP_LOG_SEAT    0   /* [SEAT] joystick/profile messages          */
#define APP_LOG_VSS     1   /* [VSS] vehicle speed — ACTIVE              */
#define APP_LOG_ECS     0   /* [ECS] environmental / comfort messages    */
#define APP_LOG_SCHED   0   /* [SCHED] CBS scheduler registration        */
#define APP_LOG_APP     0   /* [APP] app_init start/ok messages          */
#define APP_LOG_WDG     0   /* [WDG] watchdog manager                    */
#define APP_LOG_FAULT   0   /* [FAULT] fault reports                     */

/* Measurement mode: silence the high-frequency per-iteration logs
 * ([JOY] angle, SEAT STATUS box, ACM lateral-impact) so the WCET CSV is not
 * interleaved/corrupted during a capture. Init logs + CSV stay visible.
 * Set to 0 to restore the full verbose output. */
#define MEASURE_QUIET 0   /* 1 = silences per-iteration logs | 0 = full VSS telemetry visible */

/* ── Synthetic CPU load (2nd experiment: overload) ──────────────────────────
 * Pure-software load tasks that busy-burn the CPU (no hardware) to push the
 * total utilisation past the RM bound and beyond U=1, so the RM/EDF/CBS
 * differences become visible. See Scheduler/Src/stress_load.c.
 *   ENABLE_STRESS  : 0 = off (nominal test 1), 1 = load tasks active.
 *   STRESS_PROFILE : 1 = "RM break"  (U~0.85: RM rejects, EDF/CBS still OK)
 *                    2 = "overload"  (U>1  : EDF cascade misses)
 *                    3 = "rogue"     (nominal + 1 task that overruns -> CBS isolates) */
#define ENABLE_STRESS   0
#define STRESS_PROFILE  1

/* Vehicle Profile Selection */
#if defined(VEHICLE_PROFILE_CITADINE)
  #include "vehicle_profiles/profile_citadine.h"
#elif defined(VEHICLE_PROFILE_SUV_HYBRID)
  #include "vehicle_profiles/profile_suv_hybrid.h"
#else
  #include "vehicle_profiles/profile_default.h"
#endif

#endif /* APP_CONFIG_H */

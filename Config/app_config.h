#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Activation des services */
#define ENABLE_BCM 1
#define ENABLE_ACM 1
#define ENABLE_SEAT 1
#define ENABLE_CAN 1

/* MPU6050 accelerometer presence (I2C).
 * Set to 0 when the sensor is absent/miswired: ACM_Sensors then uses a constant
 * 1g model and performs NO I2C access, so it never blocks ~53 ms on a timeout
 * and the WCET measurements stay stable. Set back to 1 once the wiring is fixed. */
#define ACM_MPU6050_PRESENT 1
#define ENABLE_FAULT_MANAGER 1
#define ENABLE_POWER_MANAGER 1
#define ENABLE_SCHEDULER_MONITOR 1  // Mesure WCET — désactivable en release

/* Politique d'ordonnancement (un seul actif) */
//#define SCHED_POLICY_RM         1   // Rate Monotonic (défaut)
// #define SCHED_POLICY_EDF     1   // Earliest Deadline First
 #define SCHED_POLICY_CBS     1   // Constant Bandwidth Server

/* Logging / debug */
#define APP_DEBUG_PRINTF 1

/* Measurement mode: silence the high-frequency per-iteration logs
 * ([JOY] angle, SEAT STATUS box, ACM lateral-impact) so the WCET CSV is not
 * interleaved/corrupted during a capture. Init logs + CSV stay visible.
 * Set to 0 to restore the full verbose output. */
#define MEASURE_QUIET 1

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

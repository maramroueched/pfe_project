#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Activation des services */
#define ENABLE_BCM 1
#define ENABLE_FAULT_MANAGER 1
#define ENABLE_POWER_MANAGER 1
#define ENABLE_SCHEDULER_MONITOR 1  // Mesure WCET — désactivable en release

/* Politique d'ordonnancement (un seul actif) */
#define SCHED_POLICY_RM         1   // Rate Monotonic (défaut)
// #define SCHED_POLICY_EDF     0   // Earliest Deadline First
// #define SCHED_POLICY_CBS     0   // Constant Bandwidth Server

/* Logging / debug */
#define APP_DEBUG_PRINTF 1

/* Vehicle Profile Selection */
#if defined(VEHICLE_PROFILE_CITADINE)
  #include "vehicle_profiles/profile_citadine.h"
#elif defined(VEHICLE_PROFILE_SUV_HYBRID)
  #include "vehicle_profiles/profile_suv_hybrid.h"
#else
  #include "vehicle_profiles/profile_default.h"
#endif

#endif /* APP_CONFIG_H */
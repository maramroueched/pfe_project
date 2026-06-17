/**
 ******************************************************************************
 * @file    : ecu_acm_internal.h
 * @brief   : ACM internal shared state — R2 compliance
 * @note    : This header is ONLY for files inside Services/ECU_ACM/
 *            It MUST NOT be included from outside the ACM service.
 *            The public API (ecu_acm.h) no longer exposes these externs.
 ******************************************************************************
 */

#ifndef ECU_ACM_INTERNAL_H
#define ECU_ACM_INTERNAL_H

#include "ecu_acm.h"

/* ============================================================
 * SHARED STATE — defined in ecu_acm.c, used by ACM sub-tasks
 * ============================================================ */
extern volatile ACM_SensorData_t   acm_sensor_data;
extern volatile ACM_DecisionData_t acm_decision_data;
extern volatile ACM_SafetyData_t   acm_safety_data;

/* Mutexes shared with sub-tasks */
extern osMutexId_t g_acm_mutex_adc;
extern osMutexId_t g_acm_mutex_i2c;

/* System startup tick (for startup debounce) */
extern volatile uint32_t acm_startup_tick;

#endif /* ECU_ACM_INTERNAL_H */

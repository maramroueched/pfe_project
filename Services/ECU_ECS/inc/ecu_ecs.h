/**
 ******************************************************************************
 * @file    : ecu_ecs.h
 * @brief   : Environmental & Comfort System (ECU_ECS) — Interface publique
 * @description : Service logiciel de gestion de l'environnement cabine.
 *               Mesure température, humidité et pression via BME280 (I2C).
 *               Contexte automobile : alimentation HVAC/climatisation,
 *               détection buée (point de rosée), compensation altitude.
 *               (Klimasteuergerät ECU — terminologie VW/BMW)
 ******************************************************************************
 */

#ifndef ECU_ECS_H
#define ECU_ECS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"
#include "task_priorities.h"

typedef enum {
    ECS_STATE_IDLE    = 0,
    ECS_STATE_RUNNING = 1,
    ECS_STATE_ERROR   = 2,
    ECS_STATE_STOPPED = 3
} ecs_state_t;

typedef struct {
    float    temp_c;              /* Température cabine (°C) */
    float    humidity_pct;        /* Humidité relative (%) */
    float    pressure_pa;         /* Pression atmosphérique (Pa) */
    float    dew_point_c;         /* Point de rosée (°C) — anti-buée HVAC */
    float    altitude_m;          /* Altitude estimée (m) depuis pression */

    uint8_t  sensor_fault_flag;   /* 1 = capteur absent ou lecture I2C échouée */
    uint8_t  comfort_cold_flag;   /* 1 si T < ECS_COMFORT_TEMP_MIN_C */
    uint8_t  comfort_hot_flag;    /* 1 si T > ECS_COMFORT_TEMP_MAX_C */
    uint8_t  high_humidity_flag;  /* 1 si HR > ECS_HIGH_HUMIDITY_PCT */

    uint32_t cycle_count;
    uint32_t fault_count;
} ECS_Data_t;

typedef struct {
    ecs_state_t state;
    uint8_t     sensor_fault;
    uint32_t    task_counter;
    uint32_t    error_counter;
} ecs_status_t;

osStatus_t          ecu_ecs_init(void);
osStatus_t          ecu_ecs_start_tasks(void);
osStatus_t          ecu_ecs_stop(void);
const ecs_status_t *ecu_ecs_get_status(void);
ecs_state_t         ecu_ecs_get_state(void);
const ECS_Data_t   *ecu_ecs_get_data(void);

#ifdef __cplusplus
}
#endif

#endif /* ECU_ECS_H */

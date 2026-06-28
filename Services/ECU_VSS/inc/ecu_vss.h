/**
 ******************************************************************************
 * @file    : ecu_vss.h
 * @brief   : Vehicle Speed Service (ECU_VSS) — Interface publique
 * @description : Service logiciel qui estime la vitesse véhicule à partir
 *               d'un potentiomètre sur PA5 (ADC1_IN5).
 *               Pipeline : validation ADC → moyenne 64 pts → IIR →
 *                          vitesse → accélération → événements →
 *                          distance → énergie cinétique → stats → DataBus.
 ******************************************************************************
 */

#ifndef ECU_VSS_H
#define ECU_VSS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"
#include "task_priorities.h"

/* ============================================================
 * ÉTAT OPÉRATIONNEL
 * ============================================================ */
typedef enum {
    VSS_STATE_IDLE    = 0,
    VSS_STATE_RUNNING = 1,
    VSS_STATE_ERROR   = 2,
    VSS_STATE_STOPPED = 3
} vss_state_t;

/* ============================================================
 * DONNÉES CALCULÉES — publiées sur le DataBus
 * ============================================================ */
typedef struct {
    /* Vitesse */
    float    speed_raw_kmh;        /* Vitesse brute (après moyenne glissante) */
    float    speed_filtered_kmh;   /* Vitesse filtrée IIR */
    float    speed_prev_kmh;       /* Vitesse cycle précédent (pour accel) */

    /* Accélération */
    float    acceleration_ms2;     /* Accélération longitudinale m/s² */

    /* Distance & énergie */
    float    distance_m;           /* Distance cumulée en mètres */
    float    kinetic_energy_J;     /* Énergie cinétique ½mv² (masse simulée) */

    /* Statistiques glissantes (calculées toutes les 50 cycles = 1 s) */
    float    avg_speed_kmh;
    float    max_speed_kmh;
    float    min_speed_kmh;
    float    stddev_speed_kmh;

    /* Flags événements */
    uint8_t  high_speed_flag;      /* 1 si vitesse > VSS_OVERSPEED_KMH */
    uint8_t  harsh_braking_flag;   /* 1 si accel < VSS_HARSH_BRAKE_MS2 */
    uint8_t  harsh_accel_flag;     /* 1 si accel > VSS_HARSH_ACCEL_MS2 */
    uint8_t  sensor_fault_flag;    /* 1 si défaut capteur détecté */

    /* Diagnostic */
    uint32_t cycle_count;
    uint32_t fault_count;
} VSS_Data_t;

/* ============================================================
 * STATUT DU SERVICE
 * ============================================================ */
typedef struct {
    vss_state_t state;
    uint8_t     sensor_fault;
    uint32_t    task_counter;
    uint32_t    error_counter;
} vss_status_t;

/* ============================================================
 * API PUBLIQUE
 * ============================================================ */
osStatus_t          ecu_vss_init(void);
osStatus_t          ecu_vss_start_tasks(void);
osStatus_t          ecu_vss_stop(void);
const vss_status_t *ecu_vss_get_status(void);
vss_state_t         ecu_vss_get_state(void);

/* Accès direct aux données calculées (lecture seule) */
const VSS_Data_t   *ecu_vss_get_data(void);

#ifdef __cplusplus
}
#endif

#endif /* ECU_VSS_H */

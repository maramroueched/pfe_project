/**
 ******************************************************************************
 * @file    : ecu_vss.c
 * @brief   : Vehicle Speed Service — Service principal
 * @note    : Gère le cycle de vie de la tâche ECU_VSS.
 *            Pattern identique à ecu_acm.c / ecu_bcm.c.
 ******************************************************************************
 */

#include "ecu_vss.h"
#include "vss_task.h"
#include "app_log.h"
#include <string.h>

/* ============================================================
 * ÉTAT INTERNE
 * ============================================================ */
static vss_status_t s_vss_status = {
    .state         = VSS_STATE_IDLE,
    .sensor_fault  = 0u,
    .task_counter  = 0u,
    .error_counter = 0u
};

/* ============================================================
 * API PUBLIQUE
 * ============================================================ */

/**
 * @brief Initialise le service ECU_VSS.
 *        Prépare les ressources internes et la tâche VSS.
 */
osStatus_t ecu_vss_init(void)
{
    LOG_VSS("[VSS] ========== INIT START ==========\r\n");

    if (vss_task_init() != osOK) {
        LOG_VSS("[VSS] vss_task_init failed\r\n");
        s_vss_status.state = VSS_STATE_ERROR;
        s_vss_status.error_counter++;
        return osError;
    }
    LOG_VSS("[VSS] vss_task_init ok\r\n");

    s_vss_status.state = VSS_STATE_IDLE;
    LOG_VSS("[VSS] ========== INIT COMPLETE ==========\r\n");
    return osOK;
}

/**
 * @brief Démarre la tâche FreeRTOS ECU_VSS.
 */
osStatus_t ecu_vss_start_tasks(void)
{
    if (s_vss_status.state != VSS_STATE_IDLE) {
        return osErrorResource;
    }

    if (vss_task_start() != osOK) {
        LOG_VSS("[VSS] vss_task_start failed\r\n");
        s_vss_status.state = VSS_STATE_ERROR;
        s_vss_status.error_counter++;
        return osError;
    }
    LOG_VSS("[VSS] vss_task_start ok\r\n");

    s_vss_status.state = VSS_STATE_RUNNING;
    return osOK;
}

/**
 * @brief Arrête la tâche ECU_VSS.
 */
osStatus_t ecu_vss_stop(void)
{
    if (s_vss_status.state != VSS_STATE_RUNNING) {
        return osErrorResource;
    }

    if (vss_task_stop() != osOK) {
        s_vss_status.error_counter++;
        return osError;
    }

    s_vss_status.state = VSS_STATE_STOPPED;
    return osOK;
}

const vss_status_t *ecu_vss_get_status(void)
{
    const VSS_Data_t *d = ecu_vss_get_data();
    if (d != NULL) {
        s_vss_status.sensor_fault  = d->sensor_fault_flag;
        s_vss_status.task_counter  = d->cycle_count;
        s_vss_status.error_counter = d->fault_count;
    }
    return &s_vss_status;
}

vss_state_t ecu_vss_get_state(void)
{
    return s_vss_status.state;
}

const VSS_Data_t *ecu_vss_get_data(void)
{
    return vss_task_get_data();
}

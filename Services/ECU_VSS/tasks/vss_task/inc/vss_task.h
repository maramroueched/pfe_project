/**
 ******************************************************************************
 * @file    : vss_task.h
 * @brief   : ECU_VSS Task — Interface interne
 * @description : Header interne de la tâche de calcul de vitesse.
 *               Expose l'API init/start/stop + accès aux données calculées.
 ******************************************************************************
 */

#ifndef VSS_TASK_H
#define VSS_TASK_H

#include "cmsis_os2.h"
#include "ecu_vss.h"

/* ============================================================
 * API interne (utilisée uniquement par ecu_vss.c)
 * ============================================================ */
osStatus_t        vss_task_init(void);
osStatus_t        vss_task_start(void);
osStatus_t        vss_task_stop(void);
void              vss_task_fn(void *argument);

/* Accès en lecture seule aux données calculées */
const VSS_Data_t *vss_task_get_data(void);

#endif /* VSS_TASK_H */

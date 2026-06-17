/*
 * svc_can_reader.c — Service de lecture CAN et publication dans le DataBus
 *
 * Rôle de cette couche (Service / SWC) :
 *   1. Extraire les frames brutes de la queue BSP_CAN
 *   2. Les passer à CAN_Gateway_ProcessFrame() pour décodage
 *   3. Lire les résultats via les getters du gateway
 *   4. Publier dans le DataBus → accessible à toutes les tâches métier
 *
 * CORRECTION Point 2 + Point 3 :
 *   Avant : can_gateway.c appelait DataBus_Write() directement (violation couche).
 *   Après : svc_can_reader est le SEUL producteur DataBus pour les signaux CAN.
 *           Le gateway décode, le service publie. Séparation claire des rôles.
 *
 * Flux correct :
 *   BSP_CAN (queue) → can_reader_task → CAN_Gateway_ProcessFrame()
 *                                     ↓ (getters)
 *                                     → DataBus_Write(SIG_CAN_*)
 *
 * Ce que cette couche NE fait PAS :
 *   - Accéder à HAL_CAN directement → c'est bsp_can.c
 *   - Décoder les octets CAN → c'est can_gateway.c
 */

#include "svc_can_reader.h"
#include "bsp_can.h"
#include "can_gateway.h"
#include "databus.h"        /* DataBus_Write() — légitime ici : on est côté Service */
#include "signals.h"        /* SIG_CAN_* — identifiants des slots DataBus          */
#include "fault.h"
#include "fault_codes.h"
#include "app_config.h"
#include "task_priorities.h"
#include "scheduler.h"      /* Scheduler_RegisterTask() */
#include "wcet_monitor.h"   /* WCET_START / WCET_STOP — measure this service too */
#include "FreeRTOS.h"       /* pdMS_TO_TICKS, StackType_t */
#include "cmsis_os2.h"
#include "bsp_uart.h"       /* Pour les logs debug */
#include <stdio.h>
#include <string.h>

/* ============================================================
 * Variables privées
 * ============================================================ */

static osMessageQueueId_t       s_frame_queue = NULL;
static svc_can_reader_status_t  s_status      = { 0 };

/* ============================================================
 * Publication DataBus — appelée après chaque ProcessFrame()
 * ============================================================
 *
 * Pourquoi centraliser ici et pas dans le gateway ?
 *   Le DataBus est une couche "service" (middleware métier).
 *   Un driver (can_gateway) ne peut pas dépendre d'un middleware —
 *   ça inverserait la hiérarchie des couches.
 *   svc_can_reader est dans la bonne couche pour faire ce pont.
 *
 * Pourquoi republier à chaque frame même si la valeur n'a pas changé ?
 *   Le DataBus porte aussi l'information de fraîcheur (timestamp implicite).
 *   Un signal non republié depuis 500 ms est considéré périmé par les
 *   consommateurs qui vérifient data_valid.
 */
static void publish_decoded_signals(uint32_t frame_id)
{
    /* On ne publie que le signal correspondant à la frame reçue.
     * Pas besoin de republier les 3 signaux à chaque frame — optimisation CPU.
     *
     * Note : le gateway a déjà mis à jour sa variable interne dans decode_*().
     * On fait juste la copie vers le DataBus ici.
     */
    switch (frame_id)
    {
    case CAN_ID_VEHICLE_SPEED: {
        can_vehicle_speed_t speed = CAN_Gateway_GetVehicleSpeed();
        signal_value_t val;
        val.u16 = speed.speed_kmh;
        DataBus_Write(SIGNAL_CAN_VEHICLE_SPEED, &val);
        break;
    }

    case CAN_ID_ENGINE_DATA: {
        can_engine_data_t engine = CAN_Gateway_GetEngineData();
        signal_value_t val;
        val.u16 = engine.rpm;
        DataBus_Write(SIGNAL_CAN_ENGINE_DATA_RPM, &val);
        val.s8 = engine.coolant_temp_c;  // ou u8 selon ta préférence
        DataBus_Write(SIGNAL_CAN_ENGINE_TEMP, &val);
        break;
    }

    case CAN_ID_BRAKE_STATUS: {
        can_brake_status_t brakes = CAN_Gateway_GetBrakeStatus();
        signal_value_t val;
        val.u8 = brakes.brake_pressed ? 1u : 0u;
        DataBus_Write(SIGNAL_CAN_BRAKE_PRESSED, &val);
        break;
    }

        default:
            /* Trame inconnue — pas de signal DataBus associé, rien à publier */
            break;
    }
}

/* ============================================================
 * Tâche FreeRTOS
 * ============================================================ */

static void can_reader_task(void *arg)
{
    (void)arg;

    bsp_can_frame_t frame;

    for (;;) {
        /*
         * Attente d'une frame dans la queue.
         * Timeout = TASK_CAN_READER_PERIOD_MS (défini dans task_priorities.h).
         * Même sans frame, la tâche se réveille périodiquement pour
         * mettre à jour les compteurs de diagnostic.
         */
        osStatus_t status = osMessageQueueGet(s_frame_queue,
                                              &frame,
                                              NULL,
                                              pdMS_TO_TICKS(TASK_CAN_READER_PERIOD_MS));

        if (status == osOK) {
            /* Mesure du temps de traitement utile uniquement (l'attente
             * bloquante sur la queue ci-dessus est volontairement exclue). */
            WCET_START(TASK_CAN_READER);

            /* Frame disponible → traitement */
            s_status.frames_consumed++;
            s_status.last_can_id = frame.id;

            /* Étape 1 : décodage dans les variables internes du gateway */
            CAN_Gateway_ProcessFrame(&frame);

            /* Étape 2 : publication dans le DataBus (rôle du service, pas du driver) */
            publish_decoded_signals(frame.id);

            /* Log des IDs inconnus (utile pour cartographier le bus) */
            can_gateway_stats_t gw_stats = CAN_Gateway_GetStats();
            if (gw_stats.last_seen_id == frame.id &&
                /* Vérifie si c'est une frame inconnue :
                 * compare le compteur actuel avec celui de la frame précédente */
                (gw_stats.frames_unknown > s_status.unknown_ids_count))
            {
                s_status.unknown_ids_count = gw_stats.frames_unknown;

#if DEBUG_ENABLED && (DEBUG_CURRENT_LEVEL >= DEBUG_LEVEL_VERBOSE)
                char log_buf[64];
                snprintf(log_buf, sizeof(log_buf),
                         "[CAN] ID inconnue: 0x%03lX DLC=%u\r\n",
                         (unsigned long)frame.id, frame.dlc);
                BSP_UART_Transmit((uint8_t *)log_buf, strlen(log_buf));
#endif
            }

            WCET_STOP(TASK_CAN_READER);

        } else if (status == osErrorTimeout) {
            /*
             * Timeout normal — pas de frame pendant TASK_CAN_READER_PERIOD_MS.
             * Le bus est peut-être silencieux (véhicule éteint).
             * Power_Manager détectera l'inactivité via BSP_CAN_GetLastActivityTick().
             */
        } else {
            /* Erreur inattendue sur la queue */
            Fault_Report(FAULT_CAN_QUEUE_ERROR, FAULT_SEVERITY_WARNING);
        }

        /* Mise à jour du compteur de drops BSP */
        s_status.queue_drops = BSP_CAN_GetDropCount();
    }
}

/* ============================================================
 * Implémentation publique
 * ============================================================ */

int svc_can_reader_init(void)
{
    CAN_Gateway_Init();

    s_frame_queue = BSP_CAN_GetFrameQueue();
    if (s_frame_queue == NULL) {
        Fault_Report(FAULT_CAN_INIT_FAILED, FAULT_SEVERITY_CRITICAL);
        return -1;
    }

    memset(&s_status, 0, sizeof(s_status));
    return 0;
}

int svc_can_reader_start_tasks(void)
{
    osThreadId_t handle = osThreadNew(
        can_reader_task,
        NULL,
        &(osThreadAttr_t){
            .name       = TASK_CAN_READER_NAME,
            .stack_size = TASK_CAN_READER_STACK * sizeof(StackType_t),
            .priority   = (osPriority_t)TASK_CAN_READER_PRIORITY,
        }
    );

    if (handle == NULL) {
        Fault_Report(FAULT_CAN_INIT_FAILED, FAULT_SEVERITY_CRITICAL);
        return -1;
    }

    /* Register period + WCET so the monitor scores this service like the others
     * (correct deadline detection instead of the default 1000 ms). */
    Scheduler_RegisterTask((TaskHandle_t)handle,
                           TASK_CAN_READER_PERIOD_MS,
                           TASK_CAN_READER_WCET_US);

    return 0;
}

svc_can_reader_status_t svc_can_reader_get_status(void)
{
    return s_status;
}

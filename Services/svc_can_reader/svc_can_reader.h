#ifndef SVC_CAN_READER_H
#define SVC_CAN_READER_H

/*
 * svc_can_reader.h — Service de lecture CAN
 *
 * Ce SWC (Software Component) joue le rôle de consommateur
 * de la queue BSP_CAN et de producteur de données dans le DataBus.
 *
 * Il ne connaît pas le hardware CAN directement (règle R1).
 * Il passe par bsp_can.h pour la queue et can_gateway.h pour le décodage.
 *
 * Cycle de vie :
 *   app_init.c appelle svc_can_reader_init()
 *   puis       svc_can_reader_start_tasks()
 *   La tâche FreeRTOS tourne ensuite indéfiniment.
 */

#include <stdint.h>

/* ============================================================
 * Ports de sortie du SWC (ce que ce service produit)
 * ============================================================
 * Les données sont publiées dans le DataBus, pas retournées
 * directement. Ces types documentent ce qui est produit.
 */

typedef struct {
    uint32_t frames_consumed;    /* Frames traitées depuis le démarrage */
    uint32_t queue_drops;        /* Frames perdues (BSP_CAN_GetDropCount) */
    uint32_t unknown_ids_count;  /* IDs non reconnus par le gateway */
    uint32_t last_can_id;        /* Dernier CAN ID traité */
} svc_can_reader_status_t;

/* ============================================================
 * API
 * ============================================================ */

/**
 * @brief  Initialise le service.
 * Appelle CAN_Gateway_Init() et récupère la queue BSP.
 * @return 0 si succès, -1 si la queue BSP n'est pas disponible.
 */
int svc_can_reader_init(void);

/**
 * @brief  Crée la tâche FreeRTOS du service.
 * À appeler après svc_can_reader_init() et avant osKernelStart().
 * @return osOK si succès.
 */
int svc_can_reader_start_tasks(void);

/**
 * @brief  Retourne le statut courant du service.
 * Utilisé par svc_system_monitor pour les rapports diagnostics.
 */
svc_can_reader_status_t svc_can_reader_get_status(void);

#endif /* SVC_CAN_READER_H */

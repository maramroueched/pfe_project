#ifndef BSP_CAN_H
#define BSP_CAN_H

/*
 * bsp_can.h — Board Support Package pour CAN1 (hardware bxCAN)
 *
 * Mode opératoire : LISTEN-ONLY via transceiver (broche S à 3.3V sur SN65HVD230).
 * Le STM32 ne transmet pas sur le bus véhicule — lecture seule.
 *
 * Couche la plus basse du stack CAN :
 *   bxCAN ISR → queue FreeRTOS → svc_can_reader → can_gateway → DataBus
 */

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"
#include <stdint.h>
#include <stdbool.h>

#define BSP_CAN_QUEUE_DEPTH     32u

typedef struct {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
    uint32_t timestamp_ms;
    bool     is_extended;
    bool     is_remote;
} bsp_can_frame_t;

HAL_StatusTypeDef BSP_CAN_Init(CAN_HandleTypeDef *hcan);
osMessageQueueId_t BSP_CAN_GetFrameQueue(void);
uint32_t BSP_CAN_GetLastActivityTick(void);
uint32_t BSP_CAN_GetRxCount(void);
uint32_t BSP_CAN_GetDropCount(void);

#endif /* BSP_CAN_H */

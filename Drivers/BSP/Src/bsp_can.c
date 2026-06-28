/*
 * bsp_can.c — Implémentation BSP CAN1 (hardware bxCAN)
 *
 * L'ISR HAL pousse les trames reçues dans une queue FreeRTOS ;
 * svc_can_reader consomme la queue et délègue le décodage à can_gateway.
 */

#include "bsp_can.h"
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include <string.h>

static CAN_HandleTypeDef *s_hcan = NULL;
static osMessageQueueId_t s_frame_queue = NULL;
static volatile uint32_t s_last_activity_tick = 0u;
static volatile uint32_t s_rx_count = 0u;
static volatile uint32_t s_drop_count = 0u;

HAL_StatusTypeDef BSP_CAN_Init(CAN_HandleTypeDef *hcan)
{
    if (hcan == NULL) {
        return HAL_ERROR;
    }
    s_hcan = hcan;

    s_frame_queue = osMessageQueueNew(BSP_CAN_QUEUE_DEPTH,
                                      sizeof(bsp_can_frame_t),
                                      NULL);
    if (s_frame_queue == NULL) {
        return HAL_ERROR;
    }

    CAN_FilterTypeDef filter_config = {
        .FilterIdHigh         = 0x0000u,
        .FilterIdLow          = 0x0000u,
        .FilterMaskIdHigh     = 0x0000u,
        .FilterMaskIdLow      = 0x0000u,
        .FilterFIFOAssignment = CAN_RX_FIFO0,
        .FilterBank           = 0u,
        .FilterMode           = CAN_FILTERMODE_IDMASK,
        .FilterScale          = CAN_FILTERSCALE_32BIT,
        .FilterActivation     = CAN_FILTER_ENABLE,
        .SlaveStartFilterBank   = 14u,
    };

    if (HAL_CAN_ConfigFilter(s_hcan, &filter_config) != HAL_OK) {
        return HAL_ERROR;
    }

    if (HAL_CAN_Start(s_hcan) != HAL_OK) {
        return HAL_ERROR;
    }

    if (HAL_CAN_ActivateNotification(s_hcan,
            CAN_IT_RX_FIFO0_MSG_PENDING |
            CAN_IT_BUSOFF |
            CAN_IT_ERROR) != HAL_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

osMessageQueueId_t BSP_CAN_GetFrameQueue(void)
{
    return s_frame_queue;
}

uint32_t BSP_CAN_GetLastActivityTick(void)
{
    return s_last_activity_tick;
}

uint32_t BSP_CAN_GetRxCount(void)
{
    return s_rx_count;
}

uint32_t BSP_CAN_GetDropCount(void)
{
    return s_drop_count;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance != CAN1) {
        return;
    }

    CAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rx_header, rx_data) != HAL_OK) {
        return;
    }

    bsp_can_frame_t frame;
    frame.id           = (rx_header.IDE == CAN_ID_EXT) ? rx_header.ExtId : rx_header.StdId;
    frame.dlc          = (uint8_t)rx_header.DLC;
    frame.is_extended  = (rx_header.IDE == CAN_ID_EXT);
    frame.is_remote    = (rx_header.RTR == CAN_RTR_REMOTE);
    frame.timestamp_ms = osKernelGetTickCount();

    memcpy(frame.data, rx_data, frame.dlc);
    if (frame.dlc < 8u) {
        memset(&frame.data[frame.dlc], 0, 8u - frame.dlc);
    }

    s_last_activity_tick = frame.timestamp_ms;
    s_rx_count++;

    if (osMessageQueuePut(s_frame_queue, &frame, 0u, 0u) != osOK) {
        s_drop_count++;
    }
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
}

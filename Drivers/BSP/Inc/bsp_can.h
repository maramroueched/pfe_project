#ifndef BSP_CAN_H
#define BSP_CAN_H

/*
 * bsp_can.h — BSP CAN abstraction (lowest layer of the CAN stack)
 *
 * Layering (AUTOSAR-inspired, see Protocol/README.md):
 *
 *   [ ECU tasks ]            consume DataBus signals
 *        ▲
 *   [ svc_can_reader ]       Service / SWC — bridges gateway → DataBus
 *        ▲
 *   [ can_gateway ]          COM — decodes raw frames into typed PDUs
 *        ▲
 *   [ bsp_can (THIS) ]       MCAL/BSP — owns the RX queue and the hardware
 *
 * Responsibility of this layer:
 *   - Own a FreeRTOS message queue of raw CAN frames.
 *   - Expose that queue to the service layer (BSP_CAN_GetFrameQueue).
 *   - Account for dropped frames and last bus activity (diagnostics / power).
 *
 * Hardware note:
 *   The STM32F407 bxCAN peripheral is not configured in this build
 *   (no MX_CANx_Init, HAL_CAN module disabled). This BSP therefore provides a
 *   *virtual CAN* transport built on a software queue — identical in interface
 *   to a hardware-backed driver. To move to real bxCAN, only this file changes:
 *   feed BSP_CAN_OnFrameReceived() from the HAL_CAN_RxFifo0MsgPendingCallback()
 *   ISR; the upper layers stay untouched.
 */

#include <stdint.h>
#include "cmsis_os2.h"

/* Maximum CAN classic payload (Data Length Code domain). */
#define BSP_CAN_MAX_DLC   8u

/* Depth of the RX frame queue. Sized for a short burst before the
 * high-priority svc_can_reader task drains it. */
#define BSP_CAN_RX_QUEUE_DEPTH   16u

/* Raw CAN frame as handed to the upper layers. */
typedef struct {
    uint32_t id;                    /* 11-bit standard (or 29-bit extended) identifier */
    uint8_t  dlc;                   /* Number of valid bytes in data[] (0..8)           */
    uint8_t  data[BSP_CAN_MAX_DLC]; /* Payload                                          */
    uint32_t timestamp;             /* osKernelGetTickCount() at reception              */
} bsp_can_frame_t;

/**
 * @brief  Initialise the CAN BSP: create the RX frame queue and reset counters.
 *         Must be called once from App_Init(), before svc_can_reader_init().
 * @return 0 on success, -1 if the queue could not be created.
 */
int BSP_CAN_Init(void);

/**
 * @brief  Return the RX frame queue handle (elements are bsp_can_frame_t).
 *         The service layer blocks on this queue with osMessageQueueGet().
 * @return Queue handle, or NULL if BSP_CAN_Init() has not run / failed.
 */
osMessageQueueId_t BSP_CAN_GetFrameQueue(void);

/**
 * @brief  Push a received frame into the RX queue (RX path).
 *         Task-context entry point — simulates / replaces a hardware RX ISR.
 *         Safe to call before the kernel starts (frames are simply dropped if
 *         the queue is full). Updates the last-activity tick and drop counter.
 * @param  frame  Frame to enqueue (copied).
 * @return 0 if enqueued, -1 if dropped (queue full) or invalid argument.
 */
int BSP_CAN_OnFrameReceived(const bsp_can_frame_t *frame);

/**
 * @brief  Push a received frame from ISR context (RX path).
 *         Use this variant from a real HAL_CAN RX interrupt callback.
 * @param  frame  Frame to enqueue (copied).
 * @return 0 if enqueued, -1 if dropped or invalid argument.
 */
int BSP_CAN_OnFrameReceivedFromISR(const bsp_can_frame_t *frame);

/**
 * @brief  Transmit a frame on the bus (TX path).
 *         On the virtual transport this is a no-op stub returning success;
 *         on real bxCAN it would call HAL_CAN_AddTxMessage().
 * @return 0 on success, -1 on error.
 */
int BSP_CAN_Send(const bsp_can_frame_t *frame);

/**
 * @brief  Number of RX frames dropped because the queue was full.
 *         Read by svc_can_reader for diagnostics.
 */
uint32_t BSP_CAN_GetDropCount(void);

/**
 * @brief  Kernel tick of the last received frame.
 *         Used by Power_Manager to detect a silent bus (vehicle off).
 */
uint32_t BSP_CAN_GetLastActivityTick(void);

#endif /* BSP_CAN_H */

/*
 * bsp_can.c — BSP CAN abstraction implementation (virtual-CAN transport)
 *
 * See bsp_can.h for the layering rationale. This layer owns the RX queue and
 * the bus-activity / drop diagnostics. It performs NO decoding (that is the
 * can_gateway's job) and NEVER touches the DataBus (that is svc_can_reader's
 * job) — keeping the dependency direction strictly bottom-up.
 */

#include "bsp_can.h"
#include <string.h>

/* ============================================================
 * Private state
 * ============================================================ */

static osMessageQueueId_t s_rx_queue          = NULL;
static uint32_t           s_drop_count        = 0u;
static uint32_t           s_last_activity_tick = 0u;

/* ============================================================
 * Lifecycle
 * ============================================================ */

int BSP_CAN_Init(void)
{
    s_drop_count         = 0u;
    s_last_activity_tick = 0u;

    if (s_rx_queue == NULL) {
        s_rx_queue = osMessageQueueNew(BSP_CAN_RX_QUEUE_DEPTH,
                                       sizeof(bsp_can_frame_t),
                                       NULL);
    }

    return (s_rx_queue != NULL) ? 0 : -1;
}

osMessageQueueId_t BSP_CAN_GetFrameQueue(void)
{
    return s_rx_queue;
}

/* ============================================================
 * RX path
 * ============================================================ */

/* Shared enqueue helper. timeout == 0 keeps both task- and ISR-context callers
 * non-blocking (osMessageQueuePut from ISR requires a zero timeout). */
static int can_enqueue(const bsp_can_frame_t *frame)
{
    if (frame == NULL || s_rx_queue == NULL) {
        return -1;
    }

    /* Stamp activity even when the queue is full: the bus is alive regardless
     * of whether we had room to buffer the frame. */
    s_last_activity_tick = (uint32_t)osKernelGetTickCount();

    if (osMessageQueuePut(s_rx_queue, frame, 0u, 0u) != osOK) {
        s_drop_count++;
        return -1;
    }

    return 0;
}

int BSP_CAN_OnFrameReceived(const bsp_can_frame_t *frame)
{
    return can_enqueue(frame);
}

int BSP_CAN_OnFrameReceivedFromISR(const bsp_can_frame_t *frame)
{
    /* osMessageQueuePut is ISR-safe when called with a zero timeout, which is
     * exactly what can_enqueue() uses. */
    return can_enqueue(frame);
}

/* ============================================================
 * TX path
 * ============================================================ */

int BSP_CAN_Send(const bsp_can_frame_t *frame)
{
    if (frame == NULL || frame->dlc > BSP_CAN_MAX_DLC) {
        return -1;
    }

    /* Virtual transport: nothing physical to drive. On real bxCAN this would
     * build a CAN_TxHeaderTypeDef from `frame` and call HAL_CAN_AddTxMessage().
     * Returning success keeps producers (e.g. a future ACM→bus gateway)
     * decoupled from the transport implementation. */
    return 0;
}

/* ============================================================
 * Diagnostics
 * ============================================================ */

uint32_t BSP_CAN_GetDropCount(void)
{
    return s_drop_count;
}

uint32_t BSP_CAN_GetLastActivityTick(void)
{
    return s_last_activity_tick;
}

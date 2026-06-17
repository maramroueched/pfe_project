/**
 ******************************************************************************
 * @file    : seat_vcan_rx.c
 * @brief   : SEAT Virtual CAN Rx Task — simulation of VCAN via DataBus polling
 ******************************************************************************
 */

#include <stdio.h>
#include "seat_vcan_rx.h"
#include "../../../src/ecu_seat_internal.h"  /* R2: shared state (g_seat) */
#include "app_log.h"                          /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"

/* Private handle */
static osThreadId_t task_id = NULL;

/* ── Public API ── */

osStatus_t seat_vcan_rx_init(void)
{
    return osOK;
}

osStatus_t seat_vcan_rx_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = SEAT_VCAN_RX_TASK_NAME,
        .stack_size = SEAT_VCAN_RX_TASK_STACK_SIZE * 4u,
        .priority   = SEAT_VCAN_RX_TASK_PRIORITY,
    };
    task_id = osThreadNew(seat_vcan_rx_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_SEAT_TASK_CREATE_FAIL, FAULT_SEVERITY_WARNING);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           SEAT_VCAN_RX_TASK_PERIOD_MS,
                           SEAT_VCAN_RX_TASK_WCET_US);
    return osOK;
}

osStatus_t seat_vcan_rx_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void seat_vcan_rx_task(void *argument)
{
    (void)argument;

    LOG_DEBUG("[SEAT_VCAN_RX_TASK] ===== TASK ENTRY POINT =====\r\n");

    uint32_t last_fsr = 0xFFFFFFFFu; /* impossible sentinel */

    for (;;) {
        WCET_START(TASK_SEAT_VCAN_RX);

        /* Pull the seat-occupancy data published by ACM over the DataBus into the
         * SEAT shared state. Without this, fsr_from_acm / acm_seat_occupied had no
         * writer and the seat module reported "VIDE" forever. */
        signal_value_t sv;
        if (DataBus_Read(SIGNAL_ACM_FSR_VALUE, &sv) == DATABUS_OK) {
            g_seat.fsr_from_acm = sv.u16;
        }
        if (DataBus_Read(SIGNAL_ACM_SEAT_OCCUPIED, &sv) == DATABUS_OK) {
            g_seat.acm_seat_occupied = sv.u8;
            g_seat.seat_occupied     = (sv.u8 != 0u);
        }

        /* Only log when FSR value changes — silent otherwise */
        if (g_seat.fsr_from_acm != last_fsr) {
            last_fsr = g_seat.fsr_from_acm;
            LOG_DEBUG("[VCAN] FSR from ACM changed -> %u (occupied=%u)\r\n",
                      g_seat.fsr_from_acm, (unsigned)g_seat.acm_seat_occupied);
        }

        WCET_STOP(TASK_SEAT_VCAN_RX);
        osDelay(SEAT_VCAN_RX_TASK_PERIOD_MS);
    }
}
/**
 ******************************************************************************
 * @file    : ecu_seat_internal.h
 * @brief   : SEAT internal shared state — R2 compliance
 * @note    : This header is ONLY for files inside Services/ECU_SEAT/
 *            It MUST NOT be included from outside the SEAT service.
 *            The public API (ecu_seat.h) no longer exposes these externs.
 ******************************************************************************
 */

#ifndef ECU_SEAT_INTERNAL_H
#define ECU_SEAT_INTERNAL_H

#include "ecu_seat.h"

/* ============================================================
 * SHARED STATE — defined in ecu_seat.c, used by SEAT sub-tasks
 * ============================================================ */
extern SeatShared_t          g_seat;
extern volatile uint16_t     g_seat_adc_buf[2];

#endif /* ECU_SEAT_INTERNAL_H */

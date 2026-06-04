/**
  ******************************************************************************
  * @file           : signals.h
  * @brief          : DataBus Signal Catalogue
  * @description    : Typed catalogue of every inter-SWC signal.
  *                   Each SWC port structure (ecu_xxx_ports.h) must use the
  *                   types defined here.
  *
  *                   Signal ID allocation:
  *                     0x00xx  BCM outputs
  *                     0x01xx  BCM inputs (from physical sensors via BSP)
  *                     0x02xx  ACM outputs
  *                     0x03xx  SEAT outputs
  ******************************************************************************
  */

#ifndef DATABUS_SIGNALS_H
#define DATABUS_SIGNALS_H

#include <stdint.h>

/* -------------------------------------------------------------------------
 * Signal identifiers
 * ---------------------------------------------------------------------- */
typedef enum {
    /* BCM outputs */
    SIGNAL_BCM_WIPER_SPEED      = 0x0001,  /* uint8_t  — 0=off 1=slow 2=fast */
    SIGNAL_BCM_HEADLIGHT_STATE  = 0x0002,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_INDICATOR_LEFT   = 0x0003,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_INDICATOR_RIGHT  = 0x0004,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_BUZZER           = 0x0005,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_DOOR_LOCKED      = 0x0006,  /* uint8_t  — 0=unlocked 1=locked  */
    SIGNAL_BCM_INTERIOR_LIGHT   = 0x0007,  /* uint8_t  — 0=off 1=on           */

    /* BCM inputs (sensor readings published by BCM SWC)                      */
    SIGNAL_BCM_RAIN_DETECTED    = 0x0101,  /* uint8_t  — 0=dry 1=rain         */
    SIGNAL_BCM_DOOR_OPEN        = 0x0102,  /* uint8_t  — 0=closed 1=open      */

    /* ACM outputs                                                             */
    SIGNAL_ACM_THROTTLE_CMD     = 0x0201,  /* uint16_t — throttle % × 100     */
    SIGNAL_ACM_BRAKE_CMD        = 0x0202,  /* uint16_t — brake pressure Pa    */

    /* SEAT outputs                                                            */
    SIGNAL_SEAT_POSITION_CMD    = 0x0301,  /* int16_t  — seat position mm     */

    /* Sentinel — must remain last */
    SIGNAL_COUNT                = 0x0302
} signal_id_t;

/* -------------------------------------------------------------------------
 * Signal value union — at most 4 bytes per slot
 * ---------------------------------------------------------------------- */
typedef union {
    uint8_t  u8;
    int8_t   s8;
    uint16_t u16;
    int16_t  s16;
    uint32_t u32;
    int32_t  s32;
} signal_value_t;

/* -------------------------------------------------------------------------
 * Signal descriptor stored in the bus
 * ---------------------------------------------------------------------- */
typedef struct {
    signal_value_t value;
    uint32_t       last_update_tick; /* osKernelGetTickCount() */
    uint8_t        valid;            /* 0 = never written      */
} signal_slot_t;

#endif /* DATABUS_SIGNALS_H */

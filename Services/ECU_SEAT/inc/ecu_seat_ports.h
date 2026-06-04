/**
  ******************************************************************************
  * @file           : ecu_seat_ports.h
  * @brief          : SEAT SWC Input/Output Port Declarations
  * @description    : Declares the data ports produced and consumed by the
  *                   Seat Control Module (SEAT) Software Component.
  *                   These types map to the signals registered in
  *                   DataBus/Inc/signals.h (0x03xx range).
  ******************************************************************************
  */

#ifndef ECU_SEAT_PORTS_H
#define ECU_SEAT_PORTS_H

#include <stdint.h>

/* -------------------------------------------------------------------------
 * SEAT Output Ports (data PRODUCED by SEAT SWC)
 * ---------------------------------------------------------------------- */
typedef struct {
    int16_t  seat_position_mm;    /**< Seat fore-aft position in mm        */
    uint8_t  heating_level;       /**< 0=off 1=low 2=med 3=high            */
    uint32_t last_update_tick;    /**< osKernelGetTickCount() at last write */
} seat_output_ports_t;

/* -------------------------------------------------------------------------
 * SEAT Input Ports (data CONSUMED by SEAT SWC)
 * ---------------------------------------------------------------------- */
typedef struct {
    uint8_t  door_open;           /**< From BCM — inhibit movement if open */
    uint16_t driver_profile_id;   /**< Future: memory seat profile ID      */
} seat_input_ports_t;

#endif /* ECU_SEAT_PORTS_H */

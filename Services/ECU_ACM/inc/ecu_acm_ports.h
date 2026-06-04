/**
  ******************************************************************************
  * @file           : ecu_acm_ports.h
  * @brief          : ACM SWC Input/Output Port Declarations
  * @description    : Declares the data ports produced and consumed by the
  *                   Actuator Control Module (ACM) Software Component.
  *                   These types map to the signals registered in
  *                   DataBus/Inc/signals.h (0x02xx range).
  ******************************************************************************
  */

#ifndef ECU_ACM_PORTS_H
#define ECU_ACM_PORTS_H

#include <stdint.h>

/* -------------------------------------------------------------------------
 * ACM Output Ports (data PRODUCED by ACM)
 * ---------------------------------------------------------------------- */
typedef struct {
    uint16_t throttle_cmd;        /**< Throttle command, percent × 100    */
    uint16_t brake_cmd;           /**< Brake pressure command (Pa)         */
    uint32_t last_update_tick;    /**< osKernelGetTickCount() at last write */
} acm_output_ports_t;

/* -------------------------------------------------------------------------
 * ACM Input Ports (data CONSUMED by ACM)
 * ---------------------------------------------------------------------- */
typedef struct {
    uint8_t  rain_detected;       /**< From BCM — affects traction control */
    uint16_t vehicle_speed_kmh;   /**< Future: speed sensor signal         */
} acm_input_ports_t;

#endif /* ECU_ACM_PORTS_H */

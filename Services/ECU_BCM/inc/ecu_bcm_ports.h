/**
  ******************************************************************************
  * @file           : ecu_bcm_ports.h
  * @brief          : BCM SWC Input/Output Port Declarations
  * @description    : Declares the data ports produced and consumed by the BCM
  *                   Software Component.  These types map directly to the
  *                   signals registered in DataBus/Inc/signals.h.
  *
  *                   Architecture rule R-SWC-02:
  *                     Any data exchange between SWCs MUST go through the
  *                     DataBus using these port types.  Direct SWC-to-SWC
  *                     includes are forbidden.
  ******************************************************************************
  */

#ifndef ECU_BCM_PORTS_H
#define ECU_BCM_PORTS_H

#include <stdint.h>

/* -------------------------------------------------------------------------
 * BCM Output Ports (data PRODUCED by BCM, consumed by other SWCs / HMI)
 * ---------------------------------------------------------------------- */
typedef struct {
    uint8_t  wiper_speed;         /**< 0=off  1=slow  2=fast              */
    uint8_t  headlight_state;     /**< 0=off  1=on                        */
    uint8_t  indicator_left;      /**< 0=off  1=on                        */
    uint8_t  indicator_right;     /**< 0=off  1=on                        */
    uint8_t  buzzer;              /**< 0=off  1=on                        */
    uint8_t  door_locked;         /**< 0=unlocked  1=locked               */
    uint32_t last_update_tick;    /**< osKernelGetTickCount() at last write */
} bcm_output_ports_t;

/* -------------------------------------------------------------------------
 * BCM Input Ports (data CONSUMED by BCM, produced by sensors / other SWCs)
 * ---------------------------------------------------------------------- */
typedef struct {
    uint8_t rain_detected;        /**< 0=dry  1=rain  (from rain_sensor)  */
    uint8_t ambient_light_low;    /**< 0=day  1=night (future sensor)     */
    uint8_t door_open;            /**< 0=closed  1=open (from door_sensor)*/
} bcm_input_ports_t;

#endif /* ECU_BCM_PORTS_H */

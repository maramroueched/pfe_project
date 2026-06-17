/**
  ******************************************************************************
  * @file           : databus.h
  * @brief          : DataBus Public Interface (RTE-like inter-SWC bus)
  * @description    : Provides a mutex-protected, typed signal bus.
  *                   All SWCs must exchange data exclusively through this API.
  *
  *                   Allowed call pattern:
  *                     DataBus_Write(SIGNAL_BCM_RAIN_DETECTED, &v);   // producer
  *                     DataBus_Read (SIGNAL_BCM_RAIN_DETECTED, &v);   // consumer
  *
  *                   DataBus_Init() must be called from App_Init(), after
  *                   Fault_Init() and before any ecu_xxx_init().
  ******************************************************************************
  */

#ifndef DATABUS_H
#define DATABUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "signals.h"

/* -------------------------------------------------------------------------
 * Return codes
 * ---------------------------------------------------------------------- */
typedef enum {
    DATABUS_OK           = 0,
    DATABUS_ERR_INVALID  = 1,   /* unknown signal id              */
    DATABUS_ERR_TIMEOUT  = 2,   /* mutex acquisition timed out    */
    DATABUS_ERR_STALE    = 3    /* slot has never been written    */
} databus_status_t;

/* -------------------------------------------------------------------------
 * Lifecycle
 * ---------------------------------------------------------------------- */

/**
 * @brief Initialise the DataBus.
 *        Creates the internal FreeRTOS mutex and zeroes every signal slot.
 *        Must be called once from App_Init(), after Fault_Init() and before
 *        any ecu_xxx_init().
 */
databus_status_t DataBus_Init(void);

/* -------------------------------------------------------------------------
 * Producer API
 * ---------------------------------------------------------------------- */

/**
 * @brief Write a signal value into the bus.
 * @param id     Signal identifier (from signals.h)
 * @param value  Pointer to the value to write
 * @retval DATABUS_OK on success, error code otherwise
 */
databus_status_t DataBus_Write(signal_id_t id, const signal_value_t *value);

/* -------------------------------------------------------------------------
 * Consumer API
 * ---------------------------------------------------------------------- */

/**
 * @brief Read a signal value from the bus.
 * @param id     Signal identifier (from signals.h)
 * @param value  Pointer to store the read value
 * @retval DATABUS_OK on success, DATABUS_ERR_STALE if never written, error otherwise
 */
databus_status_t DataBus_Read(signal_id_t id, signal_value_t *value);

/**
 * @brief Read a signal value and its last-update tick.
 * @param id          Signal identifier
 * @param value       Pointer to store the value
 * @param tick_out    Pointer to store the osKernelGetTickCount() at last write
 * @retval DATABUS_OK on success
 */
databus_status_t DataBus_ReadWithTimestamp(signal_id_t    id,
                                            signal_value_t *value,
                                            uint32_t       *tick_out);

#ifdef __cplusplus
}
#endif

#endif /* DATABUS_H */

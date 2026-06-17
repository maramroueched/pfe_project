/**
  ******************************************************************************
  * @file           : databus.c
  * @brief          : DataBus Implementation
  * @description    : Mutex-protected inter-SWC signal bus.
  *                   One slot per signal_id_t entry, protected by a single
  *                   FreeRTOS mutex.  Read/Write are both O(1).
  ******************************************************************************
  */

#include <string.h>
#include <stdio.h>
#include "app_log.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "cmsis_os2.h"
#include "../Inc/databus.h"

/* -------------------------------------------------------------------------
 * Internal storage
 * ---------------------------------------------------------------------- */
#define DATABUS_MUTEX_WAIT_MS  10u   /* Max wait time for mutex acquisition */

/* One slot for each signal. Array indexed by signal_id_t value. */
static signal_slot_t databus_slots[SIGNAL_COUNT];

/* FreeRTOS mutex handle */
static SemaphoreHandle_t databus_mutex = NULL;

/* -------------------------------------------------------------------------
 * Lifecycle
 * ---------------------------------------------------------------------- */

databus_status_t DataBus_Init(void)
{
    memset(databus_slots, 0, sizeof(databus_slots));

    databus_mutex = xSemaphoreCreateMutex();
    if (databus_mutex == NULL) {
        /* Mutex creation failure: report status and let the caller (App_Init)
         * decide the safe-state, instead of trapping silently here. */
        LOG_DEBUG("[DATABUS] FATAL: mutex creation failed\r\n");
        return DATABUS_ERR_TIMEOUT;
    }

    LOG_DEBUG("[DATABUS] DataBus_Init OK — %u signal slots\r\n",
           (unsigned int)SIGNAL_COUNT);
    return DATABUS_OK;
}

/* -------------------------------------------------------------------------
 * Internal helper: validate signal id
 * ---------------------------------------------------------------------- */
static int databus_id_valid(signal_id_t id)
{
    return ((unsigned int)id > 0u && (unsigned int)id < (unsigned int)SIGNAL_COUNT);
}

/* -------------------------------------------------------------------------
 * Producer API
 * ---------------------------------------------------------------------- */

databus_status_t DataBus_Write(signal_id_t id, const signal_value_t *value)
{
    if (!databus_id_valid(id) || value == NULL) {
        return DATABUS_ERR_INVALID;
    }

    if (xSemaphoreTake(databus_mutex,
                       pdMS_TO_TICKS(DATABUS_MUTEX_WAIT_MS)) != pdTRUE) {
        return DATABUS_ERR_TIMEOUT;
    }

    databus_slots[id].value            = *value;
    databus_slots[id].last_update_tick = (uint32_t)osKernelGetTickCount();
    databus_slots[id].valid            = 1u;

    xSemaphoreGive(databus_mutex);
    return DATABUS_OK;
}

/* -------------------------------------------------------------------------
 * Consumer API
 * ---------------------------------------------------------------------- */

databus_status_t DataBus_Read(signal_id_t id, signal_value_t *value)
{
    if (!databus_id_valid(id) || value == NULL) {
        return DATABUS_ERR_INVALID;
    }

    if (xSemaphoreTake(databus_mutex,
                       pdMS_TO_TICKS(DATABUS_MUTEX_WAIT_MS)) != pdTRUE) {
        return DATABUS_ERR_TIMEOUT;
    }

    if (!databus_slots[id].valid) {
        xSemaphoreGive(databus_mutex);
        return DATABUS_ERR_STALE;
    }

    *value = databus_slots[id].value;
    xSemaphoreGive(databus_mutex);
    return DATABUS_OK;
}

databus_status_t DataBus_ReadWithTimestamp(signal_id_t    id,
                                            signal_value_t *value,
                                            uint32_t       *tick_out)
{
    if (!databus_id_valid(id) || value == NULL || tick_out == NULL) {
        return DATABUS_ERR_INVALID;
    }

    if (xSemaphoreTake(databus_mutex,
                       pdMS_TO_TICKS(DATABUS_MUTEX_WAIT_MS)) != pdTRUE) {
        return DATABUS_ERR_TIMEOUT;
    }

    if (!databus_slots[id].valid) {
        xSemaphoreGive(databus_mutex);
        return DATABUS_ERR_STALE;
    }

    *value    = databus_slots[id].value;
    *tick_out = databus_slots[id].last_update_tick;
    xSemaphoreGive(databus_mutex);
    return DATABUS_OK;
}

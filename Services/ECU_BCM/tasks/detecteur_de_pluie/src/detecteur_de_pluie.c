#include <stdio.h>
#include <stdbool.h>
#include "detecteur_de_pluie.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "vehicle_sensors.h"
#include "vehicle_actuators.h"
#include "databus.h"

static osThreadId_t task_id = NULL;
static uint8_t wiper_sweep_high = 0;

osStatus_t detecteur_de_pluie_init(void)
{
    /* initialisations spécifiques si besoin */
    wiper_sweep_high = 0;
    return osOK;
}

osStatus_t detecteur_de_pluie_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name = DETECTEUR_PLUIE_TASK_NAME,
        .stack_size = DETECTEUR_PLUIE_TASK_STACK_SIZE * 4,
        .priority = DETECTEUR_PLUIE_TASK_PRIORITY,
    };

    task_id = osThreadNew(detecteur_de_pluie_task, NULL, &attr);
    if (task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)task_id, DETECTEUR_PLUIE_TASK_PERIOD_MS, DETECTEUR_PLUIE_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t detecteur_de_pluie_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void detecteur_de_pluie_task(void *argument)
{
    (void)argument;

    for (;;) {
        WCET_START(TASK_DETECTEUR_PLUIE);
        bool raining = (vehicle_rain_sensor_is_raining() != 0u);
        signal_value_t sv;
        sv.u8 = (uint8_t)raining;
        DataBus_Write(SIGNAL_BCM_RAIN_DETECTED, &sv);

        /* NOTE: the previous "sensor stuck" detection counted consecutive rainy
         * cycles and raised FAULT_RAIN_SENSOR_STUCK after ~200 s — which fired a
         * FALSE fault during any prolonged real rain. With only the digital
         * (boolean) MH-RD output exposed, a frozen sensor is indistinguishable
         * from sustained rain, so the check was unsound and has been removed.
         * A correct stuck-detection needs the analog raw level (not exposed by
         * this digital sensor); add a raw getter to rain_sensor before re-adding. */

        if (raining) {
            if (wiper_sweep_high == 0u) {
                vehicle_rain_wiper_move_max();
                wiper_sweep_high = 1u;
            } else {
                vehicle_rain_wiper_move_min();
                wiper_sweep_high = 0u;
            }
            WCET_STOP(TASK_DETECTEUR_PLUIE);
            osDelay(DETECTEUR_PLUIE_ACTIVE_DELAY_MS);
        } else {
            vehicle_rain_wiper_move_min();
            wiper_sweep_high = 0u;
            WCET_STOP(TASK_DETECTEUR_PLUIE);
            osDelay(DETECTEUR_PLUIE_IDLE_DELAY_MS);
        }
    }
}

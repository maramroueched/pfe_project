#include "../Inc/wcet_monitor.h"
#include "../Inc/scheduler.h"
#include "../../Config/task_priorities.h"   /* *_TASK_NAME macros (single source of truth) */
#include "../../Protocol/Inc/protocol.h"
#include "../../Protocol/Inc/opcodes.h"
#include "../../Fault/Inc/fault_manager.h"
#include "../../Fault/Inc/fault.h"
#include "../../Fault/Inc/fault_codes.h"
#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "app_log.h"
#include <string.h>

task_wcet_metrics_t task_metrics[TASK_SCHED_MAX];
uint32_t wcet_start_cycles[TASK_SCHED_MAX];
uint32_t task_periods_ms[TASK_SCHED_MAX];
static uint32_t start_ticks[TASK_SCHED_MAX];

static inline void dwt_enable_cycle_counter(void)
{
    if (!(DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

void wcet_monitor_init(void)
{
    dwt_enable_cycle_counter();
    for (int i = 0; i < TASK_SCHED_MAX; i++) {
        task_metrics[i].wcet_max = 0;
        task_metrics[i].wcet_min = 0xFFFFFFFF;
        task_metrics[i].wcet_avg = 0;
        task_metrics[i].wcet_total = 0;
        task_metrics[i].execution_count = 0;
        task_metrics[i].deadline_misses = 0;
        wcet_start_cycles[i] = 0;
        start_ticks[i] = 0;
        task_periods_ms[i] = 1000; /* Default 1 second */
    }
}

void wcet_monitor_register_task_period(sched_task_id_t id, uint32_t period_ms)
{
    if (id < TASK_SCHED_MAX) {
        task_periods_ms[id] = period_ms;
    }
}

void wcet_monitor_start(sched_task_id_t id)
{
    if (id < TASK_SCHED_MAX) {
        wcet_start_cycles[id] = DWT->CYCCNT;
        start_ticks[id] = xTaskGetTickCount();
    }
}

void wcet_monitor_stop(sched_task_id_t id)
{
    if (id < TASK_SCHED_MAX) {
        uint32_t stop_cycles = DWT->CYCCNT;
        uint32_t elapsed_cycles = stop_cycles - wcet_start_cycles[id];
        uint32_t stop_tick = xTaskGetTickCount();
        uint32_t elapsed_ticks = stop_tick - start_ticks[id];
        
        /* Convert cycles to microseconds: elapsed_cycles / (SystemCoreClock / 1000000) */
        uint32_t elapsed_us = elapsed_cycles / (SystemCoreClock / 1000000);
        
        task_wcet_metrics_t *m = &task_metrics[id];
        m->execution_count++;
        m->wcet_total += elapsed_us;
        m->wcet_avg = m->wcet_total / m->execution_count;
        if (elapsed_us > m->wcet_max) {
            m->wcet_max = elapsed_us;
        }
        if (elapsed_us < m->wcet_min) {
            m->wcet_min = elapsed_us;
        }
        
        /* Check response time against the registered period */
        if (elapsed_ticks > pdMS_TO_TICKS(task_periods_ms[id])) {
            m->deadline_misses++;
            /* Response time (incl. preemption) > period is recorded every time in
             * the metric, but the WARNING fault is raised only on the FIRST miss
             * per task — otherwise a burst of transient overruns floods the fault
             * log and pins global health to WARNING under normal preemption. */
            if (m->deadline_misses == 1u) {
                Fault_Report(FAULT_SCHED_DEADLINE_MISS, FAULT_SEVERITY_WARNING);
                LOG_DEBUG("[WCET] Task %d first deadline miss! Response = %u ticks, Period = %u ms\r\n",
                       (int)id, (unsigned)elapsed_ticks, (unsigned)task_periods_ms[id]);
            }
        }
    }
}

static void wcet_report_task(void *argument)
{
    (void)argument;
    /* 1 length byte + TASK_SCHED_MAX * (1 id + 4*4 metric bytes). Sized with
     * margin so adding tasks to sched_task_id_t never overflows this buffer. */
    uint8_t payload[1 + TASK_SCHED_MAX * 17];

    LOG_DEBUG("[WCET] Report task started\r\n");
    
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(2000)); /* Every 2 seconds */
        
        payload[0] = TASK_SCHED_MAX;
        int idx = 1;
        for (int i = 0; i < TASK_SCHED_MAX; i++) {
            payload[idx++] = (uint8_t)i;
            
            uint32_t val = task_metrics[i].wcet_max;
            payload[idx++] = (uint8_t)(val & 0xFF);
            payload[idx++] = (uint8_t)((val >> 8) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 16) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 24) & 0xFF);
            
            val = (task_metrics[i].wcet_min == 0xFFFFFFFF) ? 0 : task_metrics[i].wcet_min;
            payload[idx++] = (uint8_t)(val & 0xFF);
            payload[idx++] = (uint8_t)((val >> 8) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 16) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 24) & 0xFF);
            
            val = task_metrics[i].wcet_avg;
            payload[idx++] = (uint8_t)(val & 0xFF);
            payload[idx++] = (uint8_t)((val >> 8) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 16) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 24) & 0xFF);
            
            val = task_metrics[i].deadline_misses;
            payload[idx++] = (uint8_t)(val & 0xFF);
            payload[idx++] = (uint8_t)((val >> 8) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 16) & 0xFF);
            payload[idx++] = (uint8_t)((val >> 24) & 0xFF);
        }
        
        protocol_send(DATA_WCET_STATS, payload, idx);
        /* LOG_DEBUG("[WCET] Sent metrics packet (%d bytes)\r\n", idx); */
    }
}

void wcet_monitor_start_reporting(void)
{
    /* Background low-priority metrics reporter task */
    xTaskCreate(wcet_report_task, "WCET_Mon", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
}
/* ---- Export CSV des métriques WCET ---- */
/* Order MUST match sched_task_id_t in wcet_monitor.h. Names taken from the
 * task_priorities.h macros so they stay identical to what the tasks register. */
static const char *g_task_name[TASK_SCHED_MAX] = {
    DETECTEUR_PLUIE_TASK_NAME,   /* TASK_DETECTEUR_PLUIE */
    VERROUILLAGE_TASK_NAME,      /* TASK_VERROUILLAGE    */
    HEADLIGHT_TASK_NAME,         /* TASK_HEADLIGHT       */
    LIGHTING_TASK_NAME,          /* TASK_LIGHTING        */
    INDICATOR_TASK_NAME,         /* TASK_INDICATOR       */
    HORN_TASK_NAME,              /* TASK_HORN            */
    ACM_SENSORS_TASK_NAME,       /* TASK_ACM_SENSORS     */
    ACM_DECISION_TASK_NAME,      /* TASK_ACM_DECISION    */
    ACM_ACTUATORS_TASK_NAME,     /* TASK_ACM_ACTUATORS   */
    ACM_SAFETY_TASK_NAME,        /* TASK_ACM_SAFETY      */
    SEAT_JOYSTICK_TASK_NAME,     /* TASK_SEAT_JOYSTICK   */
    SEAT_PROFILES_TASK_NAME,     /* TASK_SEAT_PROFILES   */
    SEAT_VCAN_RX_TASK_NAME,      /* TASK_SEAT_VCAN_RX    */
    TASK_CAN_READER_NAME,        /* TASK_CAN_READER      */
    VSS_TASK_NAME,               /* TASK_VSS             */
    ECS_SENSOR_TASK_NAME,        /* TASK_ECS_SENSOR      */
#if defined(ENABLE_STRESS) && ENABLE_STRESS
    "LOAD_Fusion",               /* TASK_LOAD_FUSION     */
    "LOAD_Vision",               /* TASK_LOAD_VISION     */
    "LOAD_GPS",                  /* TASK_LOAD_GPS        */
    "LOAD_AQM",                  /* TASK_LOAD_AQM        */
#endif
};

/* Human-readable name of the active scheduling policy — printed in the CSV
 * header so each capture (RM / EDF / CBS) is self-identifying when comparing. */
static const char *sched_policy_name(void)
{
    switch (Scheduler_GetMode()) {
    case SCHEDULER_MODE_RM:  return "RM";
    case SCHEDULER_MODE_EDF: return "EDF";
    case SCHEDULER_MODE_CBS: return "CBS";
    default:                 return "UNKNOWN";
    }
}

void Metrics_DumpCSV(void)
{
    /* Comment line (starts with '#') — ignored by spreadsheets, parsed by the
     * compare script to tag this block with its policy and uptime. */
    LOG_DEBUG("# scheduler=%s uptime_ms=%lu\r\n",
           sched_policy_name(),
           (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
    LOG_DEBUG("name,period_ms,wcet_min_us,wcet_avg_us,wcet_max_us,runs,deadline_miss\r\n");
    for (int i = 0; i < TASK_SCHED_MAX; i++) {
        task_wcet_metrics_t *m = &task_metrics[i];
        uint32_t mn = (m->wcet_min == 0xFFFFFFFFu) ? 0u : m->wcet_min;
        LOG_DEBUG("%s,%lu,%lu,%lu,%lu,%lu,%lu\r\n",
               g_task_name[i] ? g_task_name[i] : "?",
               (unsigned long)task_periods_ms[i],
               (unsigned long)mn,
               (unsigned long)m->wcet_avg,
               (unsigned long)m->wcet_max,
               (unsigned long)m->execution_count,
               (unsigned long)m->deadline_misses);
    }
}

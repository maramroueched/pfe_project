#include "../Inc/wcet_monitor.h"
#include "../Inc/scheduler.h"
#include "../../Protocol/Inc/protocol.h"
#include "../../Protocol/Inc/opcodes.h"
#include "../../Fault/Inc/fault_manager.h"
#include "../../Fault/Inc/fault.h"
#include "../../Fault/Inc/fault_codes.h"
#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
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
            Fault_Report(FAULT_SCHED_DEADLINE_MISS, FAULT_SEVERITY_WARNING);
            printf("[WCET] Task %d missed deadline! Response = %u ticks, Period = %u ms\r\n",
                   (int)id, (unsigned)elapsed_ticks, (unsigned)task_periods_ms[id]);
        }
    }
}

static void wcet_report_task(void *argument)
{
    (void)argument;
    uint8_t payload[128];
    
    printf("[WCET] Report task started\r\n");
    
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
        /* printf("[WCET] Sent metrics packet (%d bytes)\r\n", idx); */
    }
}

void wcet_monitor_start_reporting(void)
{
    /* Background low-priority metrics reporter task */
    xTaskCreate(wcet_report_task, "WCET_Mon", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
}

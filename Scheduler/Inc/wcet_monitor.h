#ifndef WCET_MONITOR_H
#define WCET_MONITOR_H

#include <stdint.h>

typedef enum {
    TASK_DETECTEUR_PLUIE = 0,
    TASK_VERROUILLAGE,
    TASK_HEADLIGHT,
    TASK_LIGHTING,
    TASK_INDICATOR,
    TASK_HORN,
    TASK_SCHED_MAX
} sched_task_id_t;

typedef struct {
    uint32_t wcet_max;
    uint32_t wcet_min;
    uint32_t wcet_avg;
    uint32_t wcet_total;
    uint32_t execution_count;
    uint32_t deadline_misses;
} task_wcet_metrics_t;

extern task_wcet_metrics_t task_metrics[TASK_SCHED_MAX];
extern uint32_t wcet_start_cycles[TASK_SCHED_MAX];
extern uint32_t task_periods_ms[TASK_SCHED_MAX];

void wcet_monitor_init(void);
void wcet_monitor_start(sched_task_id_t id);
void wcet_monitor_stop(sched_task_id_t id);
void wcet_monitor_register_task_period(sched_task_id_t id, uint32_t period_ms);
void wcet_monitor_start_reporting(void);

#define WCET_START(id) wcet_monitor_start(id)
#define WCET_STOP(id)  wcet_monitor_stop(id)

#endif /* WCET_MONITOR_H */

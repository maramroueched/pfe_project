#ifndef STRESS_LOAD_H
#define STRESS_LOAD_H

/*
 * stress_load.h — Synthetic CPU-load generator (2nd experiment: overload).
 *
 * Creates pure-software periodic tasks that busy-burn a calibrated amount of
 * CPU (via the DWT cycle counter — no hardware). They register with the
 * scheduler and the WCET monitor like any real task, so they participate in
 * RM/EDF/CBS and appear in the CSV. The load level is chosen by STRESS_PROFILE
 * in app_config.h. Compiled out entirely when ENABLE_STRESS == 0.
 */

void stress_load_start_tasks(void);

#endif /* STRESS_LOAD_H */

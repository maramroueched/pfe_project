/*
 * stress_load.c — Synthetic CPU-load generator (2nd experiment: overload).
 *
 * See stress_load.h. Each load task does, every period:
 *     WCET_START; busy-burn C microseconds of CPU; WCET_STOP; osDelay(period).
 * The burn is calibrated with the DWT cycle counter, so the utilisation it adds
 * is deterministic and tunable. Three profiles (STRESS_PROFILE) place the total
 * utilisation in different regions to expose the RM/EDF/CBS differences.
 */

#include "../../Config/app_config.h"

#if defined(ENABLE_STRESS) && ENABLE_STRESS

#include "stress_load.h"
#include "scheduler.h"
#include "wcet_monitor.h"
#include "cmsis_os2.h"
#include "stm32f4xx.h"
#include <stdio.h>
#include "app_log.h"

/* ── Calibrated CPU burn (DWT cycle counter, no hardware) ─────────────────── */
static void stress_burn_us(uint32_t us)
{
    /* DWT is normally enabled by wcet_monitor_init(); enable defensively. */
    if (!(DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
    }
    uint32_t cycles = us * (SystemCoreClock / 1000000u);
    uint32_t start  = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < cycles) {
        __NOP();
    }
}

/* ── Load task descriptor ─────────────────────────────────────────────────── */
typedef struct {
    const char     *name;
    sched_task_id_t wcet_id;
    uint32_t        period_ms;
    uint32_t        burn_us;       /* normal per-period CPU burn                */
    uint32_t        wcet_decl_us;  /* declared WCET (RM admission + CBS budget) */
    uint8_t         rogue_every;   /* 0 = never; else burn rogue_us every Nth run */
    uint32_t        rogue_us;
} load_cfg_t;

#if   STRESS_PROFILE == 1
/* "RM break": synthetic U ~ 0.35 -> total declared U ~ 0.85 > RM bound (~0.71).
 * RM rejects at admission; EDF/CBS still schedule it (real U < 1). */
static load_cfg_t s_load[] = {
    { "LOAD_Fusion", TASK_LOAD_FUSION,  10, 2000, 2000, 0, 0 },
    { "LOAD_Vision", TASK_LOAD_VISION,  20, 2000, 2000, 0, 0 },
    { "LOAD_GPS",    TASK_LOAD_GPS,     50, 2000, 2000, 0, 0 },
    { "LOAD_AQM",    TASK_LOAD_AQM,    100, 1000, 1000, 0, 0 },
};
#elif STRESS_PROFILE == 2
/* "Overload": synthetic U ~ 1.14 > 1 -> infeasible for any policy. EDF/CBS
 * show cascading deadline misses; RM rejects at admission. */
static load_cfg_t s_load[] = {
    { "LOAD_Fusion", TASK_LOAD_FUSION,  10,  5000,  5000, 0, 0 },
    { "LOAD_Vision", TASK_LOAD_VISION,  20,  6000,  6000, 0, 0 },
    { "LOAD_GPS",    TASK_LOAD_GPS,     50, 12000, 12000, 0, 0 },
    { "LOAD_AQM",    TASK_LOAD_AQM,    100, 10000, 10000, 0, 0 },
};
#else  /* STRESS_PROFILE == 3 : "rogue" */
/* Modest declared load (all policies admit, incl. RM), but LOAD_Fusion
 * occasionally overruns hugely (9 ms every 5th period). RM/EDF: it starves the
 * others -> they miss. CBS: its 1-tick budget throttles it -> others protected. */
static load_cfg_t s_load[] = {
    { "LOAD_Fusion", TASK_LOAD_FUSION,  10, 1000, 1000, 5, 9000 },
    { "LOAD_Vision", TASK_LOAD_VISION,  20, 1000, 1000, 0, 0 },
    { "LOAD_GPS",    TASK_LOAD_GPS,     50, 1000, 1000, 0, 0 },
    { "LOAD_AQM",    TASK_LOAD_AQM,    100, 1000, 1000, 0, 0 },
};
#endif

#define LOAD_COUNT (sizeof(s_load) / sizeof(s_load[0]))

static void load_task(void *arg)
{
    load_cfg_t *cfg = (load_cfg_t *)arg;
    uint32_t iter = 0u;
    for (;;) {
        WCET_START(cfg->wcet_id);

        uint32_t burn = cfg->burn_us;
        if (cfg->rogue_every && ((iter % cfg->rogue_every) == 0u)) {
            burn = cfg->rogue_us;   /* periodic overrun (rogue task) */
        }
        stress_burn_us(burn);

        WCET_STOP(cfg->wcet_id);
        iter++;
        osDelay(cfg->period_ms);
    }
}

void stress_load_start_tasks(void)
{
    LOG_DEBUG("[STRESS] profile %d : starting %u synthetic load tasks\r\n",
           (int)STRESS_PROFILE, (unsigned)LOAD_COUNT);

    for (unsigned i = 0; i < LOAD_COUNT; i++) {
        const osThreadAttr_t attr = {
            .name       = s_load[i].name,
            .stack_size = 256u * 4u,
            .priority   = osPriorityNormal,
        };
        osThreadId_t h = osThreadNew(load_task, &s_load[i], &attr);
        if (h == NULL) {
            LOG_DEBUG("[STRESS] FAILED to create %s\r\n", s_load[i].name);
            continue;
        }
        /* Register for the scheduler (RM admission / EDF / CBS) and for the
         * WCET monitor (so deadline detection uses the right period). */
        Scheduler_RegisterTask((TaskHandle_t)h,
                               s_load[i].period_ms, s_load[i].wcet_decl_us);
        wcet_monitor_register_task_period(s_load[i].wcet_id, s_load[i].period_ms);

        LOG_DEBUG("[STRESS]   %s: T=%lu ms, C=%lu us%s\r\n",
               s_load[i].name,
               (unsigned long)s_load[i].period_ms,
               (unsigned long)s_load[i].burn_us,
               s_load[i].rogue_every ? " (rogue)" : "");
    }
}

#endif /* ENABLE_STRESS */

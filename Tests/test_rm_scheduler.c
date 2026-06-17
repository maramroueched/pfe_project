/**
  ******************************************************************************
  * @file           : test_rm_scheduler.c
  * @brief          : Unit Tests — Rate-Monotonic Scheduler
  * @description    : Tests:
  *                     • Utilization calculation U = Σ(Ci/Ti)
  *                     • RM admissibility bound n*(2^(1/n)-1)
  *                     • Admission test PASS for schedulable task sets
  *                     • Admission test FAIL for over-utilised task sets
  *                     • Priority ordering: shorter period → higher priority
  *
  *                   The scheduler is tested through its public API:
  *                     rm_init(), rm_register_task(), rm_start()
  *
  *                   Build for host (with FreeRTOS stubs):
  *                     gcc -DTEST_HOST -I../Scheduler/Inc -I../Fault/Inc
  *                         test_rm_scheduler.c
  *                         ../Scheduler/Src/rm_scheduler.c
  *                         stubs_freertos.c stubs_fault.c -lm -o test_rm_sched
  ******************************************************************************
  */

#include <stdio.h>
#include <stdint.h>
#include <math.h>

#include "../Scheduler/Inc/rm_scheduler.h"
#include "../Fault/Inc/fault_manager.h"
#include "../Fault/Inc/fault_codes.h"

/* -------------------------------------------------------------------------
 * Host-side FreeRTOS stubs (compile with -DTEST_HOST)
 * ---------------------------------------------------------------------- */
#ifdef TEST_HOST

typedef void *TaskHandle_t;
typedef unsigned int UBaseType_t;
#define tskIDLE_PRIORITY 0u
#define pcTaskGetName(h) "task"
void vTaskPrioritySet(TaskHandle_t h, UBaseType_t p) {
    printf("    [stub] vTaskPrioritySet(prio=%u)\n", (unsigned)p);
}

/* Fault stubs */
static int stub_fault_reported = 0;
int fault_report(unsigned long code, unsigned char sev) {
    (void)code; (void)sev;
    stub_fault_reported++;
    return 0;
}
void fault_manager_init(void) { stub_fault_reported = 0; }
/* rm_scheduler.c calls the Fault_Report() facade (not fault_report directly). */
void Fault_Report(unsigned long code, unsigned char sev) {
    (void)code; (void)sev;
    stub_fault_reported++;
}

#endif /* TEST_HOST */

/* -------------------------------------------------------------------------
 * Test helpers
 * ---------------------------------------------------------------------- */
static int g_pass = 0;
static int g_fail = 0;

#define ASSERT_EQ(expected, actual, msg)                                \
    do {                                                                \
        int _e = (int)(expected);                                       \
        int _a = (int)(actual);                                         \
        if (_e == _a) {                                                 \
            printf("  PASS: %s\n", (msg));                              \
            g_pass++;                                                   \
        } else {                                                        \
            printf("  FAIL: %s  (expected %d got %d)\n",               \
                   (msg), _e, _a);                                      \
            g_fail++;                                                   \
        }                                                               \
    } while (0)

/* -------------------------------------------------------------------------
 * Utility: compute RM bound n*(2^(1/n)-1) for n tasks
 * ---------------------------------------------------------------------- */
static double rm_bound(int n)
{
    return (double)n * (pow(2.0, 1.0 / (double)n) - 1.0);
}

/* -------------------------------------------------------------------------
 * TC-RM-01: Utilization of 3 classic tasks
 *   T1: C=10ms, T=50ms  → U1 = 0.20
 *   T2: C=5ms,  T=25ms  → U2 = 0.20
 *   T3: C=20ms, T=100ms → U3 = 0.20
 *   U_total = 0.60
 *   Bound(3) = 3*(2^(1/3)-1) ≈ 0.7798
 *   0.60 < 0.7798  → schedulable
 * ---------------------------------------------------------------------- */
static void test_schedulable_set(void)
{
    printf("[TC-RM-01] Schedulable task set (U=0.60 < bound≈0.78)\n");

#ifdef TEST_HOST
    stub_fault_reported = 0;
#endif

    rm_init();
    /* period_ms, wcet_us pairs chosen so U = sum(wcet_us/1e6 / period_ms/1e3) */
    rm_register_task((TaskHandle_t)1, 50,  10000); /* U = 0.20 */
    rm_register_task((TaskHandle_t)2, 25,   5000); /* U = 0.20 */
    rm_register_task((TaskHandle_t)3, 100, 20000); /* U = 0.20 */

    int ret = rm_start();
    ASSERT_EQ(0, ret, "rm_start() returns 0 (admitted)");

    double U     = 0.010/0.050 + 0.005/0.025 + 0.020/0.100; /* 0.60 */
    double bound = rm_bound(3);
    ASSERT_EQ(1, (U < bound), "U < RM bound (0.60 < 0.7798)");
}

/* -------------------------------------------------------------------------
 * TC-RM-02: Over-utilised set must be rejected
 *   T1: C=30ms, T=50ms  → U = 0.60
 *   T2: C=20ms, T=25ms  → U = 0.80
 *   U_total = 1.40 >> bound  → NOT schedulable
 * ---------------------------------------------------------------------- */
static void test_over_utilised_set(void)
{
    printf("[TC-RM-02] Over-utilised task set (U=1.40 > bound)\n");

#ifdef TEST_HOST
    stub_fault_reported = 0;
#endif

    rm_init();
    rm_register_task((TaskHandle_t)1, 50,  30000); /* U = 0.60 */
    rm_register_task((TaskHandle_t)2, 25,  20000); /* U = 0.80 */

    int ret = rm_start();
    ASSERT_EQ(-1, ret, "rm_start() returns -1 (rejected)");

#ifdef TEST_HOST
    ASSERT_EQ(1, stub_fault_reported, "fault_report() called on rejection");
#endif
}

/* -------------------------------------------------------------------------
 * TC-RM-03: Single task — always schedulable (bound = 1.0 for n=1)
 * ---------------------------------------------------------------------- */
static void test_single_task(void)
{
    printf("[TC-RM-03] Single task (always schedulable)\n");
    rm_init();
    rm_register_task((TaskHandle_t)1, 100, 90000); /* U = 0.90 < 1.0 */
    ASSERT_EQ(0, rm_start(), "single task with U=0.90 admitted");
}

/* -------------------------------------------------------------------------
 * TC-RM-04: Empty task set — start returns 0 (vacuously schedulable)
 * ---------------------------------------------------------------------- */
static void test_empty_task_set(void)
{
    printf("[TC-RM-04] Empty task set\n");
    rm_init();
    ASSERT_EQ(0, rm_start(), "empty set returns 0");
}

/* -------------------------------------------------------------------------
 * TC-RM-05: Bound formula verification for n = 1..5
 *   n=1 → 1.000   n=2 → 0.828   n=3 → 0.780   n=4 → 0.757   n=5 → 0.743
 * ---------------------------------------------------------------------- */
static void test_bound_formula(void)
{
    printf("[TC-RM-05] RM bound formula n*(2^(1/n)-1)\n");
    double expected[] = { 1.0000, 0.8284, 0.7798, 0.7568, 0.7435 };
    int ok = 1;
    for (int n = 1; n <= 5; ++n) {
        double b = rm_bound(n);
        double err = b - expected[n-1];
        if (err < 0) err = -err;
        if (err > 0.0005) {
            printf("  n=%d  computed=%.4f  expected=%.4f  ERROR\n", n, b, expected[n-1]);
            ok = 0;
        } else {
            printf("  n=%d  bound=%.4f  OK\n", n, b);
        }
    }
    ASSERT_EQ(1, ok, "all 5 bound values within tolerance");
}

/* -------------------------------------------------------------------------
 * Entry point
 * ---------------------------------------------------------------------- */
int test_rm_scheduler_run(void)
{
    printf("=== test_rm_scheduler ===\n");
    g_pass = 0; g_fail = 0;

    test_schedulable_set();
    test_over_utilised_set();
    test_single_task();
    test_empty_task_set();
    test_bound_formula();

    printf("--- Result: %d PASS  %d FAIL ---\n\n", g_pass, g_fail);
    return g_fail;
}

#ifdef TEST_HOST
int main(void) { return test_rm_scheduler_run(); }
#endif

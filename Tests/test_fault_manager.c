/**
  ******************************************************************************
  * @file           : test_fault_manager.c
  * @brief          : Unit Tests — Fault Manager
  * @description    : Tests: fault codes, severity levels, circular history
  *                   buffer.  Designed to run on host (no HAL dependency)
  *                   or as a FreeRTOS task in bare-metal mode.
  *
  *                   Build for host:
  *                     gcc -I../Fault/Inc -I. test_fault_manager.c
  *                         ../Fault/Src/fault_manager.c -o test_fault_manager
  *
  *                   Each test prints PASS / FAIL to stdout.
  ******************************************************************************
  */

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>

/* Fault manager public interface */
#include "../Fault/Inc/fault_manager.h"
#include "../Fault/Inc/fault_codes.h"

/* -------------------------------------------------------------------------
 * Minimal host-side stub for osKernelGetTickCount (FreeRTOS not available
 * on host build).  Link with -DTEST_HOST to enable stubs.
 * ---------------------------------------------------------------------- */
#ifdef TEST_HOST
static unsigned long stub_tick = 0;
/* fault_manager.c uses HAL_GetTick() — redirect via weak symbol */
unsigned long HAL_GetTick(void) { return stub_tick++; }
#endif

/* -------------------------------------------------------------------------
 * Test helpers
 * ---------------------------------------------------------------------- */
static int g_pass = 0;
static int g_fail = 0;

#define ASSERT_EQ(expected, actual, msg)                        \
    do {                                                        \
        if ((expected) == (actual)) {                           \
            printf("  PASS: %s\n", (msg));                      \
            g_pass++;                                           \
        } else {                                                \
            printf("  FAIL: %s  (expected %d got %d)\n",        \
                   (msg), (int)(expected), (int)(actual));      \
            g_fail++;                                           \
        }                                                       \
    } while (0)

/* -------------------------------------------------------------------------
 * TC-FM-01: Health starts at OK after init
 * ---------------------------------------------------------------------- */
static void test_initial_health(void)
{
    printf("[TC-FM-01] Health after init\n");
    fault_manager_init();
    ASSERT_EQ(0, (int)fault_get_health(), "health == OK (0) after init");
}

/* -------------------------------------------------------------------------
 * TC-FM-02: Severity escalation
 *   Report INFO  → health stays OK
 *   Report WARNING → health WARNING
 *   Report CRITICAL → health CRITICAL
 *   Report FATAL   → health FATAL
 * ---------------------------------------------------------------------- */
static void test_severity_escalation(void)
{
    printf("[TC-FM-02] Severity escalation\n");
    fault_manager_init();

    fault_report(FAULT_RAIN_SENSOR_STUCK, FAULT_SEVERITY_INFO);
    ASSERT_EQ(0, (int)fault_get_health(), "INFO  -> health stays OK");

    fault_report(FAULT_UART_TIMEOUT, FAULT_SEVERITY_WARNING);
    ASSERT_EQ(1, (int)fault_get_health(), "WARNING -> health WARNING");

    fault_report(FAULT_SERVO_UNREACHABLE, FAULT_SEVERITY_CRITICAL);
    ASSERT_EQ(2, (int)fault_get_health(), "CRITICAL -> health CRITICAL");

    fault_report(FAULT_SCHEDULER_ADMISSION_FAIL, FAULT_SEVERITY_FATAL);
    ASSERT_EQ(3, (int)fault_get_health(), "FATAL -> health FATAL");
}

/* -------------------------------------------------------------------------
 * TC-FM-03: Health recomputed after clear
 * ---------------------------------------------------------------------- */
static void test_health_after_clear(void)
{
    printf("[TC-FM-03] Health recomputed after clear\n");
    fault_manager_init();

    fault_report(FAULT_SERVO_UNREACHABLE, FAULT_SEVERITY_CRITICAL);
    fault_report(FAULT_UART_TIMEOUT,      FAULT_SEVERITY_WARNING);
    ASSERT_EQ(2, (int)fault_get_health(), "health == CRITICAL before clear");

    fault_clear(FAULT_SERVO_UNREACHABLE);
    /* Only WARNING remains */
    ASSERT_EQ(1, (int)fault_get_health(), "health drops to WARNING after clear");

    fault_clear(FAULT_UART_TIMEOUT);
    ASSERT_EQ(0, (int)fault_get_health(), "health back to OK after all cleared");
}

/* -------------------------------------------------------------------------
 * TC-FM-04: Circular history — 17 faults wrap without crash
 *   The ring buffer holds 16 entries; writing 17 must wrap gracefully.
 * ---------------------------------------------------------------------- */
#define FAULT_HISTORY_SIZE 16   /* must match fault_manager.c */

static void test_circular_history(void)
{
    printf("[TC-FM-04] Circular history — overflow wrap\n");
    fault_manager_init();

    int all_ok = 1;
    for (int i = 0; i < FAULT_HISTORY_SIZE + 1; ++i) {
        int id = fault_report((unsigned long)(0x0100 + i), FAULT_SEVERITY_INFO);
        if (id < 0 || id >= FAULT_HISTORY_SIZE) {
            all_ok = 0;
        }
    }
    ASSERT_EQ(1, all_ok, "all 17 fault_report() calls return valid slot id");
    ASSERT_EQ(0, (int)fault_get_health(), "health still OK (all INFO)");
}

/* -------------------------------------------------------------------------
 * TC-FM-05: Invalid fault_report ID returns valid slot (no crash)
 * ---------------------------------------------------------------------- */
static void test_report_returns_valid_id(void)
{
    printf("[TC-FM-05] fault_report returns non-negative id\n");
    fault_manager_init();
    int id = fault_report(FAULT_HEADLIGHT_BUTTON, FAULT_SEVERITY_WARNING);
    ASSERT_EQ(1, (id >= 0), "returned id >= 0");
}

/* -------------------------------------------------------------------------
 * Entry point
 * ---------------------------------------------------------------------- */
int test_fault_manager_run(void)
{
    printf("=== test_fault_manager ===\n");
    g_pass = 0; g_fail = 0;

    test_initial_health();
    test_severity_escalation();
    test_health_after_clear();
    test_circular_history();
    test_report_returns_valid_id();

    printf("--- Result: %d PASS  %d FAIL ---\n\n", g_pass, g_fail);
    return g_fail;
}

#ifdef TEST_HOST
int main(void) { return test_fault_manager_run(); }
#endif

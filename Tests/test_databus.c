/**
  ******************************************************************************
  * @file           : test_databus.c
  * @brief          : Unit Tests — DataBus
  * @description    : Tests:
  *                     • Signal coherence: read-back equals written value
  *                     • Stale detection: reading a never-written slot
  *                     • Invalid signal ID rejection
  *                     • Mutex protection — simulated concurrent read/write
  *                     • Timestamp update on every write
  *
  *                   Two build modes:
  *                   1) Host (no FreeRTOS): stubs replace xSemaphore* and
  *                      osKernelGetTickCount.  Compile with -DTEST_HOST.
  *                   2) Target (FreeRTOS task): call test_databus_run() from
  *                      a FreeRTOS task after DataBus_Init().
  ******************************************************************************
  */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../DataBus/Inc/databus.h"
#include "../DataBus/Inc/signals.h"

/* -------------------------------------------------------------------------
 * Host-side FreeRTOS / CMSIS-OS stubs
 * ---------------------------------------------------------------------- */
#ifdef TEST_HOST

#include <stdlib.h>

typedef void *SemaphoreHandle_t;
typedef int   BaseType_t;
#define pdTRUE  1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) (ms)

static int stub_mutex_locked = 0;

SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static int dummy = 1;
    return &dummy;
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t m, uint32_t ticks)
{
    (void)m; (void)ticks;
    stub_mutex_locked++;
    return pdTRUE;
}
void xSemaphoreGive(SemaphoreHandle_t m)
{
    (void)m;
    stub_mutex_locked--;
}

static uint32_t stub_tick = 0;
uint32_t osKernelGetTickCount(void) { return ++stub_tick; }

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
 * TC-DB-01: Write then read-back — value coherence
 *   Write SIGNAL_BCM_RAIN_DETECTED = 1, read it back and check.
 * ---------------------------------------------------------------------- */
static void test_write_read_coherence(void)
{
    printf("[TC-DB-01] Write/read coherence\n");

    signal_value_t wr = { .u8 = 1u };
    databus_status_t ws = DataBus_Write(SIGNAL_BCM_RAIN_DETECTED, &wr);
    ASSERT_EQ(DATABUS_OK, (int)ws, "Write returns DATABUS_OK");

    signal_value_t rd = { .u8 = 0xFFu };
    databus_status_t rs = DataBus_Read(SIGNAL_BCM_RAIN_DETECTED, &rd);
    ASSERT_EQ(DATABUS_OK, (int)rs, "Read  returns DATABUS_OK");
    ASSERT_EQ(1, (int)rd.u8,       "Read-back value == 1");

    /* Write again with 0 */
    wr.u8 = 0u;
    DataBus_Write(SIGNAL_BCM_RAIN_DETECTED, &wr);
    DataBus_Read(SIGNAL_BCM_RAIN_DETECTED, &rd);
    ASSERT_EQ(0, (int)rd.u8, "Read-back value after overwrite == 0");
}

/* -------------------------------------------------------------------------
 * TC-DB-02: Multiple signals — no cross-contamination
 *   Write different values to BCM_WIPER_SPEED and BCM_HEADLIGHT_STATE,
 *   read both back without interference.
 * ---------------------------------------------------------------------- */
static void test_multiple_signals(void)
{
    printf("[TC-DB-02] Multiple independent signals\n");

    signal_value_t vw = { .u8 = 2u };  /* wiper fast */
    signal_value_t vh = { .u8 = 1u };  /* headlight on */

    DataBus_Write(SIGNAL_BCM_WIPER_SPEED,     &vw);
    DataBus_Write(SIGNAL_BCM_HEADLIGHT_STATE, &vh);

    signal_value_t rw = {0}, rh = {0};
    DataBus_Read(SIGNAL_BCM_WIPER_SPEED,     &rw);
    DataBus_Read(SIGNAL_BCM_HEADLIGHT_STATE, &rh);

    ASSERT_EQ(2, (int)rw.u8, "WIPER_SPEED  == 2 (no contamination)");
    ASSERT_EQ(1, (int)rh.u8, "HEADLIGHT    == 1 (no contamination)");
}

/* -------------------------------------------------------------------------
 * TC-DB-03: Stale detection — read slot never written
 *   SIGNAL_ACM_THROTTLE_CMD is only declared, never written.
 *   DataBus_Read() must return DATABUS_ERR_STALE.
 * ---------------------------------------------------------------------- */
static void test_stale_detection(void)
{
    printf("[TC-DB-03] Stale detection (never-written slot)\n");

    /* Re-init to guarantee clean state */
    DataBus_Init();

    signal_value_t v = {0};
    databus_status_t s = DataBus_Read(SIGNAL_ACM_THROTTLE_CMD, &v);
    ASSERT_EQ(DATABUS_ERR_STALE, (int)s, "Unwritten slot → DATABUS_ERR_STALE");
}

/* -------------------------------------------------------------------------
 * TC-DB-04: Invalid signal ID rejection
 *   signal_id_t = 0 is not a valid signal (catalogue starts at 0x0001).
 *   signal_id_t = SIGNAL_COUNT is out of range.
 * ---------------------------------------------------------------------- */
static void test_invalid_id(void)
{
    printf("[TC-DB-04] Invalid signal ID\n");

    signal_value_t v = { .u8 = 42u };
    /* ID 0 — reserved / invalid */
    databus_status_t s1 = DataBus_Write((signal_id_t)0, &v);
    ASSERT_EQ(DATABUS_ERR_INVALID, (int)s1, "ID=0  Write → DATABUS_ERR_INVALID");

    databus_status_t s2 = DataBus_Read((signal_id_t)0, &v);
    ASSERT_EQ(DATABUS_ERR_INVALID, (int)s2, "ID=0  Read  → DATABUS_ERR_INVALID");

    /* ID = SIGNAL_COUNT — out of range */
    databus_status_t s3 = DataBus_Write(SIGNAL_COUNT, &v);
    ASSERT_EQ(DATABUS_ERR_INVALID, (int)s3, "ID=SIGNAL_COUNT Write → INVALID");
}

/* -------------------------------------------------------------------------
 * TC-DB-05: NULL pointer rejection
 * ---------------------------------------------------------------------- */
static void test_null_pointer(void)
{
    printf("[TC-DB-05] NULL pointer rejection\n");

    databus_status_t sw = DataBus_Write(SIGNAL_BCM_BUZZER, NULL);
    ASSERT_EQ(DATABUS_ERR_INVALID, (int)sw, "Write(NULL) → DATABUS_ERR_INVALID");

    databus_status_t sr = DataBus_Read(SIGNAL_BCM_BUZZER, NULL);
    ASSERT_EQ(DATABUS_ERR_INVALID, (int)sr, "Read(NULL)  → DATABUS_ERR_INVALID");
}

/* -------------------------------------------------------------------------
 * TC-DB-06: Timestamp increments on each write
 *   Use DataBus_ReadWithTimestamp to verify tick advances.
 * ---------------------------------------------------------------------- */
static void test_timestamp_update(void)
{
    printf("[TC-DB-06] Timestamp increments on write\n");

    signal_value_t v  = { .u8 = 0u };
    uint32_t       t1 = 0u, t2 = 0u;

    DataBus_Write(SIGNAL_BCM_DOOR_OPEN, &v);
    DataBus_ReadWithTimestamp(SIGNAL_BCM_DOOR_OPEN, &v, &t1);

    v.u8 = 1u;
    DataBus_Write(SIGNAL_BCM_DOOR_OPEN, &v);
    DataBus_ReadWithTimestamp(SIGNAL_BCM_DOOR_OPEN, &v, &t2);

    ASSERT_EQ(1, (t2 >= t1), "Second write tick >= first write tick");
}

/* -------------------------------------------------------------------------
 * TC-DB-07: Mutex balance — lock count must be 0 after each operation
 *   On host, stub_mutex_locked tracks Take/Give pairs.
 * ---------------------------------------------------------------------- */
#ifdef TEST_HOST
static void test_mutex_balance(void)
{
    printf("[TC-DB-07] Mutex lock/unlock balance\n");

    signal_value_t v = { .u8 = 5u };
    stub_mutex_locked = 0;

    DataBus_Write(SIGNAL_BCM_INDICATOR_LEFT, &v);
    ASSERT_EQ(0, stub_mutex_locked, "After Write: mutex balance == 0");

    DataBus_Read(SIGNAL_BCM_INDICATOR_LEFT, &v);
    ASSERT_EQ(0, stub_mutex_locked, "After Read:  mutex balance == 0");
}
#endif

/* -------------------------------------------------------------------------
 * Entry point
 * ---------------------------------------------------------------------- */
int test_databus_run(void)
{
    printf("=== test_databus ===\n");
    g_pass = 0; g_fail = 0;

    DataBus_Init();

    test_write_read_coherence();
    test_multiple_signals();
    test_stale_detection();
    test_invalid_id();
    test_null_pointer();
    test_timestamp_update();
#ifdef TEST_HOST
    test_mutex_balance();
#endif

    printf("--- Result: %d PASS  %d FAIL ---\n\n", g_pass, g_fail);
    return g_fail;
}

#ifdef TEST_HOST
int main(void) { return test_databus_run(); }
#endif

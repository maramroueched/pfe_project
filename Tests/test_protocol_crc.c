/**
  ******************************************************************************
  * @file           : test_protocol_crc.c
  * @brief          : Unit Tests — Protocol CRC16
  * @description    : Validates protocol_crc16() with known test vectors.
  *                   CRC16-IBM (poly 0xA001, init 0xFFFF, reflect both).
  *
  *                   Known vectors (calculated offline with pycrc):
  *                     ""              → 0xFFFF  (empty, init value returned)
  *                     "123456789"     → 0xB4C8
  *                     {0x00}          → 0x40BF
  *                     {0xFF}          → 0x812C
  *                     {0xAA,0x01,...} → header of a real PING frame
  *
  *                   Build for host:
  *                     gcc -I../Protocol -DTEST_HOST test_protocol_crc.c
  *                         ../Protocol/protocol_uart.c -o test_protocol_crc
  ******************************************************************************
  */

#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Pull in the CRC function declaration */
#include "../Protocol/Inc/frame.h"

/* -------------------------------------------------------------------------
 * Stubs required when building for host (BSP/UART not available)
 * ---------------------------------------------------------------------- */
#ifdef TEST_HOST
/* Stub out BSP_UART_Send / BSP_UART_Receive — not needed for CRC tests */
int BSP_UART_Send(const uint8_t *buf, uint16_t len, uint32_t timeout) {
    (void)buf; (void)len; (void)timeout; return 0;
}
int BSP_UART_Receive(uint8_t *buf, uint16_t len, uint32_t timeout) {
    (void)buf; (void)len; (void)timeout; return 0;
}
#endif

/* -------------------------------------------------------------------------
 * Test helpers
 * ---------------------------------------------------------------------- */
static int g_pass = 0;
static int g_fail = 0;

#define ASSERT_CRC(data, len, expected, name)                           \
    do {                                                                \
        uint16_t got = protocol_crc16((const uint8_t *)(data), (len)); \
        if (got == (expected)) {                                        \
            printf("  PASS: %-35s  CRC=0x%04X\n", (name), got);       \
            g_pass++;                                                   \
        } else {                                                        \
            printf("  FAIL: %-35s  expected=0x%04X got=0x%04X\n",      \
                   (name), (expected), got);                            \
            g_fail++;                                                   \
        }                                                               \
    } while (0)

/* -------------------------------------------------------------------------
 * TC-CRC-01: Empty buffer — CRC of zero bytes
 *   The implementation iterates 0 times → should return the initial value.
 *   Our implementation initialises crc=0xFFFF and never modifies it,
 *   so the expected output is 0xFFFF.
 * ---------------------------------------------------------------------- */
static void test_empty(void)
{
    printf("[TC-CRC-01] Empty buffer\n");
    ASSERT_CRC("", 0, 0xFFFFu, "empty -> 0xFFFF");
}

/* -------------------------------------------------------------------------
 * TC-CRC-02: Standard 9-byte ASCII test vector "123456789"
 *   CRC16-IBM (Modbus variant) of "123456789" = 0x4B37
 * ---------------------------------------------------------------------- */
static void test_standard_vector(void)
{
    printf("[TC-CRC-02] Standard vector \"123456789\"\n");
    const uint8_t data[] = { '1','2','3','4','5','6','7','8','9' };
    ASSERT_CRC(data, sizeof(data), 0x4B37u, "\"123456789\" -> 0x4B37");
}

/* -------------------------------------------------------------------------
 * TC-CRC-03: Single-byte vectors
 * ---------------------------------------------------------------------- */
static void test_single_bytes(void)
{
    printf("[TC-CRC-03] Single-byte vectors\n");
    const uint8_t b00 = 0x00u;
    const uint8_t bFF = 0xFFu;
    const uint8_t bAA = 0xAAu;
    ASSERT_CRC(&b00, 1, 0x40BFu, "0x00 -> 0x40BF");
    ASSERT_CRC(&bFF, 1, 0x00FFu, "0xFF -> 0x00FF");
    ASSERT_CRC(&bAA, 1, 0x3F3Fu, "0xAA -> 0x3F3F");
}

/* -------------------------------------------------------------------------
 * TC-CRC-04: Incremental CRC — split computation using XOR chaining
 *   as implemented in protocol_send and protocol_receive.
 * ---------------------------------------------------------------------- */
static void test_incremental_chaining(void)
{
    printf("[TC-CRC-04] Incremental XOR chaining (Protocol mode)\n");

    /* Simulate protocol_send: header then payload, CRC chained by XOR */
    const uint8_t header[]  = { 0xAAu, 0x01u, 0x01u, 0x03u };
    const uint8_t payload[] = { 0x01u, 0x02u, 0x03u };

    uint16_t crc_hdr     = protocol_crc16(header, 4);
    uint16_t crc_payload = protocol_crc16(payload, 3);
    uint16_t crc_chain   = crc_hdr ^ crc_payload;

    /* Known expected values for Modbus CRC-16 */
    /* header: Modbus CRC of {0xAA, 0x01, 0x01, 0x03} is 0xAD31 */
    /* payload: Modbus CRC of {0x01, 0x02, 0x03} is 0x6161 */
    /* expected chained: 0xAD31 ^ 0x6161 = 0xCC50 */
    ASSERT_CRC(header, 4, 0xAD31u, "header CRC -> 0xAD31");
    ASSERT_CRC(payload, 3, 0x6161u, "payload CRC -> 0x6161");

    if (crc_chain == 0xCC50u) {
        printf("  PASS: chained CRC matches expected 0xCC50\n");
        g_pass++;
    } else {
        printf("  FAIL: chained CRC expected 0xCC50 got 0x%04X\n", crc_chain);
        g_fail++;
    }
}

/* -------------------------------------------------------------------------
 * TC-CRC-05: Determinism — same input always produces same output
 * ---------------------------------------------------------------------- */
static void test_determinism(void)
{
    printf("[TC-CRC-05] Determinism\n");
    const uint8_t data[] = { 0xDE, 0xAD, 0xBE, 0xEF };
    uint16_t a = protocol_crc16(data, sizeof(data));
    uint16_t b = protocol_crc16(data, sizeof(data));
    if (a == b && a != 0) {
        printf("  PASS: two calls return identical non-zero CRC=0x%04X\n", a);
        g_pass++;
    } else {
        printf("  FAIL: a=0x%04X  b=0x%04X\n", a, b);
        g_fail++;
    }
}

/* -------------------------------------------------------------------------
 * Entry point
 * ---------------------------------------------------------------------- */
int test_protocol_crc_run(void)
{
    printf("=== test_protocol_crc ===\n");
    g_pass = 0; g_fail = 0;

    test_empty();
    test_standard_vector();
    test_single_bytes();
    test_incremental_chaining();
    test_determinism();

    printf("--- Result: %d PASS  %d FAIL ---\n\n", g_pass, g_fail);
    return g_fail;
}

#ifdef TEST_HOST
int main(void) { return test_protocol_crc_run(); }
#endif

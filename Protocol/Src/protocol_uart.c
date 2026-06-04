#include <stdio.h>
#include <string.h>
#include "../Inc/protocol.h"
#include "../Inc/frame.h"
#include "../Inc/opcodes.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "../../Drivers/BSP/Inc/bsp_uart.h"
#include "cmsis_os2.h"

/* Simple blocking UART protocol implementation using BSP UART (USART2) */

uint16_t protocol_crc16(const uint8_t *data, uint32_t len)
{
    /* CRC16-IBM (polynomial 0xA001) simple implementation */
    uint16_t crc = 0xFFFF;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int j = 0; j < 8; ++j) {
            if (crc & 1) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

void protocol_init(void)
{
    /* UART already configured by MX_USART2_UART_Init(); nothing extra for now */
}

int protocol_send(uint8_t opcode, const uint8_t *payload, uint8_t len)
{
    uint8_t header[4];
    header[0] = 0xAA;
    header[1] = 1; /* version */
    header[2] = opcode;
    header[3] = len;

    /* send header */
    if (BSP_UART_Send(header, sizeof(header), 100) != 0) return -1;
    /* send payload */
    if (len && payload) {
        if (BSP_UART_Send(payload, len, 100) != 0) return -1;
    }
    /* compute and send CRC */
    uint16_t crc = protocol_crc16(header, sizeof(header));
    if (len && payload) crc = protocol_crc16(payload, len) ^ crc;
    uint8_t crcbuf[2] = { (uint8_t)(crc & 0xFF), (uint8_t)((crc >> 8) & 0xFF) };
    if (BSP_UART_Send(crcbuf, 2, 100) != 0) return -1;

    return 0;
}

int protocol_receive(uint8_t *opcode_out, uint8_t *payload_buf, uint8_t buf_len, uint32_t timeout_ms)
{
    uint8_t hdr[4];
    /* read header */
    if (BSP_UART_Receive(hdr, 4, timeout_ms) != 0) return -1;
    if (hdr[0] != 0xAA) return -1;
    uint8_t len = hdr[3];
    if (len > buf_len) return -1;
    if (len) {
        if (BSP_UART_Receive(payload_buf, len, timeout_ms) != 0) return -1;
    }
    uint8_t crcbuf[2];
    if (BSP_UART_Receive(crcbuf, 2, timeout_ms) != 0) return -1;
    uint16_t recv_crc = (uint16_t)crcbuf[0] | ((uint16_t)crcbuf[1] << 8);
    uint16_t calc_crc = protocol_crc16(hdr, 4);
    if (len) calc_crc ^= protocol_crc16(payload_buf, len);
    if (recv_crc != calc_crc) {
        return -1;
    }
    *opcode_out = hdr[2];
    return len;
}

void protocol_send_ping(void)
{
    protocol_send(CMD_PING, NULL, 0);
}

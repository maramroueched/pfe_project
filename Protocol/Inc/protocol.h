#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "frame.h"

/* Initialize protocol layer (UART setup handled by BSP/usart.c) */
void protocol_init(void);

/* Send a frame (blocking) */
int protocol_send(uint8_t opcode, const uint8_t *payload, uint8_t len);

/* Receive a frame (blocking with timeout ms) - returns length or -1 on error */
int protocol_receive(uint8_t *opcode_out, uint8_t *payload_buf, uint8_t buf_len, uint32_t timeout_ms);

/* Higher-level helpers */
void protocol_send_ping(void);

#endif /* PROTOCOL_H */

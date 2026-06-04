#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>

/* Initialize BSP UART if needed (optional) */
int BSP_UART_Init(void);

/* Blocking send/receive */
int BSP_UART_Send(const uint8_t *data, uint16_t len, uint32_t timeout_ms);
int BSP_UART_Receive(uint8_t *data, uint16_t len, uint32_t timeout_ms);

/* DMA send (non-blocking) */
int BSP_UART_Send_DMA(const uint8_t *data, uint16_t len);

#endif /* BSP_UART_H */

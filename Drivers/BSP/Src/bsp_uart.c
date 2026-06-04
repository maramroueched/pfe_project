#include "../inc/bsp_uart.h"
#include "../../Core/Inc/usart.h"
#include "stm32f4xx_hal.h"

int BSP_UART_Init(void)
{
    /* USART2 already initialized by MX_USART2_UART_Init() in generated code */
    return 0;
}

int BSP_UART_Send(const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (HAL_UART_Transmit(&huart2, (uint8_t*)data, len, timeout_ms) == HAL_OK) return 0;
    return -1;
}

int BSP_UART_Receive(uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (HAL_UART_Receive(&huart2, data, len, timeout_ms) == HAL_OK) return 0;
    return -1;
}

int BSP_UART_Send_DMA(const uint8_t *data, uint16_t len)
{
    if (HAL_UART_Transmit_DMA(&huart2, (uint8_t*)data, len) == HAL_OK) return 0;
    return -1;
}

#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H

#include <stdint.h>

#ifndef HAL_STATUS_T_DEFINED
#define HAL_STATUS_T_DEFINED
typedef enum {
    HAL_OK = 0x00U,
    HAL_ERROR = 0x01U,
    HAL_BUSY = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;
#endif

#ifndef GPIO_PIN_STATE_DEFINED
#define GPIO_PIN_STATE_DEFINED
typedef enum {
    GPIO_PIN_RESET = 0,
    GPIO_PIN_SET
} GPIO_PinState;
#endif

#ifndef GPIO_TYPE_DEF_DEFINED
#define GPIO_TYPE_DEF_DEFINED
typedef struct {
    int dummy;
} GPIO_TypeDef;
#endif

#define GPIOE ((GPIO_TypeDef *)0x40021000)
#define GPIOB ((GPIO_TypeDef *)0x40020400)
#define GPIOA ((GPIO_TypeDef *)0x40020000)
#define GPIOC ((GPIO_TypeDef *)0x40020800)
#define GPIOD ((GPIO_TypeDef *)0x40020C00)

#define GPIO_PIN_0 ((uint16_t)0x0001)
#define GPIO_PIN_1 ((uint16_t)0x0002)
#define GPIO_PIN_2 ((uint16_t)0x0004)
#define GPIO_PIN_3 ((uint16_t)0x0008)
#define GPIO_PIN_4 ((uint16_t)0x0010)
#define GPIO_PIN_5 ((uint16_t)0x0020)
#define GPIO_PIN_6 ((uint16_t)0x0040)
#define GPIO_PIN_7 ((uint16_t)0x0080)
#define GPIO_PIN_8 ((uint16_t)0x0100)
#define GPIO_PIN_9 ((uint16_t)0x0200)
#define GPIO_PIN_10 ((uint16_t)0x0400)
#define GPIO_PIN_11 ((uint16_t)0x0800)
#define GPIO_PIN_12 ((uint16_t)0x1000)
#define GPIO_PIN_13 ((uint16_t)0x2000)
#define GPIO_PIN_14 ((uint16_t)0x4000)
#define GPIO_PIN_15 ((uint16_t)0x8000)

#ifndef HAL_GET_TICK_DEFINED
#define HAL_GET_TICK_DEFINED
uint32_t HAL_GetTick(void);
#endif

#endif /* STM32F4XX_HAL_H */

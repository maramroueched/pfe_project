#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include "main.h"

void BSP_GPIO_Init(void);
void BSP_GPIO_Write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
GPIO_PinState BSP_GPIO_Read(GPIO_TypeDef *port, uint16_t pin);

uint8_t BSP_DoorSensor_IsActive(void);
uint8_t BSP_RainSensor_IsActive(void);

void BSP_DoorRelay_On(void);
void BSP_DoorRelay_Off(void);

uint8_t BSP_Button_Headlight_IsPressed(void);
uint8_t BSP_Button_Lighting_IsPressed(void);
uint8_t BSP_Button_IndicatorLeft_IsPressed(void);
uint8_t BSP_Button_IndicatorRight_IsPressed(void);
uint8_t BSP_Button_Horn_IsPressed(void);

void BSP_Headlight_Set(uint8_t on);
void BSP_RearLight_Set(uint8_t on);
void BSP_InteriorLight_Set(uint8_t on);
void BSP_IndicatorLeft_Set(uint8_t on);
void BSP_IndicatorRight_Set(uint8_t on);
void BSP_Buzzer_Set(uint8_t on);

#endif /* BSP_GPIO_H */
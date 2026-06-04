#include "bsp_gpio.h"
#include "gpio.h"

void BSP_GPIO_Init(void)
{
    MX_GPIO_Init();
}
void BSP_GPIO_Write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    HAL_GPIO_WritePin(port, pin, state);
}

GPIO_PinState BSP_GPIO_Read(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin);
}

uint8_t BSP_DoorSensor_IsActive(void)
{
    return (HAL_GPIO_ReadPin(Capteur_porte_GPIO_Port, Capteur_porte_Pin) == GPIO_PIN_RESET);
}

uint8_t BSP_RainSensor_IsActive(void)
{
    return (HAL_GPIO_ReadPin(Rain_sensor_GPIO_Port, Rain_sensor_Pin) == GPIO_PIN_RESET);
}

void BSP_DoorRelay_On(void)
{
    HAL_GPIO_WritePin(Relais_porte_GPIO_Port, Relais_porte_Pin, GPIO_PIN_SET);
}

void BSP_DoorRelay_Off(void)
{
    HAL_GPIO_WritePin(Relais_porte_GPIO_Port, Relais_porte_Pin, GPIO_PIN_RESET);
}

uint8_t BSP_Button_Headlight_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(Bouton_phares_GPIO_Port, Bouton_phares_Pin) == GPIO_PIN_RESET);
}

uint8_t BSP_Button_Lighting_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(Bouton_eclairage_GPIO_Port, Bouton_eclairage_Pin) == GPIO_PIN_RESET);
}

uint8_t BSP_Button_IndicatorLeft_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(Bouton_clignotant_gauche_GPIO_Port, Bouton_clignotant_gauche_Pin) == GPIO_PIN_RESET);
}

uint8_t BSP_Button_IndicatorRight_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(Bouton_clignotant_droit_GPIO_Port, Bouton_clignotant_droit_Pin) == GPIO_PIN_RESET);
}

uint8_t BSP_Button_Horn_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(Bouton_klaxon_GPIO_Port, Bouton_klaxon_Pin) == GPIO_PIN_RESET);
}

void BSP_Headlight_Set(uint8_t on)
{
    HAL_GPIO_WritePin(Led_Phare_GPIO_Port, Led_Phare_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_RearLight_Set(uint8_t on)
{
    HAL_GPIO_WritePin(led_feux_arri_re_GPIO_Port, led_feux_arri_re_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_InteriorLight_Set(uint8_t on)
{
    HAL_GPIO_WritePin(LED_int_rieur_GPIO_Port, LED_int_rieur_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_IndicatorLeft_Set(uint8_t on)
{
    HAL_GPIO_WritePin(LED_clignotant_gauche_GPIO_Port, LED_clignotant_gauche_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_IndicatorRight_Set(uint8_t on)
{
    HAL_GPIO_WritePin(LED_clignotant_droit_GPIO_Port, LED_clignotant_droit_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_Buzzer_Set(uint8_t on)
{
    HAL_GPIO_WritePin(Buzzer_GPIO_Port, Buzzer_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
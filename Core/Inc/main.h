/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
void MX_TIM3_Init(void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Bouton_eclairage_Pin GPIO_PIN_2
#define Bouton_eclairage_GPIO_Port GPIOE
#define Capteur_porte_Pin GPIO_PIN_4
#define Capteur_porte_GPIO_Port GPIOE
#define Capteur_pi_zo_choc_Pin GPIO_PIN_0
#define Capteur_pi_zo_choc_GPIO_Port GPIOC
#define Switch_ceinture_Pin GPIO_PIN_1
#define Switch_ceinture_GPIO_Port GPIOC
#define capteur_occupation_de_si_ge_Pin GPIO_PIN_2
#define capteur_occupation_de_si_ge_GPIO_Port GPIOC
#define Airbag_Pin GPIO_PIN_3
#define Airbag_GPIO_Port GPIOC
#define Joystick_Y_Pin GPIO_PIN_0
#define Joystick_Y_GPIO_Port GPIOA
#define Joystick_X_Pin GPIO_PIN_1
#define Joystick_X_GPIO_Port GPIOA
#define Bouton_clignotant_gauche_Pin GPIO_PIN_2
#define Bouton_clignotant_gauche_GPIO_Port GPIOA
#define Bouton_clignotant_droit_Pin GPIO_PIN_3
#define Bouton_clignotant_droit_GPIO_Port GPIOA
#define Bouton_klaxon_Pin GPIO_PIN_4
#define Bouton_klaxon_GPIO_Port GPIOA
#define essuie_glace_Pin GPIO_PIN_6
#define essuie_glace_GPIO_Port GPIOA
#define Servo_dossier_Pin GPIO_PIN_7
#define Servo_dossier_GPIO_Port GPIOA
#define Pr_tensionneur_Pin GPIO_PIN_4
#define Pr_tensionneur_GPIO_Port GPIOC
#define Led_Phare_Pin GPIO_PIN_0
#define Led_Phare_GPIO_Port GPIOB
#define led_feux_arri_re_Pin GPIO_PIN_1
#define led_feux_arri_re_GPIO_Port GPIOB
#define LED_clignotant_gauche_Pin GPIO_PIN_2
#define LED_clignotant_gauche_GPIO_Port GPIOB
#define accelerometre_SCL_Pin GPIO_PIN_10
#define accelerometre_SCL_GPIO_Port GPIOB
#define accelerometre_SDA_Pin GPIO_PIN_11
#define accelerometre_SDA_GPIO_Port GPIOB
#define Bouton_P1_Pin GPIO_PIN_12
#define Bouton_P1_GPIO_Port GPIOB
#define Bouton_P2_Pin GPIO_PIN_13
#define Bouton_P2_GPIO_Port GPIOB
#define PB14_Pin GPIO_PIN_14
#define PB14_GPIO_Port GPIOB
#define Led_Status_Si_ge_Pin GPIO_PIN_12
#define Led_Status_Si_ge_GPIO_Port GPIOD
#define Buzzer_alerte_ceinture_Pin GPIO_PIN_0
#define Buzzer_alerte_ceinture_GPIO_Port GPIOD
#define Led_Crash_Rouge_Pin GPIO_PIN_1
#define Led_Crash_Rouge_GPIO_Port GPIOD
#define Led_nominal_Pin GPIO_PIN_2
#define Led_nominal_GPIO_Port GPIOD
#define LED_clignotant_droit_Pin GPIO_PIN_4
#define LED_clignotant_droit_GPIO_Port GPIOB
#define LED_int_rieur_Pin GPIO_PIN_5
#define LED_int_rieur_GPIO_Port GPIOB
#define Buzzer_Pin GPIO_PIN_6
#define Buzzer_GPIO_Port GPIOB
#define Relais_porte_Pin GPIO_PIN_7
#define Relais_porte_GPIO_Port GPIOB
#define OLED_SSD1306_SCL_Pin GPIO_PIN_8
#define OLED_SSD1306_SCL_GPIO_Port GPIOB
#define OLED_SSD1306_SDA_Pin GPIO_PIN_9
#define OLED_SSD1306_SDA_GPIO_Port GPIOB
#define Rain_sensor_Pin GPIO_PIN_0
#define Rain_sensor_GPIO_Port GPIOE
#define Bouton_phares_Pin GPIO_PIN_1
#define Bouton_phares_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

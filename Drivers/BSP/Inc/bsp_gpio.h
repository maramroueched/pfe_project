/**
 ******************************************************************************
 * @file    : bsp_gpio.h
 * @brief   : Board Support Package — GPIO / ACM / SEAT hardware abstraction
 * @note    : Seule couche autorisée à #include "main.h" et STM32 HAL.
 *            Les couches supérieures (Services, DataBus) n'incluent JAMAIS
 *            stm32f4xx_hal.h directement (Règle R1).
 ******************************************************************************
 */
#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include "main.h"

/* =========================================================================
 * API commune GPIO
 * ====================================================================== */
int           BSP_GPIO_Init(void);
void          BSP_GPIO_Write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
GPIO_PinState BSP_GPIO_Read(GPIO_TypeDef *port, uint16_t pin);

/* =========================================================================
 * BCM — capteurs et actionneurs Body Control
 * ====================================================================== */
uint8_t BSP_DoorSensor_IsActive(void);
uint8_t BSP_RainSensor_IsActive(void);

void    BSP_DoorRelay_On(void);
void    BSP_DoorRelay_Off(void);

uint8_t BSP_Button_Headlight_IsPressed(void);
uint8_t BSP_Button_Lighting_IsPressed(void);
uint8_t BSP_Button_IndicatorLeft_IsPressed(void);
uint8_t BSP_Button_IndicatorRight_IsPressed(void);
uint8_t BSP_Button_Horn_IsPressed(void);

void    BSP_Headlight_Set(uint8_t on);
void    BSP_RearLight_Set(uint8_t on);
void    BSP_InteriorLight_Set(uint8_t on);
void    BSP_IndicatorLeft_Set(uint8_t on);
void    BSP_IndicatorRight_Set(uint8_t on);
void    BSP_Buzzer_Set(uint8_t on);

/* =========================================================================
 * ACM — Airbag Control Module hardware abstraction
 * ====================================================================== */

/** Initialise les GPIOs ACM (ceinture PC1, relais PC3/PC4, LEDs+buzzer PD0-4). */
void    BSP_ACM_GPIO_Init(void);

/** Relais airbag (ACTIVE HIGH : 1 = relais fermé = déploiement). */
void    BSP_ACM_AirbagRelay_Set(uint8_t on);

/** Relais prétensionneur (ACTIVE HIGH). */
void    BSP_ACM_PretensionerRelay_Set(uint8_t on);

/** Lecture de la ceinture de sécurité (PC1, actif bas → retourne 1 si attachée). */
uint8_t BSP_ACM_Seatbelt_IsAttached(void);

/** LED crash rouge (PD1). */
void    BSP_ACM_LED_Crash_Set(uint8_t on);

/** LED nominale verte (PD2). */
void    BSP_ACM_LED_Nominal_Set(uint8_t on);

/** LED airbag (PD3). */
void    BSP_ACM_LED_Airbag_Set(uint8_t on);

/** LED piézo (PD4). */
void    BSP_ACM_LED_Piezo_Set(uint8_t on);

/** Buzzer ACM (PD0). */
void    BSP_ACM_Buzzer_Set(uint8_t on);

/**
 * @brief Récupération I2C2 : envoie 9 impulsions SCL pour libérer un esclave bloqué.
 *        Doit être appelé APRÈS osKernelStart() (HAL_Delay suppose SysTick actif).
 */
void    BSP_ACM_I2C_BusRecovery(void);

/* =========================================================================
 * SEAT — Seat Control Module hardware abstraction
 * ====================================================================== */

/** Initialise les GPIOs SEAT (boutons PB12/13/14, LED PD12). */
void    BSP_SEAT_GPIO_Init(void);

/** Démarre le PWM servo TIM3_CH2 (PA7) et positionne à l'angle initial. */
void    BSP_SEAT_ServoStart(void);

/** Arrête le PWM servo TIM3_CH2. */
void    BSP_SEAT_ServoStop(void);

/**
 * @brief Commande le servo à l'angle donné (0–180°) via TIM3_CH2.
 * @param angle Angle en degrés (0–180). Valeur clampée si hors limites.
 */
void    BSP_SEAT_SetServoAngle(uint16_t angle);

/** Démarre l'ADC1 en mode DMA (2 canaux : JoyY PA0, JoyX PA1). */
void    BSP_SEAT_ADC_Start(volatile uint16_t *buf, uint32_t len);

/** Arrête l'ADC1 DMA. */
void    BSP_SEAT_ADC_Stop(void);

/** Lecture bouton profil P1 (PB12, actif bas). */
uint8_t BSP_SEAT_Button_P1_IsPressed(void);

/** Lecture bouton profil P2 (PB13, actif bas). */
uint8_t BSP_SEAT_Button_P2_IsPressed(void);

/** Lecture bouton profil P3 (PB14, actif bas). */
uint8_t BSP_SEAT_Button_P3_IsPressed(void);

/** LED statut siège (PD12). */
void    BSP_SEAT_LED_Set(uint8_t on);

/** Retourne l'état physique du relais airbag (PC3, 1 = actif). */
uint8_t BSP_ACM_AirbagRelay_Get(void);

/** Initialise l'accéléromètre MPU6050 sur I2C (scanning I2C2 puis I2C1). */
uint8_t BSP_ACM_MPU6050_Init(void);

/** Lit les accélérations X, Y, Z filtrées/brutes du MPU6050 (en m/s^2). */
uint8_t BSP_ACM_MPU6050_Read(float *acc_x, float *acc_y, float *acc_z);

/** Lit le canal ADC de la force d'assise (FSR) avec moyenne. */
uint16_t BSP_ACM_ADC_ReadFSR(void);

/** Lit le canal ADC du capteur piézo (mesure unique). */
uint16_t BSP_ACM_ADC_ReadPiezo(void);

/* FLASH (SEAT profile storage) moved to bsp_flash.h. */

/* =========================================================================
 * VSS — Vehicle Speed Service hardware abstraction
 * Potentiomètre sur PA5 (Vitesse_vehicule_Pin) → ADC1_IN5
 * ====================================================================== */

/**
 * @brief Lit le canal ADC1_IN5 (potentiomètre vitesse, PA5) en mode polling.
 * @note  ADC1 est partagé avec le SEAT DMA (PA0/PA1). Cette fonction
 *        Utilise ADC2 (canal IN5/PA5) avec mutex pour éviter les conflits
 *        avec BSP_ACM qui utilise aussi hadc2 (IN12/IN10).
 *        Ne doit être appelée QUE depuis la tâche ECU_VSS (20 ms).
 * @retval Valeur brute 12 bits [0-4095], ou 0xFFFF en cas d'erreur.
 */
uint16_t BSP_VSS_ADC_Read(void);

/**
 * @brief Crée le mutex de protection hadc2 (appeler avant osKernelStart).
 *        À appeler dans App_Init, avant le démarrage du scheduler.
 */
void BSP_ADC2_MutexCreate(void);

#endif /* BSP_GPIO_H */
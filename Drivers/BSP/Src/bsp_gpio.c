/**
 ******************************************************************************
 * @file    : bsp_gpio.c
 * @brief   : Board Support Package — GPIO / ACM / SEAT implementation
 * @note    : SEULE couche autorisée à appeler HAL_GPIO_* et stm32f4xx_hal.h.
 *            Toute initialisation matérielle ACM/SEAT passe ici.
 ******************************************************************************
 */
#include "bsp_gpio.h"
#include "gpio.h"
#include "tim.h"    /* htim3 — SEAT servo PWM */
#include "adc.h"    /* hadc1 — SEAT ADC DMA   */
#include "i2c.h"    /* hi2c1, hi2c2 — ACM I2C  */
#include <stdio.h>
#include "cmsis_os.h" /* osMutex — protection hadc2 partagé ACM+VSS */

/* ── Mutex de protection hadc2 ─────────────────────────────────────────────
 * hadc2 est partagé entre BSP_ACM (canaux IN12/IN10) et BSP_VSS (IN5).
 * Sans protection, la reconfiguration concurrente du canal ADC corrompt
 * les lectures et peut bloquer HAL_ADC_PollForConversion → IWDG reset.    */
static osMutexId_t s_hadc2_mutex = NULL;

void BSP_ADC2_MutexCreate(void)
{
    if (s_hadc2_mutex == NULL) {
        s_hadc2_mutex = osMutexNew(NULL);
    }
    /* Pré-configurer hadc2 sur IN5 (PA5/Vehicule_Speed) dès l'init.
     * CubeMX laisse hadc2 sur IN10 après MX_ADC2_Init() — la première
     * lecture VSS lirait IN10 au lieu de IN5 sans cette correction. */
    extern ADC_HandleTypeDef hadc2;
    ADC_ChannelConfTypeDef cfg = {0};
    cfg.Channel      = ADC_CHANNEL_5;
    cfg.Rank         = 1u;
    cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    HAL_ADC_ConfigChannel(&hadc2, &cfg);
}

/* ============================================================
 * Fonctions GPIO communes
 * ============================================================ */
int BSP_GPIO_Init(void)
{
    MX_GPIO_Init();
    return 0; /* OK (MX_GPIO_Init has no failure path); status kept for EcuM gating */
}

void BSP_GPIO_Write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    HAL_GPIO_WritePin(port, pin, state);
}

GPIO_PinState BSP_GPIO_Read(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin);
}

/* ============================================================
 * BCM — Body Control Module
 * ============================================================ */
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

/* ============================================================
 * ACM — Airbag Control Module
 * ============================================================ */

/* Ports ACM — définis localement pour que ecu_acm.c n'ait plus besoin de main.h */
#define ACM_PORT_SEATBELT           GPIOC
#define ACM_PIN_SEATBELT            GPIO_PIN_1
#define ACM_PORT_RELAY_AIRBAG       GPIOC
#define ACM_PIN_RELAY_AIRBAG        GPIO_PIN_3
#define ACM_PORT_RELAY_PRETENSIONER GPIOC
#define ACM_PIN_RELAY_PRETENSIONER  GPIO_PIN_4
#define ACM_PORT_BUZZER             GPIOD
#define ACM_PIN_BUZZER              GPIO_PIN_0
#define ACM_PORT_LED_CRASH          GPIOD
#define ACM_PIN_LED_CRASH           GPIO_PIN_1
#define ACM_PORT_LED_NOMINAL        GPIOD
#define ACM_PIN_LED_NOMINAL         GPIO_PIN_2
#define ACM_PORT_LED_AIRBAG         GPIOD
#define ACM_PIN_LED_AIRBAG          GPIO_PIN_3
#define ACM_PORT_LED_PIEZO          GPIOD
#define ACM_PIN_LED_PIEZO           GPIO_PIN_4

void BSP_ACM_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* PC1 — ceinture (entrée pull-up) */
    GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Pin   = ACM_PIN_SEATBELT;
    HAL_GPIO_Init(ACM_PORT_SEATBELT, &GPIO_InitStruct);

    /* PC3, PC4 — relais (sortie PP) */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Pin   = ACM_PIN_RELAY_AIRBAG | ACM_PIN_RELAY_PRETENSIONER;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* PD0-PD4 — buzzer + LEDs (sortie PP) */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Pin   = ACM_PIN_BUZZER | ACM_PIN_LED_CRASH |
                            ACM_PIN_LED_NOMINAL | ACM_PIN_LED_AIRBAG | ACM_PIN_LED_PIEZO;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* Etat initial sûr — relais ACTIVE HIGH: OFF = GPIO_PIN_RESET */
    HAL_GPIO_WritePin(ACM_PORT_RELAY_AIRBAG,       ACM_PIN_RELAY_AIRBAG,       GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_RELAY_PRETENSIONER,  ACM_PIN_RELAY_PRETENSIONER, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_BUZZER,              ACM_PIN_BUZZER,             GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_LED_CRASH,           ACM_PIN_LED_CRASH,          GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_LED_AIRBAG,          ACM_PIN_LED_AIRBAG,         GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_LED_PIEZO,           ACM_PIN_LED_PIEZO,          GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_LED_NOMINAL,         ACM_PIN_LED_NOMINAL,        GPIO_PIN_SET); /* LED nominale ON */

    printf("[BSP_ACM] GPIO initialisés\r\n");
}

void BSP_ACM_AirbagRelay_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_RELAY_AIRBAG, ACM_PIN_RELAY_AIRBAG,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_PretensionerRelay_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_RELAY_PRETENSIONER, ACM_PIN_RELAY_PRETENSIONER,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

uint8_t BSP_ACM_Seatbelt_IsAttached(void)
{
    /* PC1 actif bas → GPIO_PIN_RESET = attachée */
    return (HAL_GPIO_ReadPin(ACM_PORT_SEATBELT, ACM_PIN_SEATBELT) == GPIO_PIN_RESET) ? 1u : 0u;
}

void BSP_ACM_LED_Crash_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_LED_CRASH, ACM_PIN_LED_CRASH, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_LED_Nominal_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_LED_NOMINAL, ACM_PIN_LED_NOMINAL, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_LED_Airbag_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_LED_AIRBAG, ACM_PIN_LED_AIRBAG, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_LED_Piezo_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_LED_PIEZO, ACM_PIN_LED_PIEZO, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_Buzzer_Set(uint8_t on)
{
    HAL_GPIO_WritePin(ACM_PORT_BUZZER, ACM_PIN_BUZZER, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void BSP_ACM_I2C_BusRecovery(void)
{
    printf("[BSP_ACM] I2C2 bus recovery: 9 SCL pulses...\r\n");

    /* 1) Reset + Release I2C2 peripheral */
    __HAL_RCC_I2C2_FORCE_RESET();
    HAL_Delay(10u);
    __HAL_RCC_I2C2_RELEASE_RESET();
    HAL_Delay(10u);

    /* 2) Reconfigure PB10 (SCL) et PB11 (SDA) en open-drain GPIO */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin   = GPIO_PIN_10 | GPIO_PIN_11;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* 3) Les deux lignes haute (idle) */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10 | GPIO_PIN_11, GPIO_PIN_SET);
    HAL_Delay(1u);

    /* 4) 9 impulsions SCL */
    for (uint8_t i = 0u; i < 9u; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); /* SCL bas  */
        HAL_Delay(1u);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);   /* SCL haut */
        HAL_Delay(1u);
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11) == GPIO_PIN_SET) {
            printf("[BSP_ACM] SDA libérée après %u impulsions\r\n", (unsigned)(i + 1u));
            break;
        }
    }

    /* 5) Condition STOP : SDA bas→haut pendant SCL haut */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);
    HAL_Delay(1u);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
    HAL_Delay(1u);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);
    HAL_Delay(1u);

    /* 6) Restaurer PB10/PB11 en fonction alternée open-drain I2C2 */
    GPIO_InitStruct.Pin       = GPIO_PIN_10 | GPIO_PIN_11;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* 7) Ré-initialiser I2C2 */
    if (HAL_I2C_Init(&hi2c2) != HAL_OK) {
        printf("[BSP_ACM] I2C2 re-init FAILED après bus recovery\r\n");
    } else {
        printf("[BSP_ACM] I2C2 bus recovery OK\r\n");
    }

    HAL_Delay(5u);

    /* 8) Re-forcer l'état sûr airbag (la réinitialisation I2C peut perturber GPIOC) */
    HAL_GPIO_WritePin(ACM_PORT_RELAY_AIRBAG,       ACM_PIN_RELAY_AIRBAG,       GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ACM_PORT_RELAY_PRETENSIONER,  ACM_PIN_RELAY_PRETENSIONER, GPIO_PIN_RESET);
}

/* ============================================================
 * SEAT — Seat Control Module
 * ============================================================ */

/* Ports SEAT — définis localement */
#define SEAT_BTN_P1_PORT    GPIOB
#define SEAT_BTN_P1_PIN     GPIO_PIN_12
#define SEAT_BTN_P2_PORT    GPIOB
#define SEAT_BTN_P2_PIN     GPIO_PIN_13
#define SEAT_BTN_P3_PORT    GPIOB
#define SEAT_BTN_P3_PIN     GPIO_PIN_14
#define SEAT_LED_PORT       GPIOD
#define SEAT_LED_PIN        GPIO_PIN_12

/* Servo TIM3_CH2 (PA7) — valeurs CCR pour 50 Hz / ARR=20000 */
#define SEAT_SERVO_TIM_CHANNEL  TIM_CHANNEL_2
#define SEAT_SERVO_MIN_CCR      500u    /* ~1 ms  = 0° */
#define SEAT_SERVO_MAX_CCR      2500u   /* ~2.5 ms = 180° */
#define SEAT_SERVO_MAX_ANGLE    180u

void BSP_SEAT_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Boutons PB12/PB13/PB14 — entrée pull-up */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Pin   = SEAT_BTN_P1_PIN | SEAT_BTN_P2_PIN | SEAT_BTN_P3_PIN;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* LED statut PD12 — sortie PP */
    __HAL_RCC_GPIOD_CLK_ENABLE();
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Pin   = SEAT_LED_PIN;
    HAL_GPIO_Init(SEAT_LED_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(SEAT_LED_PORT, SEAT_LED_PIN, GPIO_PIN_RESET);

    printf("[BSP_SEAT] GPIO initialisés\r\n");
}

void BSP_SEAT_ServoStart(void)
{
    if (HAL_TIM_PWM_Start(&htim3, SEAT_SERVO_TIM_CHANNEL) != HAL_OK) {
        printf("[BSP_SEAT] TIM3 PWM start FAILED\r\n");
    } else {
        BSP_SEAT_SetServoAngle(90u); /* Position neutre */
        printf("[BSP_SEAT] Servo TIM3_CH2 démarré à 90°\r\n");
    }
}

void BSP_SEAT_ServoStop(void)
{
    HAL_TIM_PWM_Stop(&htim3, SEAT_SERVO_TIM_CHANNEL);
}

void BSP_SEAT_SetServoAngle(uint16_t angle)
{
    if (angle > SEAT_SERVO_MAX_ANGLE) {
        angle = SEAT_SERVO_MAX_ANGLE;
    }
    uint32_t ccr = SEAT_SERVO_MIN_CCR +
                   ((uint32_t)angle * (SEAT_SERVO_MAX_CCR - SEAT_SERVO_MIN_CCR))
                   / SEAT_SERVO_MAX_ANGLE;
    __HAL_TIM_SET_COMPARE(&htim3, SEAT_SERVO_TIM_CHANNEL, ccr);
}

void BSP_SEAT_ADC_Start(volatile uint16_t *buf, uint32_t len)
{
    /* ADC1 DMA is HALFWORD-aligned: buf is a 16-bit array; the (uint32_t*) cast
     * only satisfies the HAL prototype — the controller still writes halfwords. */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)buf, len) != HAL_OK) {
        printf("[BSP_SEAT] ADC DMA start FAILED\r\n");
    } else {
        /* The ADC runs continuous + the DMA is circular, so `buf` is refreshed
         * autonomously in hardware and the joystick reads it directly (no
         * ConvCplt callback is used). At ~2 Msps the per-transfer DMA interrupt
         * would fire millions of times per second and starve every FreeRTOS
         * task (observed: CPU stuck in DMA2_Stream0_IRQHandler). Silence that
         * interrupt — the DMA keeps filling the buffer regardless. */
        HAL_NVIC_DisableIRQ(DMA2_Stream0_IRQn);
        HAL_NVIC_ClearPendingIRQ(DMA2_Stream0_IRQn);
        printf("[BSP_SEAT] ADC DMA démarré (%lu canaux, IRQ DMA silencieuse)\r\n", len);
    }
}

void BSP_SEAT_ADC_Stop(void)
{
    HAL_ADC_Stop_DMA(&hadc1);
}

uint8_t BSP_SEAT_Button_P1_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(SEAT_BTN_P1_PORT, SEAT_BTN_P1_PIN) == GPIO_PIN_RESET) ? 1u : 0u;
}

uint8_t BSP_SEAT_Button_P2_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(SEAT_BTN_P2_PORT, SEAT_BTN_P2_PIN) == GPIO_PIN_RESET) ? 1u : 0u;
}

uint8_t BSP_SEAT_Button_P3_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(SEAT_BTN_P3_PORT, SEAT_BTN_P3_PIN) == GPIO_PIN_RESET) ? 1u : 0u;
}

void BSP_SEAT_LED_Set(uint8_t on)
{
    HAL_GPIO_WritePin(SEAT_LED_PORT, SEAT_LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* ============================================================
 * ACM Extended Hardware Abstraction
 * ============================================================ */
static I2C_HandleTypeDef *g_bsp_mpu_i2c = NULL;
static uint8_t g_bsp_mpu_addr = 0x68u;

#define MPU6050_REG_PWR_MGMT_1       0x6Bu
#define MPU6050_REG_ACCEL_CONFIG     0x1Cu
#define MPU6050_REG_ACCEL_XOUT_H     0x3Bu
#define ACM_I2C_TIMEOUT_MS           10u

uint8_t BSP_ACM_AirbagRelay_Get(void)
{
    return (HAL_GPIO_ReadPin(ACM_PORT_RELAY_AIRBAG, ACM_PIN_RELAY_AIRBAG) == GPIO_PIN_SET) ? 1u : 0u;
}

#define MPU6050_REG_WHO_AM_I         0x75u

/* HAL status -> short string, for diagnostic logs */
static const char *bsp_hal_status_str(HAL_StatusTypeDef st)
{
    switch (st) {
        case HAL_OK:      return "OK";
        case HAL_ERROR:   return "ERROR";   /* NACK / bus error (AF flag) */
        case HAL_BUSY:    return "BUSY";    /* bus held / line stuck low  */
        case HAL_TIMEOUT: return "TIMEOUT"; /* no clock/ack within window */
        default:          return "?";
    }
}

static uint8_t bsp_try_mpu6050(I2C_HandleTypeDef *bus, uint8_t addr)
{
    const char *bus_name = (bus == &hi2c2) ? "I2C2" : (bus == &hi2c1) ? "I2C1" : "I2C?";

    /* 1) ACK probe */
    HAL_StatusTypeDef st = HAL_I2C_IsDeviceReady(bus, (uint16_t)(addr << 1u), 3u, 50u);
    if (st != HAL_OK) {
        printf("[ACM_MPU] %s @0x%02X : no ACK (IsDeviceReady=%s, err=0x%08lX)\r\n",
               bus_name, (unsigned)addr, bsp_hal_status_str(st),
               (unsigned long)HAL_I2C_GetError(bus));
        return 0u;
    }
    printf("[ACM_MPU] %s @0x%02X : ACK OK, identifying...\r\n", bus_name, (unsigned)addr);

    /* 2) WHO_AM_I — must read back 0x68 for a genuine MPU6050 */
    uint8_t who = 0xFFu;
    st = HAL_I2C_Mem_Read(bus, (uint16_t)(addr << 1u), MPU6050_REG_WHO_AM_I,
                          I2C_MEMADD_SIZE_8BIT, &who, 1u, ACM_I2C_TIMEOUT_MS);
    if (st != HAL_OK) {
        printf("[ACM_MPU] %s @0x%02X : WHO_AM_I read FAILED (%s)\r\n",
               bus_name, (unsigned)addr, bsp_hal_status_str(st));
        return 0u;
    }
    printf("[ACM_MPU] %s @0x%02X : WHO_AM_I=0x%02X (expected 0x68)\r\n",
           bus_name, (unsigned)addr, (unsigned)who);

    /* 3) Wake from sleep (PWR_MGMT_1 = 0) */
    uint8_t wakeup = 0x00u;
    st = HAL_I2C_Mem_Write(bus, (uint16_t)(addr << 1u), MPU6050_REG_PWR_MGMT_1,
                           I2C_MEMADD_SIZE_8BIT, &wakeup, 1u, ACM_I2C_TIMEOUT_MS);
    if (st != HAL_OK) {
        printf("[ACM_MPU] %s @0x%02X : PWR_MGMT_1 write FAILED (%s)\r\n",
               bus_name, (unsigned)addr, bsp_hal_status_str(st));
        return 0u;
    }

    /* 4) ±8g range */
    uint8_t accel_cfg = 0x10u;
    st = HAL_I2C_Mem_Write(bus, (uint16_t)(addr << 1u), MPU6050_REG_ACCEL_CONFIG,
                           I2C_MEMADD_SIZE_8BIT, &accel_cfg, 1u, ACM_I2C_TIMEOUT_MS);
    if (st != HAL_OK) {
        printf("[ACM_MPU] %s @0x%02X : ACCEL_CONFIG write FAILED (%s)\r\n",
               bus_name, (unsigned)addr, bsp_hal_status_str(st));
        return 0u;
    }

    /* 5) Read ACCEL_CONFIG back to confirm the ±8g range actually stuck.
     *    If readback != 0x10, the chip is in another range and the
     *    9.81/4096 scale in BSP_ACM_MPU6050_Read() is wrong (e.g. 0x00 = ±2g
     *    -> readings come out 4x too high). */
    uint8_t cfg_rb = 0xFFu;
    st = HAL_I2C_Mem_Read(bus, (uint16_t)(addr << 1u), MPU6050_REG_ACCEL_CONFIG,
                          I2C_MEMADD_SIZE_8BIT, &cfg_rb, 1u, ACM_I2C_TIMEOUT_MS);
    printf("[ACM_MPU] %s @0x%02X : ACCEL_CONFIG readback=0x%02X (want 0x10=±8g) [%s]\r\n",
           bus_name, (unsigned)addr, (unsigned)cfg_rb, bsp_hal_status_str(st));

    printf("[ACM_MPU] %s @0x%02X : configured OK\r\n", bus_name, (unsigned)addr);
    return 1u;
}

uint8_t BSP_ACM_MPU6050_Init(void)
{
    /* Scan both possible MPU6050 addresses on I2C2, then I2C1 fallback. */
    const uint8_t addrs[2] = {0x68u, 0x69u};
    I2C_HandleTypeDef *buses[2] = {&hi2c2, &hi2c1};

    printf("[ACM_MPU] Scanning I2C2 then I2C1 for MPU6050 (0x68/0x69)...\r\n");

    for (uint8_t b = 0u; b < 2u; b++) {
        for (uint8_t a = 0u; a < 2u; a++) {
            if (bsp_try_mpu6050(buses[b], addrs[a])) {
                g_bsp_mpu_i2c = buses[b];
                g_bsp_mpu_addr = addrs[a];
                printf("[ACM_MPU] MPU6050 FOUND on %s @0x%02X\r\n",
                       (buses[b] == &hi2c2) ? "I2C2" : "I2C1", (unsigned)addrs[a]);
                return 1u;
            }
        }
    }

    printf("[ACM_MPU] MPU6050 NOT FOUND on any bus/address -> degraded mode\r\n");
    return 0u;
}

uint8_t BSP_ACM_MPU6050_Read(float *acc_x, float *acc_y, float *acc_z)
{
    if (g_bsp_mpu_i2c == NULL) return 0u;
    
    uint8_t data[6] = {0};
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(
        g_bsp_mpu_i2c,
        (uint16_t)(g_bsp_mpu_addr << 1u),
        MPU6050_REG_ACCEL_XOUT_H,
        I2C_MEMADD_SIZE_8BIT,
        data, 6u,
        ACM_I2C_TIMEOUT_MS);
        
    if (st == HAL_OK) {
        int16_t ax = (int16_t)((data[0] << 8u) | data[1]);
        int16_t ay = (int16_t)((data[2] << 8u) | data[3]);
        int16_t az = (int16_t)((data[4] << 8u) | data[5]);

        const float scale = 9.81f / 4096.0f; /* ±8g range: 4096 LSB/g */
        *acc_x = (float)ax * scale;
        *acc_y = (float)ay * scale;
        *acc_z = (float)az * scale;
        return 1u;
    }
    return 0u;
}

uint16_t BSP_ACM_ADC_ReadFSR(void)
{
    ADC_ChannelConfTypeDef cfg = {0};
    uint32_t sum = 0u;
    uint32_t ok_count = 0;

    /* Acquérir le mutex hadc2 partagé avec VSS
     * Timeout court (3 ms) pour ne pas retarder le check-in watchdog. */
    if (s_hadc2_mutex != NULL) {
        if (osMutexAcquire(s_hadc2_mutex, 3u) != osOK) {
            return 0u;  /* VSS occupe l'ADC2 — manquer une lecture FSR est safe */
        }
    }

    cfg.Channel      = ADC_CHANNEL_12;
    cfg.Rank         = 1u;
    cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc2, &cfg) != HAL_OK) {
        if (s_hadc2_mutex != NULL) osMutexRelease(s_hadc2_mutex);
        return 0u;
    }
    HAL_Delay(2u);

    for (uint8_t i = 0u; i < 10u; i++) {
        if (HAL_ADC_Start(&hadc2) == HAL_OK) {
            if (HAL_ADC_PollForConversion(&hadc2, 50u) == HAL_OK) {
                sum += HAL_ADC_GetValue(&hadc2);
                ok_count++;
            }
            HAL_ADC_Stop(&hadc2);
        }
    }

    if (s_hadc2_mutex != NULL) osMutexRelease(s_hadc2_mutex);

    if (ok_count == 0u) return 0u;
    return (uint16_t)(sum / ok_count);
}

uint16_t BSP_ACM_ADC_ReadPiezo(void)
{
    ADC_ChannelConfTypeDef cfg = {0};
    uint16_t val = 0u;

    /* Acquérir le mutex hadc2 partagé avec VSS */
    if (s_hadc2_mutex != NULL) {
        if (osMutexAcquire(s_hadc2_mutex, 20u) != osOK) {
            return 0u;
        }
    }

    cfg.Channel      = ADC_CHANNEL_10;
    cfg.Rank         = 1u;
    cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc2, &cfg) != HAL_OK) {
        if (s_hadc2_mutex != NULL) osMutexRelease(s_hadc2_mutex);
        return 0u;
    }

    /* Small stabilisation delay after channel change */
    for (volatile uint32_t d = 0; d < 100u; d++) { }

    if (HAL_ADC_Start(&hadc2) == HAL_OK) {
        if (HAL_ADC_PollForConversion(&hadc2, 10u) == HAL_OK) {
            val = (uint16_t)HAL_ADC_GetValue(&hadc2);
        }
        HAL_ADC_Stop(&hadc2);
    }

    if (s_hadc2_mutex != NULL) osMutexRelease(s_hadc2_mutex);
    return val;
}

/* FLASH (SEAT profile storage) moved to bsp_flash.c — see bsp_flash.h. */

/* ============================================================
 * VSS — Vehicle Speed Service (potentiomètre PA5 / ADC2_IN5)
 * ============================================================
 * PA5 est sur ADC1_IN5 ET ADC2_IN5. On utilise ADC2 (dédié polling).
 * hadc2 est partagé avec ACM (IN12, IN10) → mutex obligatoire.
 * ============================================================ */

/**
 * @brief Lit le potentiomètre vitesse via ADC2 canal IN5 (PA5).
 *        Acquiert le mutex hadc2 avant de reconfigurer le canal.
 * @retval Valeur ADC 12 bits [0-4095], ou 0xFFFF si erreur/timeout mutex.
 */
uint16_t BSP_VSS_ADC_Read(void)
{
    extern ADC_HandleTypeDef hadc2;

    ADC_ChannelConfTypeDef cfg = {0};
    uint16_t val = 0xFFFFu;

    /* Acquérir le mutex hadc2 (timeout 5 ms — ne pas bloquer VSS trop longtemps) */
    if (s_hadc2_mutex != NULL) {
        if (osMutexAcquire(s_hadc2_mutex, 5u) != osOK) {
            return 0xFFFFu;  /* ACM en cours — retourner erreur, valeur prev gardée */
        }
    }

    /* Configurer IN5 (PA5) sur ADC2 */
    cfg.Channel      = ADC_CHANNEL_5;
    cfg.Rank         = 1u;
    cfg.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    HAL_ADC_ConfigChannel(&hadc2, &cfg);

    /* Conversion one-shot */
    if (HAL_ADC_Start(&hadc2) == HAL_OK) {
        if (HAL_ADC_PollForConversion(&hadc2, 10u) == HAL_OK) {
            val = (uint16_t)HAL_ADC_GetValue(&hadc2);
        }
        HAL_ADC_Stop(&hadc2);
    }

    if (s_hadc2_mutex != NULL) {
        osMutexRelease(s_hadc2_mutex);
    }

    return val;
}
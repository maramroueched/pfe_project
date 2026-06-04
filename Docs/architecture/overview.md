# Architecture Overview

## Couches principales
- `Core/` : code généré CubeMX (clock, GPIO, TIM, UART, RTOS glue).
- `App/` : façade d'orchestration applicative (`bcm_app`).
- `Services/ECU_BCM/` : orchestration BCM + tâches métier.
- `Drivers/BSP/` : abstraction carte (GPIO entrées/sorties nommées).
- `Drivers/Sensors/` et `Drivers/Actuators/` : drivers spécialisés (rain sensor, servo).
- `Drivers/STM32F4xx_HAL_Driver/` : HAL STM32.

## Flux d'initialisation réel
1. `main()` :
   - `HAL_Init()`
   - `SystemClock_Config()` (HSI 16 MHz)
   - `MX_GPIO_Init()`, `MX_TIM3_Init()`, `MX_USART2_UART_Init()`
   - `osKernelInitialize()`
   - `MX_FREERTOS_Init()`
2. `MX_FREERTOS_Init()` (`Core/Src/freertos.c`) :
   - `BCM_App_Init()` (USER CODE Init)
   - `BCM_App_Start()` (USER CODE RTOS_THREADS)
3. `BCM_App_Init()` :
   - appelle `ecu_bcm_init()`
4. `BCM_App_Start()` :
   - appelle `ecu_bcm_start_tasks()`

## Orchestration BCM
`ecu_bcm_init()` initialise:
- servo (`TIM3/CH1`)
- rain sensor
- tâches:
  - `detecteur_de_pluie`
  - `verrouillage`
  - `headlight_controller`
  - `lighting_controller`
  - `indicator_controller`
  - `horn_controller`

`ecu_bcm_start_tasks()` démarre ces tâches FreeRTOS.

## Notes d'architecture
- Les tâches BCM utilisent la couche BSP pour les GPIO (pas de HAL direct quand possible).
- Les périodes/priorités/stack sont centralisées dans `Config/bcm_cfg.h`.
- `BCM_USE_RTE` est actuellement à `0` (RTE désactivé).
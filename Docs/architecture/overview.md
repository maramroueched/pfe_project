# Architecture Overview — ECU SDV Embarqué

Aligné sur la présentation **ECU_SDV** (slides 10–11) et le code dans `Services/`, `App/`, `Drivers/BSP/`.

> Il n’y a **pas** de couche `*_ports.h` : ACM et SEAT sont des SWC complets (`.c` + tâches FreeRTOS), pas des stubs de ports.

## Couches principales

```
CONFIG          Config/           app_config.h · task_priorities.h · acm_config.h
APPLICATION     App/              App_init.c · App_Start()
SERVICES (SWC)  Services/         ECU_BCM · ECU_ACM · ECU_SEAT · svc_can_reader
DATABUS (RTE)   DataBus/          signals.h · databus.c
SCHEDULER       Scheduler/        rm · edf · cbs · wcet_monitor
FAULT           Fault/            fault_manager · fim · safe_state
POWER/WDG       Power/            power_manager · watchdog
PROTOCOL        Protocol/         protocol_uart · crc16
BSP             Drivers/BSP/      bsp_gpio · bsp_can · bsp_uart · bsp_flash · …
CDD             Drivers/          Sensors/ · Actuators/ · Communication/can_gateway
HAL / CubeMX    Core/             can.c · usart.c · gpio.c · freertos.c · main.c
```

## Flux d’initialisation (slide 10)

1. **`main()`** — `HAL_Init()` → horloge → `MX_*_Init()` (GPIO, TIM, UART, ADC, I2C, **CAN1**) → `osKernelInitialize()` → `MX_FREERTOS_Init()` → `osKernelStart()`.
2. **`MX_FREERTOS_Init()`** (`Core/Src/freertos.c`, zone `USER CODE`) :
   - `App_Init()` — BSP, Fault, DataBus, Scheduler, **BCM + ACM + SEAT + CAN**.
   - `App_Start()` — création des tâches ECU + `Scheduler_Start()` + Watchdog.
3. **`App_Init()`** (`App/Src/App_init.c`) — ordre :
   - `BSP_GPIO_Init()` + `BSP_CAN_Init(&hcan1)`
   - `Fault_Init()` · `Watchdog_Init()` · `DataBus_Init()`
   - `Power_Init()` · `protocol_init()` · `Scheduler_Init()`
   - `ecu_bcm_init()` · `ecu_acm_init()` · `ecu_seat_init()` · `svc_can_reader_init()`
4. **`App_Start()`** — `ecu_*_start_tasks()` pour chaque ECU activé, puis `svc_can_reader_start_tasks()`.

CubeMX ne doit générer que la couche **`Core/`** ; la logique métier reste dans `App/` et `Services/`.

## ECU et tâches FreeRTOS

| ECU | Fichiers racine | Tâches | Périodes |
|-----|-----------------|--------|----------|
| **BCM** | `Services/ECU_BCM/` | pluie, verrouillage, phares, éclairage, clignotants, klaxon | 1000–50 ms |
| **ACM** | `Services/ECU_ACM/` | sensors, decision, actuators, safety | 20 / 20 / 10 / 50 ms |
| **SEAT** | `Services/ECU_SEAT/` | joystick, profiles, vcan_rx | 50 / 100 / 50 ms |
| **CAN** | `Services/svc_can_reader/` | svc_can_reader | 50 ms |

**SEAT — 3 modes fonctionnels** (dans `g_seat.mode`) : MANUEL, RECALL (profil), HOLD.

Priorités, stacks et WCET : `Config/task_priorities.h` (BCM + ACM + SEAT + CAN).

## Chaîne CAN véhicule (slide 11)

```
Bus véhicule → transceiver → PA11 (CAN1_RX)
       ↓ ISR bxCAN
  bsp_can.c          queue FreeRTOS
       ↓
  svc_can_reader     tâche service
       ↓
  can_gateway.c      décodage IDs 0x0B0 / 0x130 / 0x0D0
       ↓
  DataBus            SIGNAL_CAN_* (signals.h)
       ↓
  ECU consommateurs  (via DataBus_Read)
```

Signaux CAN publiés :

| Signal code | Rôle |
|-------------|------|
| `SIGNAL_CAN_VEHICLE_SPEED` | Vitesse km/h |
| `SIGNAL_CAN_ENGINE_DATA_RPM` | Régime moteur |
| `SIGNAL_CAN_ENGINE_TEMP` | Température liquide |
| `SIGNAL_CAN_BRAKE_PRESSED` | Pédale frein |

Alias présentation (slide 11) : `SIG_CAN_*` → voir `signals.h`.

## Règles de couplage

- Les SWC ne s’`#include` pas entre eux — échanges via **DataBus** uniquement.
- Les services n’appellent pas `HAL_*` — passent par **BSP_*** / drivers CDD.
- `can_gateway` décode ; seul **`svc_can_reader`** écrit le DataBus pour le CAN.

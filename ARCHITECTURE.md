# Project Architecture

ECU SDV Embarqué — AUTOSAR-inspired firmware on **STM32F407VGTx** (Cortex-M4F,
168 MHz, 192 KB RAM) running **FreeRTOS V10.3.1** (CMSIS-RTOS2). Three virtual
ECUs (BCM, ACM, SEAT) are consolidated on one MCU with strict layer isolation.

> This document reflects the **current** multi-ECU, multi-task design. Earlier
> revisions described a single "BCM_Task" driving a servo on TIM4/PD13 — that
> design no longer exists (the wiper is `rain_wiper` on TIM3_CH1/PA6, and BCM
> runs six independent tasks).

## Layering (each layer depends only on the one below)

```
CONFIG          Config/   app_config.h · task_priorities.h · acm_config.h · vehicle_profiles/
APPLICATION     App/      App_init.c · app_error.c · app_vehicle_profile.c
SERVICES (SWC)  Services/ ECU_BCM · ECU_ACM · ECU_SEAT · svc_can_reader
DATABUS (RTE)   DataBus/  signals.h · databus.c          (mutex-protected signal store)
SCHEDULER       Scheduler/ rm · edf · cbs · wcet_monitor          (SchM-like)
FAULT           Fault/    fault_manager · fim · safe_state         (Dem + FiM-like)
POWER/WDG       Power/    power_manager · power_sequences · watchdog (EcuM + WdgM-like)
PROTOCOL        Protocol/ protocol_uart · crc16    (STM32 <-> Raspberry Pi 4, USART2)
FreeRTOS        Middlewares/Third_Party/FreeRTOS   (V10.3.1, Cortex-M4F port)
BSP             Drivers/BSP/  bsp_gpio · bsp_flash · bsp_iwdg · bsp_can · bsp_uart · bsp_timer · ssd1306
CDD             Drivers/Sensors/ · Drivers/Actuators/ · Drivers/Communication/ (can_gateway)
HAL             Drivers/STM32F4xx_HAL_Driver/
HARDWARE        STM32F407VGTx
```

**Layering rules**
- SWCs never `#include` one another — all inter-service data goes through the DataBus.
- Drivers never depend on middleware: the CAN gateway *decodes* frames, but only
  `svc_can_reader` *writes* the DataBus.
- Services use BSP wrappers (`vehicle_*`, `BSP_*`), never the STM32 HAL directly.
- All tunables live in `Config/` (no magic numbers in service code).

## Tasks (14 registered with the scheduler)

| ECU | Tasks | Periods |
|-----|-------|---------|
| **ACM** (airbag) | sensors, decision, safety, actuators | 20 / 20 / 50 / 10 ms |
| **BCM** (body) | rain-wiper, door-lock, headlight, lighting, indicator, horn | 1000 / 100 / 50 / 100 / 100 / 100 ms |
| **SEAT** | joystick, profiles, vcan_rx, OLED | 50 / 100 / 50 / 200 ms |
| **CAN** | svc_can_reader | 50 ms |

Periods, priorities, stacks and WCET budgets are declared centrally in
`Config/task_priorities.h`. Per-vehicle overrides live in `Config/vehicle_profiles/`.

## Scheduling — RM / EDF / CBS

`Scheduler/` adds an application scheduling layer over the FreeRTOS fixed-priority
kernel. The active policy is selected at build time in `app_config.h`
(`SCHED_POLICY_RM | _EDF | _CBS`; CBS is the default).

- **RM** — static priorities by period; admission test
  `U = Σ(Cᵢ/Tᵢ) ≤ n·(2^(1/n)−1)` runs before start (FATAL fault if it fails).
- **EDF** — priorities recomputed by nearest deadline via `vTaskPrioritySet()`.
- **CBS** — per-task budget Qᵢ over period Pᵢ; an overrunning task is throttled to
  idle priority until replenishment. Budget is charged from
  `vApplicationTickHook()` (the task interrupted by the tick), so accounting
  reflects the real CPU consumer.
- **WCET** measured with `DWT->CYCCNT` (1 cycle ≈ 5.95 ns at 168 MHz), exported to
  the RPi4 over the UART protocol. A first deadline miss per task raises one
  WARNING fault (no per-cycle spam).

## Fault handling — Dem + FiM

`Fault_Report(code, severity)` records into a 16-entry circular history (under a
critical section) and reacts by severity:
- INFO / WARNING — log only;
- **CRITICAL** — inhibit the faulty service domain via the **Function Inhibition
  Manager** (`FiM_Inhibit`) and enter degraded mode;
- **FATAL** — `SafeState_EnterShutdown()`.

Services call `FiM_IsServiceAllowed(domain)` and skip actuation when inhibited.

## Power & Watchdog — EcuM + WdgM

`Power/` orchestrates ON / SLEEP / OFF sequences. The **Watchdog Manager**
(`watchdog.c` + `bsp_iwdg.c`) runs a high-priority supervisor that refreshes the
hardware IWDG (~2 s) only while every monitored (registered) task keeps checking
in (`Watchdog_Kick`). A stalled task stops the refresh → controlled hardware reset.

## CAN — hardware bxCAN (listen-only)

CAN1 est configuré dans CubeMX (`Core/Src/can.c`, **PA11/PA12**, **500 kbit/s**).

| Couche | Fichier | Rôle |
|--------|---------|------|
| HAL | `Core/Src/can.c` | `MX_CAN1_Init()`, `hcan1`, MSP, NVIC |
| BSP | `Drivers/BSP/Src/bsp_can.c` | Filtre, `HAL_CAN_Start`, ISR → queue FreeRTOS |
| CDD | `Drivers/Communication/can_gateway.c` | Décode IDs véhicule → structures typées |
| Service | `Services/svc_can_reader/svc_can_reader.c` | Queue → gateway → `DataBus_Write(SIGNAL_CAN_*)` |

Flux : **bxCAN ISR → `bsp_can` queue → `svc_can_reader` → `can_gateway` → DataBus**.

IDs décodés (exemples génériques, à adapter au véhicule) : `0x0B0` vitesse, `0x130` moteur, `0x0D0` frein.

Signaux DataBus : `SIGNAL_CAN_VEHICLE_SPEED`, `SIGNAL_CAN_ENGINE_DATA_RPM`, `SIGNAL_CAN_ENGINE_TEMP`, `SIGNAL_CAN_BRAKE_PRESSED` (`DataBus/Inc/signals.h`).

Mode **lecture seule** : transceiver en silent (broche S à 3,3 V) ; pas d’émission sur le bus véhicule.

## Build & test

- **CMake + Ninja**, ARM GCC via `toolchain.cmake` (portable: falls back to a PATH
  `arm-none-eabi-gcc` when the bundled STM32CubeIDE path is absent).
- **CI** (`.github/workflows/ci.yml`): cross-compiles the firmware and runs the
  host unit tests (`Tests/CMakeLists.txt`, CTest: databus / protocol_crc /
  rm_scheduler) on every push.

---
*Reflects the source tree as audited and refactored; see IMPLEMENTATION_SUMMARY.md
for the change log.*

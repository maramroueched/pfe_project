# Implementation Summary

ECU SDV Embarqué — AUTOSAR-inspired firmware, STM32F407VGTx + FreeRTOS V10.3.1.
Three virtual ECUs (BCM / ACM / SEAT) on one MCU. See `ARCHITECTURE.md` for the
layered design. This file summarises what the system does and the latest changes.

> Supersedes the old summary, which described a single rain-wiper "BCM_Task" with
> a servo on TIM4/PD13. The system is now multi-ECU / multi-task.

## What the system implements

- **ECU_BCM** — body control: rain-wiper (TIM3_CH1/PA6), door lock, headlights,
  interior lighting, turn indicators, horn (6 tasks).
- **ECU_ACM** — airbag control: piezo (ADC) + FSR (ADC) + MPU6050 accelerometer
  (I2C2); crash detection, pretensioner/airbag relays, seatbelt warning,
  software safety watchdog (4 tasks).
- **ECU_SEAT** — motorised seat: joystick (ADC1 DMA, PA0/PA1), 3 user profiles in
  flash, vCAN occupancy intake, SSD1306 OLED (4 tasks).
- **svc_can_reader** — lit la queue `bsp_can` (bxCAN matériel), décode via `can_gateway`,
  publie vitesse / RPM / temp / frein dans le DataBus (`SIGNAL_CAN_*`).
- **DataBus** — mutex-protected typed signal store (the RTE).
- **Scheduler** — RM / EDF / CBS (build-time selectable, CBS default) + DWT WCET.
- **Fault + FiM** — severity-based fault manager with function inhibition.
- **Power + Watchdog** — startup/shutdown sequencing + IWDG-backed liveness WdgM.
- **Protocol** — framed UART (USART2, CRC16) link to a Raspberry Pi 4.

## Change log — audit fixes & new features

### Critical bug fixes
- **SEAT joystick ADC** — buffer width corrected to `uint16_t[2]` to match the
  HALFWORD DMA (both channels previously packed into one word → garbage reads).
- **CBS budget accounting** — now charged from `vApplicationTickHook()` to the
  interrupted task; previously the high-priority daemon only ever sampled itself,
  so no task was ever throttled (the policy was a no-op).
- **Airbag deployment** — requires N consecutive validated cycles and gates on the
  IIR-filtered magnitude (read under a critical section); no longer fires on a
  single noisy sample.

### Safety / robustness
- Critical sections around the fault ring buffer and health byte.
- ACM dead-sensor watchdog no longer disabled by a latched crash flag.
- ADC reads return a sentinel on mutex timeout (distinct from a real 0).
- `FATAL` → safe-state shutdown is now a controlled IWDG reset (~2 s).

### New features
- **Watchdog Manager** (`Power/watchdog.c` + `Drivers/BSP/bsp_iwdg.c`): IWDG +
  per-task liveness supervisor (monitors the 4 ACM tasks).
- **Function Inhibition Manager** (`Fault/fim.c`): CRITICAL faults inhibit the
  faulty domain; services consult `FiM_IsServiceAllowed()`.
- **CI** (`.github/workflows/ci.yml`): firmware cross-compile + host CTest.
- **Startup gating**: infra `*_Init()` return status; ECU init failures raise
  faults; a DataBus failure is FATAL.

### Architecture / hygiene
- ACM thresholds centralised in `Config/acm_config.h`.
- BCM SWCs no longer pull in the HAL via `main.h`; magic numbers extracted.
- Flash driver split out of `bsp_gpio.c` into `bsp_flash.c`.
- Vehicle profiles (`Config/vehicle_profiles/`) now carry real per-vehicle
  overrides via `#ifndef`-guarded defaults.
- App-layer `printf` routed through `LOG_DEBUG` (compile-out via `APP_DEBUG_PRINTF`).
- `.gitignore` added; build artifacts untracked; portable `toolchain.cmake`.

## Build & test

```sh
# Firmware (ARM)
cmake -G Ninja -B build -S .
cmake --build build              # -> build/pfe_project.elf

# Host unit tests
cmake -G Ninja -B build_tests -S Tests
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```

## Memory footprint (current build)

~99 KB Flash (text), ~70 KB RAM (bss) — well within the 1 MB Flash / 192 KB RAM
of the STM32F407VGTx. Static + dynamic FreeRTOS allocation; no application-level
`malloc`; `configCHECK_FOR_STACK_OVERFLOW=2`.

---
*Reflects the source tree after the audit/refactor pass.*

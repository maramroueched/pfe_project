# Project Architecture Documentation

## System Overview

This STM32F407 project implements a professional automotive embedded system with RTOS and modular architecture. The system is organized into clear layers following best practices for embedded automotive development.

## Directory Structure & Layer Organization

### 1. Core Layer (Core/)
- **main.c / main.h**: Application entry point and system initialization
- **stm32f4xx_hal_conf.h**: HAL configuration
- **stm32f4xx_it.c / stm32f4xx_it.h**: Interrupt handlers
- **FreeRTOSConfig.h**: RTOS kernel configuration
- **system_stm32f4xx.c**: System initialization

### 2. Drivers Layer (Drivers/)

#### Sensors (Drivers/Sensors/)
Sensor abstraction drivers providing standardized interfaces:
- **rain_sensor/**: MH-RD rain sensor driver
  - Reads digital input (PE0)
  - Provides debouncing logic
  - Exports `rain_state_t` with clear states

#### Actuators (Drivers/Actuators/)
Actuator control drivers for outputs:
- **servo/**: Standard servo motor driver
  - PWM control via TIM4_CH2 (PD13)
  - Smooth angle setting (0-180°)
  - Exports standardized servo API

#### HAL Abstractions (Drivers/STM32F4xx_HAL_Driver/)
- Hardware abstraction layer provided by ST Microelectronics
- Wrapped by Sensor/Actuator drivers
- Not used directly in application code

### 3. ECU Layer (ECU/)

#### ECU_BCM (ECU/ECU_BCM/)
Body Control Module - main business logic
- **ecu_bcm.c / ecu_bcm.h**: BCM module implementation
  - RTOS task management
  - Business logic (rain detection + servo control)
  - Debouncing and smooth motion algorithms
  - Status tracking and error handling
- **README.md**: Detailed BCM documentation

### 4. Middleware (Middleware/, Middlewares/)
- EEPROM drivers
- MPU6050 library
- OLED display drivers
- FreeRTOS kernel

### 5. Application Services (Services/)
- **Diagnostics/**: System health monitoring
- **Logger/**: Event logging
- **Safety_Manager/**: Safety functions
- **Watchdog/**: Watchdog timer management

### 6. Protocol & Communication (Protocol/, Scheduler/)
- CAN/UART protocol handlers
- Task scheduling

### 7. Testing (Tests/)
- Unit tests for critical components

## Layered Architecture Pattern

```
┌────────────────────────────────────────────────────┐
│              Application (main.c)                   │
│  - System initialization                           │
│  - RTOS kernel setup                               │
│  - Peripheral initialization                       │
└────────────────────────────────────────────────────┘
                        ↓
┌────────────────────────────────────────────────────┐
│          ECU Layer (ECU_BCM)                        │
│  - RTOS Task Management                            │
│  - Business Logic & State Machines                 │
│  - Module Coordination                             │
└────────────────────────────────────────────────────┘
            ↓                    ↓
┌──────────────────────┐  ┌──────────────────────┐
│  Sensor Drivers      │  │  Actuator Drivers    │
│  - rain_sensor       │  │  - servo             │
│  - mpu6050           │  │  - leds              │
│  - joystick          │  │  - buzzer            │
│  - piezo             │  │  - relay             │
└──────────────────────┘  └──────────────────────┘
            ↓                    ↓
┌──────────────────────────────────────────────────┐
│           HAL Layer (STM32F4xx_HAL)              │
│  - GPIO operations (read/write)                  │
│  - Timers (PWM, timing)                          │
│  - ADC, UART, SPI, I2C                           │
└──────────────────────────────────────────────────┘
            ↓
┌──────────────────────────────────────────────────┐
│         Hardware (MCU, Peripherals)              │
│  - GPIO Pins                                     │
│  - Timers                                        │
│  - ADC, UART, SPI, I2C controllers               │
└──────────────────────────────────────────────────┘
```

## Key Design Principles

### 1. **Separation of Concerns**
- **Drivers**: Handle hardware specifics, exports abstract interfaces
- **ECU Modules**: Implement business logic, coordinate drivers
- **Main**: Orchestrates initialization and starts tasks

### 2. **Abstraction**
- Drivers hide HAL complexity (e.g., `rain_sensor_read()` vs `HAL_GPIO_ReadPin()`)
- ECU modules operate on driver abstractions, not directly on HAL
- Easy to swap hardware without changing business logic

### 3. **Modularity**
- Each driver/module is self-contained with minimal dependencies
- Clear, stable interfaces between layers
- Easy to test, maintain, and reuse

### 4. **Real-Time Performance**
- RTOS-based task scheduling
- Deterministic task periods
- Priority-based task management
- Minimal blocking operations

### 5. **Error Handling**
- All functions return status codes (HAL_StatusTypeDef, osStatus_t)
- Error counters track issues
- Graceful degradation on errors

### 6. **Configuration**
- Hardware pins/timers defined in peripheral drivers
- Task parameters defined in ECU modules
- Easy to modify for different hardware variants

## Data Flow Example: Rain Detection System

### Initialization Flow
```
main()
  ├─→ HAL_Init()
  ├─→ SystemClock_Config()
  ├─→ MX_GPIO_Init()         // Configure PE0 as input, PD13 as PWM
  ├─→ MX_TIM4_Init()         // Configure TIM4 for 50Hz PWM
  │
  └─→ osKernelInitialize()
      ├─→ ecu_bcm_init(&htim4)
      │   ├─→ servo_init(&htim4)        // Start TIM4 PWM
      │   └─→ rain_sensor_init()        // Configure PE0 GPIO
      │
      ├─→ ecu_bcm_start()               // Create BCM RTOS task
      │
      └─→ osKernelStart()               // Start RTOS scheduler
```

### Runtime Data Flow (Every 100ms)
```
[RTOS Tick]
    ↓
[BCM Task Runs]
    ├─→ rain_sensor_read()          // Read PE0 (GPIO)
    │   └─→ HAL_GPIO_ReadPin()      // HAL call
    │
    ├─→ Debounce Logic
    │   └─→ Verify state (3 consecutive reads)
    │
    ├─→ On State Change
    │   └─→ Update servo_target_angle
    │
    ├─→ Smooth Servo Movement
    │   ├─→ servo_angle_to_pulse()   // Convert angle to PWM ticks
    │   ├─→ servo_set_angle()        // Set servo position
    │   │   └─→ HAL_TIM_SET_COMPARE()  // Update TIM4 PWM duty
    │   │
    │   └─→ servo_get_angle()        // Update status
    │
    └─→ Update bcm_status
        └─→ osDelay(100)
```

### Example Scenario: Rain Starts

1. **t=0ms**: Rain sensor (PE0) goes LOW
2. **t=100ms**: Task reads PE0 → LOW (debounce_counter = 1)
3. **t=200ms**: Task reads PE0 → LOW (debounce_counter = 2)
4. **t=300ms**: Task reads PE0 → LOW (debounce_counter = 3)
   - **Action**: `rain_debounced = true`, set `servo_target_angle = 180`
5. **t=300-400ms**: Servo smoothly moves from 0° → 5°
6. **t=400-500ms**: Servo moves from 5° → 10°
7. **...continues in 5° steps...**
8. **t=3600ms**: Servo reaches 180° (wipers fully down)

**Total Response Time**: ~300ms (debounce) + 3300ms (servo movement) = ~3.6 seconds

## Communication Between Layers

### Upward (Lower → Upper Layers)
- **HAL → Drivers**: Hardware state via return values
- **Drivers → ECU**: State enums and status codes
- **ECU → Application**: Module status via structure pointers

### Downward (Upper → Lower Layers)
- **Application → ECU**: Commands via function calls
- **ECU → Drivers**: Commands via function calls
- **Drivers → HAL**: Commands via HAL functions

### No Direct Crossover
- Application never calls HAL directly
- ECU never calls HAL directly (goes through drivers)
- Each layer has one responsibility

## Code Organization Standards

### File Naming
```
[component].[h|c]
- rain_sensor.h / rain_sensor.c
- servo.h / servo.c
- ecu_bcm.h / ecu_bcm.c
```

### Header Guards
```c
#ifndef MODULE_NAME_H
#define MODULE_NAME_H

// ... includes, defines, types ...

#endif /* MODULE_NAME_H */
```

### Function Naming
```c
// Driver functions: [driver]_[action]
rain_sensor_init()
rain_sensor_read()
servo_set_angle()

// ECU functions: ecu_[module]_[action]
ecu_bcm_init()
ecu_bcm_start()
ecu_bcm_get_status()

// Task functions: [module]_task_function
bcm_task_function()
```

### Documentation
- **File headers**: Purpose, hardware connections, critical info
- **Function headers**: Purpose, parameters, return values
- **Complex logic**: Inline comments explaining algorithm
- **Magic numbers**: Define as named constants with explanations

## Adding New Modules

### To Add a New Sensor
1. Create `Drivers/Sensors/[sensor_name]/[sensor_name].{h,c}`
2. Implement: `[sensor]_init()`, `[sensor]_read()`, `[sensor]_deinit()`
3. Return standardized status codes (HAL_StatusTypeDef)
4. Include in ECU module as needed

### To Add a New Actuator
1. Create `Drivers/Actuators/[actuator_name]/[actuator_name].{h,c}`
2. Implement: `[actuator]_init()`, `[actuator]_set_[param]()`, `[actuator]_get_[state]()`
3. Return standardized status codes
4. Include in ECU module as needed

### To Add a New ECU Module
1. Create `ECU/ECU_[NAME]/ecu_[name].{h,c}`
2. Implement: `ecu_[name]_init()`, `ecu_[name]_start()`, `ecu_[name]_stop()`
3. Implement task function: `[name]_task_function()`
4. Register task creation in main.c RTOS_THREADS section
5. Document in README.md

## Testing Strategy

### Unit Testing (Per Component)
- Test drivers in isolation
- Mock HAL calls if possible
- Verify state transitions

### Integration Testing (Per ECU)
- Test ECU module with real drivers
- Verify task scheduling
- Check RTOS primitives (semaphores, queues)

### System Testing (Full System)
- Test multiple ECU modules together
- Verify no resource conflicts
- Monitor CPU load and heap usage

## Performance Considerations

### CPU Load
- BCM Task: ~150 µs per 100ms cycle = **0.15% CPU**
- Leaves 99.85% for other tasks

### Memory
- Task Stack: ~1 KB per task
- Heap: Depends on RTOS objects (queues, semaphores)
- Total: ~10-15 KB for full system (out of 192 KB available)

### Real-Time Guarantees
- Preemptive scheduler ensures critical tasks run on time
- Non-blocking driver operations (no busy-wait)
- Bounded task execution time

## Best Practices Checklist

✅ **Layered Architecture**: Clear separation between HAL, drivers, ECU, application
✅ **Modularity**: Each module has single responsibility
✅ **Abstraction**: Hardware details hidden behind driver interfaces
✅ **Error Handling**: All functions return status codes
✅ **Documentation**: Clear comments and README files
✅ **Testability**: Components can be tested independently
✅ **Maintainability**: Easy to modify, extend, or replace components
✅ **Performance**: RTOS-based scheduling with bounded execution
✅ **Reliability**: Debouncing, smooth movements, error counters
✅ **Scalability**: Easy to add new sensors, actuators, ECU modules

## References

- **STM32F407 Reference Manual**: Register definitions and peripheral details
- **FreeRTOS Documentation**: RTOS kernel and API
- **CMSIS-RTOS V2**: Real-time OS standardization
- **Automotive SPICE**: Quality standards for automotive embedded software

---

**Last Updated**: 2026-05-29
**Architecture Version**: 1.0
**Status**: Production Ready

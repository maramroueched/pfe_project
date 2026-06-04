# ECU BCM - Body Control Module

## Overview

The Body Control Module (BCM) ECU is responsible for managing vehicle body functions, specifically:
- **Rain Detection**: Monitoring the MH-RD rain sensor on PE0
- **Windshield Wiper Control**: Controlling a rain_wiper actuator on PD13 via PWM (TIM3_CH1)

## Architecture

### Professional Layered Architecture

```
┌─────────────────────────────────────────────────┐
│          Application Layer (main.c)             │
│      - Main task initialization                 │
│      - System configuration                     │
└─────────────────────────────────────────────────┘
                       ↓
┌─────────────────────────────────────────────────┐
│          ECU Layer (ecu_bcm.c/h)                │
│      - RTOS Task Management                     │
│      - Business Logic (debouncing, control)     │
│      - Status Management                        │
└─────────────────────────────────────────────────┘
         ↓                    ↓
┌──────────────────┐  ┌──────────────────┐
│ Sensor Driver    │  │ Actuator Driver  │
│ (rain_sensor)    │  │ (rain_wiper)     │
└──────────────────┘  └──────────────────┘
         ↓                    ↓
┌──────────────────┐  ┌──────────────────┐
│ HAL GPIO (PE0)   │  │ HAL PWM (PD13)   │
└──────────────────┘  └──────────────────┘
```

### File Structure

```
Services/ECU_BCM/
├── inc/
│   └── ecu_bcm.h      # BCM header with public API
├── src/
│   └── ecu_bcm.c      # BCM implementation with RTOS task
└── tasks/
   ├── detecteur_de_pluie/inc + src
   ├── verrouillage/inc + src
   ├── headlight_controller/inc + src
   ├── lighting_controller/inc + src
   ├── indicator_controller/inc + src
   └── horn_controller/inc + src

Drivers/Sensors/rain_sensor/
├── rain_sensor.h      # Rain sensor driver header
└── rain_sensor.c      # Rain sensor driver implementation

Drivers/Actuators/rain_wiper/
├── rain_wiper.h       # Wiper actuator header
└── rain_wiper.c       # Wiper actuator implementation

Core/Src/main.c        # Main application file
Core/Inc/main.h        # Main header file
```

## Hardware Connections

### Rain Sensor (MH-RD)
- **Port**: PE0 (GPIO Port E, Pin 0)
- **Type**: Digital input (Active LOW)
- **Logic**:
  - LOW (GPIO_PIN_RESET) = Rain detected
  - HIGH (GPIO_PIN_SET) = No rain
- **Pull-up**: Yes (internal pull-up enabled)

### Servo Motor
- **Port**: PD13 (GPIO Port D, Pin 13)
- **Timer**: TIM4_CH2 (PWM)
- **Frequency**: 50 Hz (20ms period)
- **PWM Control**:
  - 1.0 ms  → 0° (MIN position - wipers up)
  - 1.5 ms  → 90° (NEUTRAL position)
  - 2.0 ms  → 180° (MAX position - wipers down)
- **Prescaler**: 16 (16 MHz / 16 = 1 MHz)
- **Period**: 20000 ticks (1 MHz / 20000 = 50 Hz)

## RTOS Task Details

### Task Parameters
- **Name**: "BCM_Task"
- **Stack Size**: 256 * 4 bytes = 1 KB
- **Priority**: osPriorityAboveNormal
- **Period**: 100 ms (runs every 100ms)
- **Max Heap**: ~2 KB (context + stack)

### Task Flow

```
┌────────────────────────────────────┐
│   BCM_Task Main Loop (100ms)       │
└────────────────────────────────────┘
              ↓
┌────────────────────────────────────┐
│ 1. Read Rain Sensor                │
│    - Get current state             │
│    - Check debounce counter        │
│    - Update debounced state        │
└────────────────────────────────────┘
              ↓
┌────────────────────────────────────┐
│ 2. Determine Servo Target          │
│    - Rain detected? → Target = 180°│
│    - No rain?      → Target = 0°   │
└────────────────────────────────────┘
              ↓
┌────────────────────────────────────┐
│ 3. Smooth Servo Movement           │
│    - Move 5° per task cycle        │
│    - Update PWM duty cycle         │
│    - Check for target reached      │
└────────────────────────────────────┘
              ↓
         Task Complete
         Sleep 100ms
```

### Debouncing Logic

**Goal**: Filter noise from the rain sensor

- **Debounce Count**: 3 consecutive readings
- **Debounce Period**: 50 ms between reads
- **Total Confirmation Time**: ~150 ms before state change

**State Machine**:
```
[No Rain] --3 LOW readings--> [Rain Detected]
[Rain Detected] --3 HIGH readings--> [No Rain]
```

### Servo Movement Strategy

**Smooth Motion**: Instead of instant movement, servo moves in 5° increments

- **Normal Speed**: 5° per 100ms task cycle = 50°/sec
- **Full Range (0-180°)**: ~3.6 seconds

This prevents jerky servo motion and extends servo lifespan.

## API Reference

### BCM Module Functions

#### `osStatus_t ecu_bcm_init(TIM_HandleTypeDef *tim_handle)`
- **Purpose**: Initialize BCM module with servo timer
- **Parameters**: 
  - `tim_handle`: Pointer to TIM4 handle
- **Returns**: osOK on success, error code otherwise
- **Notes**: Must be called before ecu_bcm_start()

#### `osStatus_t ecu_bcm_start(void)`
- **Purpose**: Create and start the BCM RTOS task
- **Returns**: osOK on success
- **Notes**: Call after osKernelInitialize() but before osKernelStart()

#### `osStatus_t ecu_bcm_stop(void)`
- **Purpose**: Stop the BCM task
- **Returns**: osOK on success
- **Notes**: Task is terminated but hardware stays initialized

#### `const bcm_status_t* ecu_bcm_get_status(void)`
- **Purpose**: Get current BCM status
- **Returns**: Pointer to status structure
- **Fields**:
  - `state`: Current operational state
  - `rain_status`: Current rain detection state
  - `servo_angle`: Current servo angle (0-180°)
  - `task_counter`: Number of task cycles completed
  - `error_counter`: Number of errors occurred

#### `rain_state_t ecu_bcm_get_rain_status(void)`
- **Purpose**: Get last detected rain state
- **Returns**: RAIN_DETECTED or RAIN_NOT_DETECTED

#### `bcm_state_t ecu_bcm_get_state(void)`
- **Purpose**: Get BCM operational state
- **Returns**: BCM_STATE_IDLE, BCM_STATE_RUNNING, BCM_STATE_ERROR, or BCM_STATE_STOPPED

### Rain Sensor Driver Functions

#### `HAL_StatusTypeDef rain_sensor_init(void)`
- **Purpose**: Initialize rain sensor GPIO
- **Returns**: HAL_OK on success

#### `rain_state_t rain_sensor_read(void)`
- **Purpose**: Read current rain sensor state
- **Returns**: RAIN_DETECTED or RAIN_NOT_DETECTED

#### `bool rain_sensor_is_raining(void)`
- **Purpose**: Check if it's raining (convenience function)
- **Returns**: true if raining, false otherwise

### Servo Motor Driver Functions

#### `HAL_StatusTypeDef servo_init(TIM_HandleTypeDef *tim_handle)`
- **Purpose**: Initialize servo motor PWM
- **Parameters**: `tim_handle` - TIM4 handle
- **Returns**: HAL_OK on success
- **Notes**: Sets servo to neutral (90°) on init

#### `HAL_StatusTypeDef servo_set_angle(uint16_t angle)`
- **Purpose**: Set servo to specific angle (0-180°)
- **Parameters**: `angle` - Desired angle
- **Returns**: HAL_OK on success

#### `uint16_t servo_get_angle(void)`
- **Purpose**: Get current servo angle
- **Returns**: Current angle (0-180°)

#### `HAL_StatusTypeDef servo_move_min(void)` / `servo_move_max(void)` / `servo_move_neutral(void)`
- **Purpose**: Move servo to preset positions
- **Returns**: HAL_OK on success

## Usage Example

```c
// In main.c after osKernelInitialize()

// Initialize BCM with TIM4 handle
if (ecu_bcm_init(&htim4) != osOK) {
    Error_Handler();
}

// Start BCM RTOS task
if (ecu_bcm_start() != osOK) {
    Error_Handler();
}

// Later, check status
const bcm_status_t *status = ecu_bcm_get_status();
printf("Rain: %s, Servo: %d°, State: %d\n",
       status->rain_status ? "YES" : "NO",
       status->servo_angle,
       status->state);
```

## State Diagrams

### BCM State Machine

```
   ┌─────────────┐
   │   IDLE      │
   └────────┬────┘
            │ ecu_bcm_start()
            ↓
   ┌─────────────┐
   │  RUNNING    │ ← Main task loop
   └────────┬────┘
            │ ecu_bcm_stop()
            ↓
   ┌─────────────┐
   │  STOPPED    │
   └─────────────┘

   Any state can transition to ERROR if:
   - Hardware initialization fails
   - Task creation fails
   - Servo control error
   - Sensor read error
```

### Rain Detection State Machine

```
       ┌────────────────────────────┐
       │   RAIN_NOT_DETECTED        │
       │   (Servo → 0°)             │
       └────────────┬───────────────┘
                    │ (3 LOW readings
                    │  over 150ms)
                    ↓
       ┌────────────────────────────┐
       │   RAIN_DETECTED            │
       │   (Servo → 180°)           │
       └────────────┬───────────────┘
                    │ (3 HIGH readings
                    │  over 150ms)
                    ↓
       ┌────────────────────────────┐
       │   RAIN_NOT_DETECTED        │
       └────────────────────────────┘
```

## Configuration Parameters

All parameters can be modified in `ecu_bcm.h`:

```c
#define BCM_TASK_STACK_SIZE     256        // Task stack size (units of 4 bytes)
#define BCM_TASK_PRIORITY       osPriorityAboveNormal
#define BCM_TASK_PERIOD_MS      100        // Task execution period

#define RAIN_DEBOUNCE_COUNT     3          // Consecutive reads for confirmation
#define RAIN_DEBOUNCE_PERIOD_MS 50         // Period between sensor reads

#define SERVO_MOVEMENT_STEP     5          // Degrees per task cycle
#define SERVO_MOVEMENT_DELAY_MS 50         // Delay between steps (not used)
```

## Error Handling

### Error Sources
1. **Initialization Errors**:
   - Invalid timer handle
   - GPIO initialization failure
   - PWM initialization failure

2. **Runtime Errors**:
   - Servo control failure during operation
   - Task creation failure
   - RTOS queue/semaphore errors

### Error Recovery
- All errors are counted in `error_counter`
- State transitions to `BCM_STATE_ERROR`
- Task continues running but may operate in limited mode

## Performance Metrics

### Timing Analysis
- **Sensor Read**: < 1 µs (GPIO operation)
- **Debounce Processing**: < 100 µs
- **Servo Angle Calculation**: < 10 µs
- **PWM Update**: < 5 µs
- **Total Task Overhead**: ~150 µs per cycle
- **Task CPU Load**: ~0.15% (150 µs / 100 ms)

### Memory Usage
- **RAM**: ~1.2 KB (task stack + context)
- **Flash**: ~8 KB (code + constants)

## Testing Recommendations

### Unit Tests
1. **Rain Sensor**:
   - Test GPIO read operations
   - Test debouncing logic with simulated sensor changes
   - Verify active-low logic

2. **Servo Driver**:
   - Test angle-to-pulse conversion
   - Verify PWM frequency (50 Hz)
   - Test boundary conditions (0°, 90°, 180°)

3. **BCM Task**:
   - Test state transitions
   - Verify smooth movement algorithm
   - Monitor for memory leaks

### Integration Tests
1. **Full System**:
   - Connect real rain sensor
   - Connect real servo motor
   - Verify wiper operation during rain simulation
   - Check for servo stutter or jerking

### Stress Tests
1. Rapid rain sensor changes
2. Multiple servo position commands
3. Long-running stability test (24+ hours)

## Troubleshooting

### Servo Not Moving
- Check TIM4 clock enable
- Verify PD13 GPIO configuration (AF2_TIM4)
- Check servo power supply
- Test PWM with oscilloscope

### Servo Jerky Motion
- Adjust SERVO_MOVEMENT_STEP (lower = smoother)
- Increase BCM_TASK_PERIOD_MS for slower movement
- Check servo torque specifications

### Rain Sensor Not Detecting
- Verify PE0 connection
- Check sensor power supply
- Test with multimeter (should be LOW when raining)
- Adjust RAIN_DEBOUNCE_COUNT if too sensitive

### RTOS Task Not Starting
- Verify osKernelInitialize() called before ecu_bcm_init()
- Check FreeRTOS configuration (heap size, task count)
- Check for stack overflow in other tasks

## Future Enhancements

1. **Multi-Speed Wiper Control**:
   - Low speed (0-90°)
   - Medium speed (full range)
   - High speed (faster movement)

2. **Intermittent Wiper Mode**:
   - Time-based intervals (5s, 10s, 30s)
   - Adaptive intervals based on rain intensity

3. **Status Logging**:
   - UART debug output
   - Event logging to EEPROM
   - Statistics collection

4. **Safety Features**:
   - Servo position timeout detection
   - Current sensing for blocked wiper detection
   - Thermal protection

## License

Copyright (c) 2026. All rights reserved.

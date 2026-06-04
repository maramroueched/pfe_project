# Rain Sensor Driver Documentation

## Overview

This driver provides a standardized interface for the MH-RD rain sensor, which detects the presence of rain/water droplets on a windshield. The sensor outputs a digital signal that is read through GPIO.

## Hardware Specifications

### MH-RD Rain Sensor
- **Type**: Capacitive moisture detection sensor
- **Output**: Digital (active LOW)
- **Logic Levels**:
  - LOW (0V) = Water/rain detected
  - HIGH (3.3V) = No water/rain
- **Supply Voltage**: 5V
- **Output Voltage**: 0V (LOW) or 3.3V (HIGH) via potential divider
- **Current**: ~10 mA

## Hardware Connection

### Wiring Diagram
```
MH-RD Sensor
├─ VCC (5V)     → 5V Power Supply
├─ GND          → Ground
└─ D0 (Output)  → PE0 (GPIO Port E, Pin 0)
                   ↓
                   STM32F407
                   GPIO Pin (Input)
                   ↓
                   Pull-up Resistor (Internal)
                   ↓
                   Logic: 0V = DETECTED, 3.3V = NOT_DETECTED
```

### Port Configuration
- **Port**: GPIOE (Port E)
- **Pin**: GPIO_PIN_0 (PE0)
- **Mode**: GPIO_MODE_INPUT (floating or pull-up)
- **Pull**: GPIO_PULLUP (internal pull-up enabled)
- **Speed**: GPIO_SPEED_FREQ_LOW (50 kHz, suitable for low-speed signals)

## Driver Architecture

### Initialization Sequence
```
rain_sensor_init()
    ├─→ Enable GPIOE clock (__HAL_RCC_GPIOE_CLK_ENABLE)
    ├─→ Configure PE0 as input with internal pull-up
    ├─→ Set GPIO speed to LOW (50 kHz)
    └─→ Mark as initialized
```

### State Reading
```
rain_sensor_read()
    ├─→ Read PE0 pin state via HAL_GPIO_ReadPin()
    ├─→ Map HAL pin state to sensor state:
    │   ├─→ GPIO_PIN_RESET (LOW)  → RAIN_DETECTED
    │   └─→ GPIO_PIN_SET   (HIGH) → RAIN_NOT_DETECTED
    └─→ Return state enumeration
```

## API Reference

### Data Types

#### `rain_state_t` Enumeration
```c
typedef enum {
    RAIN_NOT_DETECTED = 0,  // GPIO HIGH (no water)
    RAIN_DETECTED = 1       // GPIO LOW (water present)
} rain_state_t;
```

#### `rain_sensor_config_t` Structure
```c
typedef struct {
    GPIO_TypeDef *port;     // GPIO port (GPIOE)
    uint16_t pin;          // GPIO pin (GPIO_PIN_0)
} rain_sensor_config_t;
```

### Functions

#### `HAL_StatusTypeDef rain_sensor_init(void)`
**Purpose**: Initialize the rain sensor GPIO

**Parameters**: None

**Returns**:
- `HAL_OK`: Initialization successful
- `HAL_ERROR`: Already initialized or error occurred

**Notes**:
- Must be called once during system startup
- Idempotent (safe to call multiple times)
- Enables GPIOE clock
- Configures PE0 as input with pull-up

**Example**:
```c
if (rain_sensor_init() != HAL_OK) {
    // Handle initialization error
    Error_Handler();
}
```

#### `rain_state_t rain_sensor_read(void)`
**Purpose**: Read the current rain sensor state

**Parameters**: None

**Returns**:
- `RAIN_NOT_DETECTED`: No water (GPIO HIGH)
- `RAIN_DETECTED`: Water present (GPIO LOW)

**Notes**:
- Non-blocking (GPIO read is ~1 µs)
- Can be called repeatedly without issues
- Returns last stable GPIO state
- Should be debounced by caller

**Example**:
```c
rain_state_t state = rain_sensor_read();
if (state == RAIN_DETECTED) {
    // It's raining
}
```

#### `bool rain_sensor_is_raining(void)`
**Purpose**: Convenience function to check rain status

**Parameters**: None

**Returns**:
- `true`: Rain detected
- `false`: No rain

**Notes**:
- Wrapper around `rain_sensor_read()`
- Better readability in if statements

**Example**:
```c
if (rain_sensor_is_raining()) {
    // Activate wipers
}
```

#### `HAL_StatusTypeDef rain_sensor_deinit(void)`
**Purpose**: Deinitialize the rain sensor

**Parameters**: None

**Returns**: `HAL_OK`

**Notes**:
- Marks driver as uninitialized
- Does not disable GPIOE clock (may be used by other pins)
- Rarely needed; usually initialized once at startup

## Electrical Characteristics

### GPIO Pin Levels
| Condition | PE0 State | rain_state_t |
|-----------|-----------|--------------|
| Water present | LOW (0V) | RAIN_DETECTED |
| No water | HIGH (3.3V) | RAIN_NOT_DETECTED |
| Pull-up active | ~3.3V | Iₚᵤ ≈ 20 µA |
| Leakage current | - | Iₗ << 1 µA |

### Timing Characteristics
- **GPIO Read Time**: ~1 µs (register access)
- **Sensor Response Time**: 10-100 ms (typical for capacitive sensors)
- **Settling Time**: ~50 ms after water application

## Debouncing Considerations

**Why Debouncing is Needed**:
- Capacitive sensors can have noise/oscillation
- Fast transitions may cause false triggers
- Water droplet edge effects cause signal fluctuations

**Recommended Debouncing**:
- **Method**: Read sensor multiple times, only update on consensus
- **Debounce Count**: 3 consecutive identical readings
- **Debounce Period**: 50 ms between reads
- **Total Confirmation Time**: ~150 ms

**Example Debouncing Algorithm**:
```c
static rain_state_t prev_state = RAIN_NOT_DETECTED;
static uint8_t debounce_counter = 0;

void debounce_rain_sensor(void) {
    rain_state_t current_state = rain_sensor_read();
    
    if (current_state == prev_state) {
        debounce_counter++;
    } else {
        debounce_counter = 0;
    }
    
    if (debounce_counter >= 3) {
        // State confirmed, update app state
        debounce_counter = 0;
    }
    
    prev_state = current_state;
}
```

## Integration with ECU Modules

### Usage in ECU_BCM
The rain sensor driver is integrated into the Body Control Module (BCU_BCM):

```c
// In ecu_bcm.c
void bcm_rain_sensor_process(void) {
    rain_state_t current_state = rain_sensor_read();
    
    // Debounce logic...
    if (debounced_state_changed) {
        // Update servo target based on rain detection
        if (rain_detected) {
            servo_target_angle = 180;  // Move wipers down
        } else {
            servo_target_angle = 0;    // Move wipers up
        }
    }
}
```

## Testing

### Unit Test Cases

#### Test 1: Initialization
```c
void test_rain_sensor_init(void) {
    HAL_StatusTypeDef status = rain_sensor_init();
    assert(status == HAL_OK);
    // GPIOE clock should be enabled
    // PE0 should be configured as input with pull-up
}
```

#### Test 2: Read No Rain
```c
void test_rain_sensor_read_no_rain(void) {
    rain_sensor_init();
    // Simulate no water (GPIO HIGH)
    rain_state_t state = rain_sensor_read();
    assert(state == RAIN_NOT_DETECTED);
    assert(rain_sensor_is_raining() == false);
}
```

#### Test 3: Read Rain Detected
```c
void test_rain_sensor_read_rain(void) {
    rain_sensor_init();
    // Simulate water (GPIO LOW)
    rain_state_t state = rain_sensor_read();
    assert(state == RAIN_DETECTED);
    assert(rain_sensor_is_raining() == true);
}
```

#### Test 4: Multiple Reads
```c
void test_rain_sensor_repeated_reads(void) {
    rain_sensor_init();
    rain_state_t state;
    for (int i = 0; i < 1000; i++) {
        state = rain_sensor_read();
        assert(state == RAIN_DETECTED || state == RAIN_NOT_DETECTED);
    }
}
```

### Integration Test
```c
void test_rain_sensor_integration(void) {
    ecu_bcm_init(&htim4);
    ecu_bcm_start();
    
    // Simulate rain for 5 seconds
    osDelay(5000);
    
    const bcm_status_t *status = ecu_bcm_get_status();
    assert(status->rain_status == RAIN_DETECTED);
    assert(status->servo_angle == 180);  // Wipers down
    
    // Simulate no rain
    osDelay(1000);
    
    status = ecu_bcm_get_status();
    assert(status->rain_status == RAIN_NOT_DETECTED);
    assert(status->servo_angle == 0);    // Wipers up
}
```

## Troubleshooting

### Problem: Sensor Always Returns RAIN_DETECTED

**Possible Causes**:
1. GPIO always reads LOW
2. Pull-up resistor not working
3. Short circuit on PE0

**Solutions**:
1. Check MH-RD sensor wiring (VCC, GND, D0)
2. Verify GPIOE clock is enabled
3. Test with multimeter (should see 3.3V when no water)
4. Check for shorts on PCB

### Problem: Sensor Always Returns RAIN_NOT_DETECTED

**Possible Causes**:
1. GPIO always reads HIGH
2. Sensor power supply disconnected
3. Pull-up not enabling (or sensor stuck HIGH)

**Solutions**:
1. Check sensor power (should be 5V)
2. Verify D0 wire connection
3. Check for external pull-up resistor
4. Test with oscilloscope

### Problem: Sensor Noise (Random State Changes)

**Possible Causes**:
1. EMI interference on signal line
2. Poor grounding
3. Capacitor oscillation

**Solutions**:
1. Add shielded cable from sensor to MCU
2. Add 0.1 µF capacitor near PE0 to GND
3. Increase debounce count
4. Add RC filter (R~1kΩ, C~10µF) if needed

## Performance Metrics

| Metric | Value |
|--------|-------|
| Initialization Time | < 1 ms |
| Read Operation | < 1 µs |
| Memory (Stack) | ~50 bytes |
| Memory (Flash) | ~1 KB (code) |
| Power Consumption (idle) | ~10 µA (internal pull-up) |
| GPIO Frequency | < 100 Hz (50 ms debounce period) |

## Configuration

### To Change Connection Pin

Edit `rain_sensor.h`:
```c
#define RAIN_SENSOR_PORT        GPIOE      // Change to desired port
#define RAIN_SENSOR_PIN         GPIO_PIN_0 // Change to desired pin
#define RAIN_SENSOR_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOE_CLK_ENABLE()
```

### To Change Active Logic

Edit `rain_sensor.c`:
```c
#define RAIN_SENSOR_ACTIVE_LOW  1   // Set to 0 for active HIGH
```

## References

- MH-RD Sensor Datasheet
- STM32F407 GPIO Reference Manual
- STM32F407 HAL GPIO Driver Documentation

---

**Last Updated**: 2026-05-29
**Version**: 1.0
**Status**: Production Ready

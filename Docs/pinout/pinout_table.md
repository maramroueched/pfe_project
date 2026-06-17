# Pinout Table (Current Implementation)

Source: `Core/Inc/main.h`, `Core/Src/gpio.c`, `Core/Src/tim.c`, `Core/Src/adc.c`, `Core/Src/i2c.c`

---

## 1. BCM (Body Control Module)

| Pin | Signal Name | Direction / Type | Mode / Configuration | Active Level / Range | Description / Usage |
|---|---|---|---|---|---|
| **PE0** | Rain sensor | Input | GPIO Input (No pull) | LOW = Rain detected | Optical rain detector input |
| **PE1** | Bouton phares | Input | GPIO Input (Pull-up) | LOW = Pressed | Headlight toggle button |
| **PE2** | Bouton éclairage | Input | GPIO Input (Pull-up) | LOW = Pressed | Interior light toggle button |
| **PE4** | Capteur porte | Input | GPIO Input (Pull-up) | LOW = Door open | Door open sensor input |
| **PA2** | Bouton clignotant gauche | Input | GPIO Input (Pull-up) | LOW = Pressed | Left blinker button |
| **PA3** | Bouton clignotant droit | Input | GPIO Input (Pull-up) | LOW = Pressed | Right blinker button |
| **PA4** | Bouton klaxon | Input | GPIO Input (Pull-up) | LOW = Pressed | Horn activation button |
| **PB0** | LED phare | Output | GPIO Output PP | HIGH = On | Headlight indicator LED |
| **PB1** | LED feux arrière | Output | GPIO Output PP | HIGH = On | Tail lights indicator LED |
| **PB2** | LED clignotant gauche | Output | GPIO Output PP | HIGH = On | Left indicator blinker LED |
| **PB4** | LED clignotant droit | Output | GPIO Output PP | HIGH = On | Right indicator blinker LED |
| **PB5** | LED intérieur | Output | GPIO Output PP | HIGH = On | Cabin interior lighting LED |
| **PB6** | Buzzer | Output | GPIO Output PP | HIGH = On | Horn buzzer output |
| **PB7** | Relais porte | Output | GPIO Output PP | HIGH = Locked | Door lock relay actuator |
| **PA6** | Essuie-glace servo | PWM | TIM3_CH1 (AF2) | 50 Hz PWM (1.0-2.0 ms) | Wiper servo motor control |

---

## 2. ACM (Airbag Control Module)

| Pin | Signal Name | Direction / Type | Mode / Configuration | Active Level / Range | Description / Usage |
|---|---|---|---|---|---|
| **PC0** | Capteur piezo choc | Input | Analog | ADC1_IN10 (0 - 4095) | Crash piezo impact/shock sensor |
| **PC1** | Switch ceinture | Input | GPIO Input (Pull-up) | LOW = Fastened | Seatbelt buckle contact sensor |
| **PC2** | Capteur occupation siège | Input | Analog | ADC1_IN12 (0 - 4095) | FSR seat pressure sensor (occupancy) |
| **PB10** | Accel SCL | I2C | I2C2 SCL (AF4) | Fast Mode (400 kHz) | MPU6050 Accelerometer SCL line |
| **PB11** | Accel SDA | I2C | I2C2 SDA (AF4) | Fast Mode (400 kHz) | MPU6050 Accelerometer SDA line |
| **PC3** | Airbag relais | Output | GPIO Output PP | LOW = Deploy | Airbag deployment trigger relay (Active Low) |
| **PC4** | Prétensionneur | Output | GPIO Output PP | HIGH = Deploy | Seatbelt pretensioner trigger relay |
| **PD0** | Buzzer alerte ceinture | Output | GPIO Output PP | HIGH = Active | Seatbelt unbuckled alert buzzer |
| **PD1** | LED crash rouge | Output | GPIO Output PP | HIGH = Crash | Crash detected alarm LED (Red) |
| **PD2** | LED nominal | Output | GPIO Output PP | HIGH = Normal | System status OK LED (Green) |
| **PD3** | LED airbag status | Output | GPIO Output PP | HIGH = Deployed/Warning | Airbag status warning LED |
| **PD4** | LED piezo alert | Output | GPIO Output PP | HIGH = Impact | Impact threshold detected indicator LED |

---

## 3. SEAT (Seat Control Module)

| Pin | Signal Name | Direction / Type | Mode / Configuration | Active Level / Range | Description / Usage |
|---|---|---|---|---|---|
| **PA0** | Joystick Y | Input | Analog | ADC1_IN0 (0 - 4095) | Manual seat displacement (forward/back) |
| **PA1** | Joystick X | Input | Analog | ADC1_IN1 (0 - 4095) | Joystick X axis (reserved) |
| **PB12** | Bouton P1 | Input | GPIO Input (Pull-up) | LOW = Pressed | Profile 1 Save (Long) / Recall (Short) |
| **PB13** | Bouton P2 | Input | GPIO Input (Pull-up) | LOW = Pressed | Profile 2 Save (Long) / Recall (Short) |
| **PB14** | Bouton P3 | Input | GPIO Input (Pull-up) | LOW = Pressed | Profile 3 Save (Long) / Recall (Short) |
| **PD12** | LED status siège | Output | GPIO Output PP | HIGH = Saving profile | Profile storage status LED |
| **PA7** | Servo dossier | PWM | TIM3_CH2 (AF2) | 50 Hz PWM (1.0-2.0 ms) | Seat backrest angle servo control |
| **PB8** | OLED SCL | I2C | I2C1 SCL (AF4) | Fast Mode (400 kHz) | SSD1306 OLED display clock line |
| **PB9** | OLED SDA | I2C | I2C1 SDA (AF4) | Fast Mode (400 kHz) | SSD1306 OLED display data line |

---

## 4. Debug / Console

| Pin | Signal Name | Direction / Type | Mode / Configuration | Active Level / Range | Description / Usage |
|---|---|---|---|---|---|
| **PD5** | USART2 TX | Output | USART2 (AF7) | 115200 bps | Console logging output (`printf`) |
| **PD6** | USART2 RX | Input | USART2 (AF7) | 115200 bps | Debug shell receive line |
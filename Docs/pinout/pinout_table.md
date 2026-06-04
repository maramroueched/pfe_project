# Pinout Table (Current Implementation)

Source: `Core/Inc/main.h`, `Core/Src/gpio.c`, `Core/Src/tim.c`

## Entrées

| Signal | Port/Pin | Mode | Pull | Active level | Usage |
|---|---|---|---|---|---|
| Rain sensor | PE0 | Input | No pull | LOW = pluie | Détecteur pluie |
| Bouton phares | PE1 | Input | Pull-up | LOW = appui | Headlight toggle |
| Bouton éclairage | PE2 | Input | Pull-up | LOW = appui | Interior lighting toggle |
| Capteur porte | PE4 | Input | Pull-up | LOW = actif | Door lock logic |
| Btn clignotant gauche | PA2 | Input | Pull-up | LOW = appui | Indicator left toggle |
| Btn clignotant droit | PA3 | Input | Pull-up | LOW = appui | Indicator right toggle |
| Btn klaxon | PA4 | Input | Pull-up | LOW = appui | Horn |

## Sorties GPIO

| Signal | Port/Pin | Mode | Default | Usage |
|---|---|---|---|---|
| LED phare | PB0 | Output PP | RESET | Headlight |
| LED feux arrière | PB1 | Output PP | RESET | Rear light |
| LED indicateur gauche | PB2 | Output PP | RESET | Left blinker |
| LED indicateur droit | PB4 | Output PP | RESET | Right blinker |
| LED intérieur | PB5 | Output PP | RESET | Interior lighting |
| Buzzer | PB6 | Output PP | RESET | Horn |
| Relais porte | PB7 | Output PP | RESET | Door lock pulse |

## PWM / Communication

| Signal | Port/Pin | Peripheral | Config | Usage |
|---|---|---|---|---|
| Essuie-glace servo | PA6 | TIM3_CH1 (AF2) | PSC=15, ARR=19999, PWM1 | Servo 50 Hz |
| USART2 TX | PD5 | USART2 | 115200 | `printf` TX |
| USART2 RX | PD6 | USART2 | 115200 | Debug RX |
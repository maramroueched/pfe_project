# Pinout Notes

## Electrical conventions
- Boutons configurés en pull-up interne.
- Appui bouton = niveau bas (`GPIO_PIN_RESET`).
- Sorties LEDs/Buzzer/Relais actives à `GPIO_PIN_SET`.
- Capteur pluie interprété actif bas.

## Servo timing
- Timer: TIM3 CH1 sur PA6.
- Horloge timer effective configurée pour obtenir 50 Hz:
  - `Prescaler = 15`
  - `Period = 19999`
- Les commandes servo utilisent le driver `Drivers/Actuators/servo`.

## Maintenance rule
Après régénération CubeMX:
- vérifier `main.h`, `gpio.c`, `tim.c`.
- mettre à jour ce dossier `Docs/` si pin mapping ou mode GPIO changent.
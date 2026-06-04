# Documentation

Ce dossier contient la documentation projet maintenue à partir de l'implémentation réelle.

## Structure
- `architecture/overview.md` : vue d'ensemble logicielle et flux d'initialisation.
- `architecture/runtime_flow.md` : cycles des tâches BCM et interactions BSP/RTE.
- `pinout/pinout_table.md` : mapping des GPIO utilisés (entrées/sorties/PWM/UART).
- `pinout/notes.md` : conventions électriques (actif bas, pull-up, etc.).

## Source of truth
- Pin mapping : `Core/Inc/main.h`, `Core/Src/gpio.c`, `Core/Src/tim.c`.
- Orchestration BCM : `App/bcm_app.c`, `Core/Src/freertos.c`, `Services/ECU_BCM/src/ecu_bcm.c`.
- Config tâches : `Config/bcm_cfg.h`.
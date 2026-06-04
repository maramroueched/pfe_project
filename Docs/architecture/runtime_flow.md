# BCM Runtime Flow

## Cycle des tâches BCM

### 1. Rain detector (`detecteur_de_pluie`)
- Lit capteur pluie (driver rain sensor).
- Commande servo min/max.
- Delais configurés:
  - `DETECTEUR_PLUIE_ACTIVE_DELAY_MS`
  - `DETECTEUR_PLUIE_IDLE_DELAY_MS`

### 2. Door lock (`verrouillage`)
- Lit état porte via BSP.
- Impulse relais porte via BSP.
- Période: `VERROUILLAGE_TASK_PERIOD_MS`.

### 3. Headlight controller
- Détection front d'appui bouton phares (actif bas via BSP).
- Toggle:
  - phare avant
  - feux arrière
- Debounce: `HEADLIGHT_DEBOUNCE_MS`
- Période: `HEADLIGHT_TASK_PERIOD_MS`.

### 4. Interior lighting controller
- Détection front bouton éclairage intérieur.
- Toggle LED intérieur.
- Debounce: `LIGHTING_DEBOUNCE_MS`
- Période: `LIGHTING_TASK_PERIOD_MS`.

### 5. Indicator controller
- Toggle gauche et droite indépendants.
- Clignotement commun:
  - demi-période `INDICATOR_BLINK_HALF_PERIOD_MS`
- Période tâche: `INDICATOR_TASK_PERIOD_MS`.

### 6. Horn controller
- Buzzer actif tant que bouton klaxon appuyé.
- Période: `HORN_TASK_PERIOD_MS`.

## BSP vs RTE (dans ce projet)
- BSP : adaptation matérielle (GPIO/pins/polarités).
- RTE : couche de médiation logicielle (optionnelle, `BCM_USE_RTE`).
- État actuel: les tâches BCM passent majoritairement par BSP.
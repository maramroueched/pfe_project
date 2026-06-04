# Fault module

`Fault/` centralise la gestion des défauts système. Les services métier ne doivent pas prendre de décision de sûreté eux-mêmes: ils détectent une anomalie et appellent `fault_report(...)`. Le gestionnaire conserve l'historique, met à jour l'état de santé global et peut, plus tard, déclencher de l'inhibition ou du mode dégradé.

## Fichiers

- `fault_codes.h` : codes de défaut et niveaux de gravité.
- `fault_manager.h` / `fault_manager.c` : API et stockage des défauts.
- `fault.h` / `fault.c` : façade application, appelée par `App`.

## Contrat d'appel

- `App/app_init.c` appelle `Fault_Init()` au démarrage.
- `Fault_Init()` appelle `fault_manager_init()` et peut enregistrer des hooks de log ou de supervision.
- Les services dans `Services/ECU_BCM/` appellent `fault_report(code, severity)` lorsqu'ils détectent un comportement anormal.

## Format des codes

Les codes sont structurés de manière simple:

- bits de poids fort: domaine (`FAULT_DOMAIN_BCM`, `FAULT_DOMAIN_COMM`, `FAULT_DOMAIN_POWER`)
- bits de poids faible: identifiant du défaut dans ce domaine

Exemples:

- `FAULT_RAIN_SENSOR_STUCK`
- `FAULT_SERVO_UNREACHABLE`
- `FAULT_HEADLIGHT_BUTTON`
- `FAULT_UART_TIMEOUT`

## Sévérités

- `FAULT_SEVERITY_INFO`
- `FAULT_SEVERITY_WARNING`
- `FAULT_SEVERITY_CRITICAL`
- `FAULT_SEVERITY_FATAL`

## Exemple de politique

- `INFO` : simple trace.
- `WARNING` : anomalie non bloquante, on continue.
- `CRITICAL` : fonction inhibée ou mode dégradé.
- `FATAL` : arrêt sûr ou demande d'arrêt système.

## Exemple de flux

1. Une tâche lit un capteur.
2. Si la valeur est incohérente ou bloquée trop longtemps, elle appelle `fault_report(...)`.
3. `fault_manager` enregistre le défaut et met à jour le niveau de santé.
4. `App` ou un service de supervision peut consulter `fault_get_health()`.

## Règle importante

Les services ne doivent pas appeler `Fault_Init()`. Ils ne font que signaler les anomalies via `fault_report(...)`. L'initialisation appartient à `App`.


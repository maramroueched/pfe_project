# Power module

`Power/` centralise les transitions d'alimentation du calculateur. L'objectif est de garder les séquences ON / SLEEP / OFF dans un seul endroit, au lieu de disperser des appels GPIO ou des règles de mise en veille dans les services.

## Fichiers

- `power_manager.h` : API publique du gestionnaire d'alimentation.
- `power_manager.c` : état courant et fonctions de demande de transition.
- `power_sequences.c` : séquences concrètes de transition et état sûr des sorties.

## Rôle dans l'architecture

- `App` initialise le module via `power_manager_init()`.
- Les services ne doivent pas manipuler directement les séquences d'alimentation.
- Les couches métier peuvent demander une transition via `power_request_sleep()`, `power_request_on()` ou `power_request_off()`.

## Politique simple

- `ON` : retour au fonctionnement normal.
- `SLEEP` : arrêt des sorties non essentielles et mise dans un état sûr.
- `OFF` : arrêt propre du système.

## Règle importante

Les séquences d'alimentation doivent rester dans `Power/`, pas dans `App/` ni dans `Services/ECU_BCM/`.

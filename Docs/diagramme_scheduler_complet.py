# -*- coding: utf-8 -*-
"""Diagramme UNIQUE et complet de l'ordonnancement du projet.

Reprend les couleurs du diagramme d'origine (lavande / bleu clair / gris-beige)
et corrige tout le contenu pour coller au code reel :
  - couche haute  : scheduler/ (rm/edf/cbs + wcet_monitor) = les politiques
  - couche milieu : Config/task_priorities.h + services (vraies taches)
  - couche basse  : FreeRTOS + CMSIS (le noyau qui execute)
  - encart runtime : Sched_Daemon (1 ms) + tick hook qui pilotent EDF/CBS
  - bande basse    : la sequence repetee a chaque tick (1 ms)
"""

import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch

# ---- Palette reprise de l'image d'origine ----
LAV_BG   = "#EFEBFB"; LAV_CARD = "#E4DCF7"; LAV_LN = "#B6A2E0"   # lavande (scheduler)
BLU_BG   = "#DCEBFB"; BLU_CARD = "#CCE0F6"; BLU_LN = "#90BCE6"   # bleu clair (taches)
GRY_BG   = "#F2F0EC"; GRY_CARD = "#E6E3DD"; GRY_LN = "#C6C1B9"   # gris-beige (OS)
TITLE    = "#1E2A3A"   # texte titres (navy slate)
SUB      = "#5C6B7A"   # sous-titres gris
ARROW    = "#3A4654"
PURPLE   = "#6C4FB8"
BLUE     = "#1565A8"
GRAY     = "#6B7280"

HERE = os.path.dirname(os.path.abspath(__file__))
OUT  = os.path.join(HERE, "_sched_img", "scheduler_complet.png")
os.makedirs(os.path.dirname(OUT), exist_ok=True)

fig, ax = plt.subplots(figsize=(13.6, 9.4), dpi=170)
ax.set_xlim(0, 100); ax.set_ylim(0, 100); ax.axis("off")

# ---- Titre general ----
ax.text(50, 97.6, "Ordonnancement du projet — du paramètre au CPU",
        color=TITLE, fontsize=17, fontweight="bold", ha="center", va="center")
ax.text(50, 94.3,
        "Le noyau exécute TOUJOURS la tâche prête de plus haute priorité — "
        "RM/EDF/CBS ne font que régler ces priorités.",
        color=SUB, fontsize=10.3, ha="center", va="center", style="italic")


def layer(y, h, bg, ln, title, subtitle):
    ax.add_patch(FancyBboxPatch((2, y), 96, h, boxstyle="round,pad=0,rounding_size=1.4",
                 fc=bg, ec=ln, lw=1.6, zorder=1))
    ax.text(50, y + h - 2.6, title, color=TITLE, fontsize=13.5,
            fontweight="bold", ha="center", va="center", zorder=3)
    ax.text(50, y + h - 5.6, subtitle, color=SUB, fontsize=9.6,
            ha="center", va="center", zorder=3, style="italic")


def cards(items, y, h, card_fc, card_ln, n_cols, font=8.4):
    """items: list of (title, detail). Repartit n_cols cartes sur la largeur."""
    margin = 4.0
    total_w = 96 - 2 * margin
    gap = 2.2
    cw = (total_w - (n_cols - 1) * gap) / n_cols
    for i, (t, d) in enumerate(items):
        cx = 2 + margin + i * (cw + gap)
        ax.add_patch(FancyBboxPatch((cx, y), cw, h, boxstyle="round,pad=0.15,rounding_size=0.9",
                     fc=card_fc, ec=card_ln, lw=1.2, zorder=4))
        ax.text(cx + cw / 2, y + h - 2.0, t, color=TITLE, fontsize=9.0,
                fontweight="bold", ha="center", va="center", zorder=5)
        ax.text(cx + cw / 2, y + (h - 3.4) / 2, d, color="#27313F", fontsize=font,
                ha="center", va="center", zorder=5)


def vfleche(x, y_top, y_bot, label, sublabel="", col=ARROW):
    ax.add_patch(FancyArrowPatch((x, y_top), (x, y_bot), arrowstyle="-|>",
                 mutation_scale=20, color=col, lw=2.4, zorder=2))
    ax.text(x + 1.6, (y_top + y_bot) / 2 + 0.6, label, color=col, fontsize=10.2,
            fontweight="bold", va="center", ha="left", family="monospace")
    if sublabel:
        ax.text(x + 1.6, (y_top + y_bot) / 2 - 1.9, sublabel, color=SUB,
                fontsize=8.4, va="center", ha="left", style="italic")


# =========================================================================
# COUCHE 1 — scheduler/  (lavande)
# =========================================================================
layer(67.5, 23.5, LAV_BG, LAV_LN,
      "scheduler/ — la couche d'ordonnancement  (sujet de l'étude)",
      "scheduler.c choisit la politique (à la compilation) et calcule les priorités des tâches")
cards([
    ("scheduler.c",   "façade : choisit le\nmode et enregistre\nles tâches"),
    ("rm / edf / cbs", "3 backends de politique\ncalculent / ajustent\nles priorités"),
    ("wcet_monitor",  "DWT->CYCCNT (mesure)\nprotocol_send + CSV\ndes métriques"),
], y=69.0, h=14.5, card_fc=LAV_CARD, card_ln=LAV_LN, n_cols=3)

# encart RUNTIME (mecanisme dynamique) — pose a cheval sous la couche lavande
ax.add_patch(FancyBboxPatch((54, 60.2), 44, 5.6, boxstyle="round,pad=0.2,rounding_size=0.9",
             fc="#FBF6E9", ec="#D9B450", lw=1.4, zorder=5))
ax.text(76, 63.0,
        "⚙ Sched_Daemon (prio MAX, 1 ms) + vApplicationTickHook (ISR SysTick)\n"
        "réajustent les priorités pendant l'exécution",
        color="#8A6D1A", fontsize=8.6, fontweight="bold", ha="center", va="center", zorder=6)

# fleche couche1 -> couche2
vfleche(28, 67.2, 58.3, "vTaskPrioritySet()", "règle les priorités au runtime", col=PURPLE)

# =========================================================================
# COUCHE 2 — taches + config  (bleu clair)
# =========================================================================
layer(34.0, 23.5, BLU_BG, BLU_LN,
      "Tâches applicatives  +  Config/task_priorities.h  (source unique)",
      "Services/*.c : osThreadNew(attr) + Scheduler_RegisterTask(handle, période, WCET) "
      "— surchargé par vehicle_profiles/*.h")
cards([
    ("ACM_Safety",     "T=50 ms\nprio CRITICAL\nWCET 1.5 ms"),
    ("ACM_Sensors",    "T=20 ms\nprio HIGH\nWCET 1.5 ms"),
    ("BCM_DoorLock",   "T=100 ms\nprio HIGH\nWCET 2 ms"),
    ("SEAT_Joystick",  "T=50 ms\nprio NORMAL\nWCET 1.5 ms"),
    ("SVC_CAN_Reader", "T=50 ms\nprio HIGH\nWCET 1.2 ms"),
    ("… 14 tâches",    "(BCM / ACM /\nSEAT / CAN)\n+ tâches de charge"),
], y=35.5, h=14.5, card_fc=BLU_CARD, card_ln=BLU_LN, n_cols=6, font=7.8)

# fleche couche2 -> couche3
vfleche(28, 33.7, 26.3, "osThreadNew()", "→ xTaskCreate()", col=BLUE)

# =========================================================================
# COUCHE 3 — FreeRTOS + CMSIS  (gris-beige)
# =========================================================================
layer(8.5, 17.0, GRY_BG, GRY_LN,
      "FreeRTOS + CMSIS — le noyau temps réel (exécute réellement)",
      "préemptif à priorités fixes : SysTick 1 kHz + PendSV — ne connaît ni RM, ni EDF, ni CBS")
cards([
    ("tasks.c / list.c", "élection de la\ntâche prio max"),
    ("port.c (Cortex-M4)", "PendSV =\nchangement de contexte"),
    ("cmsis_os2.c", "osThreadNew →\nTaskHandle_t natif"),
    ("FreeRTOSConfig.h", "tick 1 kHz · 56 prio\nTICK_HOOK = 1"),
], y=10.0, h=8.0, card_fc=GRY_CARD, card_ln=GRY_LN, n_cols=4, font=8.0)

# =========================================================================
# Bande basse — la boucle a chaque tick (1 ms)
# =========================================================================
ax.text(50, 5.4,
        "Toutes les 1 ms, l'interruption d'horloge (SysTick) réveille le Sched_Daemon qui réajuste "
        "les priorités,\npuis le noyau bascule (PendSV) vers la tâche prête la plus prioritaire.",
        color="#3A4654", fontsize=8.8, ha="center", va="center", fontweight="bold")
ax.text(50, 1.4,
        "Même cible (STM32F407 @168 MHz), mêmes tâches — seule la politique change (build-time).",
        color=SUB, fontsize=8.6, ha="center", va="center", style="italic")

fig.savefig(OUT, dpi=170, bbox_inches="tight", facecolor="white", pad_inches=0.18)
print("OK ->", OUT)

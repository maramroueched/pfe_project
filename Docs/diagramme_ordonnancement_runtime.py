# -*- coding: utf-8 -*-
"""Vision DYNAMIQUE de l'ordonnancement (vs la vue statique en couches).

Montre QUAND et QUI prend la decision a l'execution :
  - une phase d'amorcage (une seule fois) : creation + admission + priorites initiales
  - une boucle repetee a chaque tick (1 ms) : SysTick -> tick hook -> Sched_Daemon
    -> vTaskPrioritySet -> PendSV -> le noyau elit la tache READY de plus haute prio
  - une bande comparative RM / EDF / CBS sur l'etape de decision.

Fidele au code reel : scheduler.c (facade + Sched_Daemon + vApplicationTickHook),
rm/edf/cbs_scheduler.c, FreeRTOSConfig.h (tick 1 kHz, PendSV)."""

import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Rectangle

# Palette reprise de la presentation
NAVY   = "#0D2444"
BLUE   = "#1565A8"
SKY    = "#3FA4D8"
CARD   = "#EAF1F8"
CARDLN = "#9DB8D6"
DARK   = "#0A1628"
GREEN  = "#28B463"
ORANGE = "#E67E22"
RED    = "#C0392B"
PURPLE = "#7D3C98"
WHITE  = "#FFFFFF"

HERE = os.path.dirname(os.path.abspath(__file__))
OUT  = os.path.join(HERE, "_sched_img", "ordonnancement_runtime.png")
os.makedirs(os.path.dirname(OUT), exist_ok=True)

fig, ax = plt.subplots(figsize=(13.6, 8.6), dpi=170)
ax.set_xlim(0, 100)
ax.set_ylim(0, 100)
ax.axis("off")

# ----- Bandeau titre -----
ax.add_patch(FancyBboxPatch((1, 93.4), 98, 5.6,
             boxstyle="round,pad=0,rounding_size=1.2", fc=NAVY, ec="none", zorder=2))
ax.text(3.2, 96.2, "Ordonnancement — vision dynamique (quand & qui décide)",
        color=WHITE, fontsize=16.5, fontweight="bold", va="center")
ax.text(97, 96.2, "scheduler.c + FreeRTOS", color=SKY,
        fontsize=10.5, va="center", ha="right", style="italic")

# Idee-cle (rappel) : le noyau n'a que des priorites fixes ; nos politiques
# ne font que REGLER ces priorites.
ax.text(50, 90.6,
        "Le noyau FreeRTOS exécute TOUJOURS la tâche prête de plus haute priorité. "
        "RM/EDF/CBS ne font que RÉGLER ces priorités — au bon moment.",
        color=NAVY, fontsize=10.6, ha="center", va="center", style="italic")

# ==========================================================================
# 1) AMORCAGE — une seule fois
# ==========================================================================
ax.text(3.2, 87.0, "① Au démarrage — une seule fois (App_Start → Scheduler_Start)",
        color=NAVY, fontsize=12.5, fontweight="bold", va="center")

boot = [
    ("osThreadNew(attr)\n+ Scheduler_RegisterTask",
     "chaque service crée sa tâche (CMSIS)\net déclare période + WCET", BLUE),
    ("Scheduler_Start()\n→ test d'admission",
     "RM : U = Σ Cᵢ/Tᵢ  ≤  n(2^{1/n}−1)\nsinon Fault_Report(ADMISSION_FAIL)", ORANGE),
    ("priorités initiales\nposées (vTaskPrioritySet)",
     "RM : figées (période courte → prio haute)\nEDF/CBS : point de départ, recalculé ensuite", GREEN),
]
bw, bh = 30.0, 11.0
gap = (94 - 3 * bw) / 2
y0 = 73.5
xc = []
for i, (title, detail, accent) in enumerate(boot):
    bx = 3.0 + i * (bw + gap)
    xc.append(bx + bw / 2)
    ax.add_patch(FancyBboxPatch((bx, y0), bw, bh,
                 boxstyle="round,pad=0.2,rounding_size=1.0", fc=CARD, ec=CARDLN, lw=1.2, zorder=3))
    ax.add_patch(FancyBboxPatch((bx, y0 + bh - 3.4), bw, 3.4,
                 boxstyle="round,pad=0.2,rounding_size=1.0", fc=accent, ec="none", zorder=4))
    ax.text(bx + bw / 2, y0 + bh - 1.7, title, color=WHITE, fontsize=9.4,
            fontweight="bold", ha="center", va="center", zorder=5)
    ax.text(bx + bw / 2, y0 + (bh - 3.4) / 2, detail, color=DARK, fontsize=8.5,
            ha="center", va="center", zorder=5)
for i in range(2):
    ax.add_patch(FancyArrowPatch((xc[i] + bw / 2 - 0.5, y0 + bh / 2),
                 (xc[i + 1] - bw / 2 + 0.5, y0 + bh / 2),
                 arrowstyle="-|>", mutation_scale=15, color=NAVY, lw=1.8, zorder=2))

# fleche descendante vers la boucle
ax.add_patch(FancyArrowPatch((50, y0 - 0.3), (50, 65.4),
             arrowstyle="-|>", mutation_scale=18, color=NAVY, lw=2.2, zorder=2))
ax.text(51.4, 68.0, "osKernelStart() — le noyau prend la main", color=PURPLE,
        fontsize=9.6, fontweight="bold", va="center")

# separateur
ax.add_patch(Rectangle((3, 63.4), 94, 0.16, fc=CARDLN, ec="none"))

# ==========================================================================
# 2) BOUCLE A CHAQUE TICK (1 ms)
# ==========================================================================
ax.text(3.2, 60.2, "② En régime permanent — répété à chaque tick SysTick (1 kHz = 1 ms)",
        color=NAVY, fontsize=12.5, fontweight="bold", va="center")

steps = [
    ("1", "SysTick ISR", "interruption 1 kHz\nincrémente le tick", PURPLE),
    ("2", "Tick hook", "vApplicationTickHook\nCBS : échantillonne la\ntâche interrompue", ORANGE),
    ("3", "Sched_Daemon", "tâche prio MAX, 1 ms\nedf_/cbs_periodic_update\n(RM : ne fait rien)", BLUE),
    ("4", "vTaskPrioritySet", "réordonne les priorités\nselon la politique", GREEN),
    ("5", "PendSV", "changement de\ncontexte (sauve/\nrestaure registres)", PURPLE),
    ("6", "Noyau élit", "tâche READY de plus\nhaute priorité → RUN\n(WCET_START/STOP)", NAVY),
]
n = len(steps)
sw, sh = 14.2, 17.5
sgap = (94 - n * sw) / (n - 1)
sy = 40.0
sc = []
for i, (num, title, detail, accent) in enumerate(steps):
    sx = 3.0 + i * (sw + sgap)
    sc.append((sx, sx + sw / 2))
    ax.add_patch(FancyBboxPatch((sx, sy), sw, sh,
                 boxstyle="round,pad=0.2,rounding_size=1.1", fc=CARD, ec=CARDLN, lw=1.2, zorder=3))
    ax.add_patch(FancyBboxPatch((sx, sy + sh - 4.0), sw, 4.0,
                 boxstyle="round,pad=0.2,rounding_size=1.1", fc=accent, ec="none", zorder=4))
    ax.add_patch(plt.Circle((sx + 2.1, sy + sh - 2.0), 1.5,
                 fc=WHITE, ec=accent, lw=1.4, zorder=6))
    ax.text(sx + 2.1, sy + sh - 2.0, num, color=accent, fontsize=10.5,
            fontweight="bold", ha="center", va="center", zorder=7)
    ax.text(sx + sw / 2 + 1.2, sy + sh - 2.0, title, color=WHITE, fontsize=9.2,
            fontweight="bold", ha="center", va="center", zorder=6)
    ax.text(sx + sw / 2, sy + (sh - 4.0) / 2, detail, color=DARK, fontsize=8.0,
            ha="center", va="center", zorder=5)
for i in range(n - 1):
    ax.add_patch(FancyArrowPatch((sc[i][0] + sw, sy + sh / 2 - 2),
                 (sc[i + 1][0], sy + sh / 2 - 2),
                 arrowstyle="-|>", mutation_scale=14, color=NAVY, lw=1.9, zorder=2))

# boucle de retour 6 -> 1 (1 ms plus tard)
ax.add_patch(FancyArrowPatch((sc[5][1], sy - 0.2), (sc[0][1], sy - 0.2),
             arrowstyle="-|>", mutation_scale=15, color=SKY, lw=1.8,
             connectionstyle="arc3,rad=0.18", zorder=2))
ax.text(50, sy - 6.0, "↑ 1 ms plus tard : tick suivant → la boucle recommence",
        color=BLUE, fontsize=9.2, fontweight="bold", ha="center", va="center")

# ==========================================================================
# 3) BANDE COMPARATIVE : ce que decide chaque politique (etapes 3-4)
# ==========================================================================
ax.text(3.2, 28.2, "③ Au cœur de la décision (étapes 2→4) — ce qui distingue les 3 politiques",
        color=NAVY, fontsize=12.5, fontweight="bold", va="center")

pol = [
    ("RM — statique", BLUE,
     "• priorités calculées 1 fois au start\n"
     "• critère : période (T court → prio haut)\n"
     "• le daemon ne tourne pas\n"
     "• le noyau seul suffit ensuite"),
    ("EDF — dynamique", GREEN,
     "• Sched_Daemon recalcule toutes les 1 ms\n"
     "• critère : échéance la plus proche\n"
     "• tri par deadline → vTaskPrioritySet\n"
     "• prio haute = deadline imminente"),
    ("CBS — EDF + isolation", ORANGE,
     "• tick hook charge le budget q de la tâche\n"
     "• budget q ≤ 0 → throttle (prio = idle)\n"
     "• deadline atteinte → réapprovisionne q=Q\n"
     "• un dépassement reste confiné"),
]
pw, ph = 30.0, 17.0
pgap = (94 - 3 * pw) / 2
py = 7.5
for i, (title, accent, detail) in enumerate(pol):
    px = 3.0 + i * (pw + pgap)
    ax.add_patch(FancyBboxPatch((px, py), pw, ph,
                 boxstyle="round,pad=0.2,rounding_size=1.1", fc=WHITE, ec=accent, lw=1.8, zorder=3))
    ax.add_patch(FancyBboxPatch((px, py + ph - 3.6), pw, 3.6,
                 boxstyle="round,pad=0.2,rounding_size=1.1", fc=accent, ec="none", zorder=4))
    ax.text(px + pw / 2, py + ph - 1.8, title, color=WHITE, fontsize=10.0,
            fontweight="bold", ha="center", va="center", zorder=5)
    ax.text(px + 1.6, py + (ph - 3.6) / 2, detail, color=DARK, fontsize=8.2,
            ha="left", va="center", zorder=5)

# pied
ax.text(50, 2.2,
        "Même cible (STM32F407 @168 MHz), mêmes tâches — seule la politique change (build-time). "
        "Le noyau ne connaît ni RM, ni EDF, ni CBS : il n'obéit qu'aux priorités.",
        color="#4A6E8C", fontsize=9.3, ha="center", va="center", style="italic")

fig.savefig(OUT, dpi=170, bbox_inches="tight", facecolor="white", pad_inches=0.15)
print("OK ->", OUT)

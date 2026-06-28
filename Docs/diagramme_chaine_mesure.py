# -*- coding: utf-8 -*-
"""Diagramme de la 'Chaine de mesure du WCET (par tache)' :
frise temporelle DWT (start/exec/stop) + pipeline de traitement en 6 etapes."""

import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Rectangle
from matplotlib.lines import Line2D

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
WHITE  = "#FFFFFF"

HERE = os.path.dirname(os.path.abspath(__file__))
OUT  = os.path.join(HERE, "_sched_img", "chaine_mesure_wcet.png")
os.makedirs(os.path.dirname(OUT), exist_ok=True)

fig, ax = plt.subplots(figsize=(13.2, 7.6), dpi=170)
ax.set_xlim(0, 100)
ax.set_ylim(0, 100)
ax.axis("off")

# ----- Bandeau titre -----
ax.add_patch(FancyBboxPatch((1, 92.5), 98, 6.2,
             boxstyle="round,pad=0,rounding_size=1.2",
             fc=NAVY, ec="none", zorder=2))
ax.text(3.2, 95.6, "Chaîne de mesure du WCET — par tâche",
        color=WHITE, fontsize=17, fontweight="bold", va="center")
ax.text(97, 95.6, "wcet_monitor.c", color=SKY,
        fontsize=10.5, va="center", ha="right", style="italic")

# ==========================================================================
# 1) FRISE TEMPORELLE : cycle de vie d'une instance de tache
# ==========================================================================
ax.text(3.2, 88.5, "① Acquisition matérielle (compteur de cycles ARM)",
        color=NAVY, fontsize=13, fontweight="bold", va="center")

tl_y = 73.0           # ligne de base de la frise
tl_x0, tl_x1 = 8, 78
# ligne temps
ax.add_patch(FancyArrowPatch((tl_x0, tl_y), (tl_x1 + 3, tl_y),
             arrowstyle="-|>", mutation_scale=18, color=DARK, lw=1.6, zorder=3))
ax.text(tl_x1 + 4.5, tl_y, "t", fontsize=12, style="italic", va="center")

# fenetre d'execution de la tache
exec_x0, exec_x1 = 24, 60
ax.add_patch(Rectangle((exec_x0, tl_y + 0.6), exec_x1 - exec_x0, 7.0,
             fc=BLUE, ec=NAVY, lw=1.2, alpha=0.92, zorder=4))
ax.text((exec_x0 + exec_x1) / 2, tl_y + 4.1, "exécution de la tâche\n(corps applicatif)",
        color=WHITE, fontsize=10.5, fontweight="bold", ha="center", va="center", zorder=5)

# marqueurs START / STOP
for xm, lab, sub, col in [
    (exec_x0, "wcet_monitor_start(id)", "start = DWT->CYCCNT", GREEN),
    (exec_x1, "wcet_monitor_stop(id)",  "cyc = CYCCNT − start", RED),
]:
    ax.add_patch(FancyArrowPatch((xm, tl_y + 10.8), (xm, tl_y + 0.4),
                 arrowstyle="-|>", mutation_scale=13, color=col, lw=2.0, zorder=6))
    ax.text(xm, tl_y + 11.9, lab, color=col, fontsize=9.6, fontweight="bold",
            ha="center", va="bottom")
    ax.text(xm, tl_y - 1.3, sub, color=DARK, fontsize=8.6, family="monospace",
            ha="center", va="top")

# accolade "cycles ecoules"
ax.annotate("", xy=(exec_x0, tl_y - 5.4), xytext=(exec_x1, tl_y - 5.4),
            arrowprops=dict(arrowstyle="<->", color=BLUE, lw=1.4))
ax.text((exec_x0 + exec_x1) / 2, tl_y - 6.9,
        "cycles écoulés  →  µs = cyc / (SystemCoreClock/1e6)     "
        "[1 cycle ≈ 5,95 ns @ 168 MHz]",
        color=BLUE, fontsize=9.4, ha="center", va="top", fontweight="bold")

# encart init (a gauche de la frise)
ax.add_patch(FancyBboxPatch((81, tl_y - 2.5), 17, 12.5,
             boxstyle="round,pad=0.2,rounding_size=1.0", fc=CARD, ec=CARDLN, lw=1.0))
ax.text(89.5, tl_y + 8.3, "Pré-requis", color=NAVY, fontsize=10, fontweight="bold", ha="center")
ax.text(89.5, tl_y + 3.3,
        "wcet_monitor_init()\nactive DWT->CYCCNT\n(résolution 1 cycle)",
        color=DARK, fontsize=8.8, ha="center", va="center")

# separateur
ax.add_patch(Rectangle((3, 63.2), 94, 0.18, fc=CARDLN, ec="none"))

# ==========================================================================
# 2) PIPELINE DE TRAITEMENT (etapes 2 -> 6)
# ==========================================================================
ax.text(3.2, 60.0, "② Traitement & export logiciel (à chaque fin de tâche)",
        color=NAVY, fontsize=13, fontweight="bold", va="center")

# boites du pipeline : (num, titre, detail, couleur d'accent)
steps = [
    ("2", "Mesure",
     "capture CYCCNT\n+ tick courant", BLUE),
    ("3", "Conversion",
     "cycles → µs\ncyc / (clk / 1e6)", BLUE),
    ("4", "Agrégation",
     "min / moy / max\n+ nb d'exécutions", GREEN),
    ("5", "Échéance",
     "réponse > période\n→ deadline_miss", ORANGE),
    ("6", "Export",
     "CSV (RM/EDF/CBS)\n+ send → RPi4", SKY),
]

n = len(steps)
box_w, box_h = 17.0, 18.5
gap = (94 - n * box_w) / (n - 1)
y0 = 30
x = 3.0
centers = []
for i, (num, title, detail, accent) in enumerate(steps):
    bx = x + i * (box_w + gap)
    cx = bx + box_w / 2
    centers.append((bx, cx))
    # carte
    ax.add_patch(FancyBboxPatch((bx, y0), box_w, box_h,
                 boxstyle="round,pad=0.2,rounding_size=1.2",
                 fc=CARD, ec=CARDLN, lw=1.2, zorder=3))
    # bandeau accent en haut
    ax.add_patch(FancyBboxPatch((bx, y0 + box_h - 4.2), box_w, 4.2,
                 boxstyle="round,pad=0.2,rounding_size=1.2",
                 fc=accent, ec="none", zorder=4))
    # badge numero (cercle au coin haut-gauche, chevauchant le bandeau)
    ax.add_patch(plt.Circle((bx + 2.2, y0 + box_h - 2.1), 1.55,
                 fc=WHITE, ec=accent, lw=1.4, zorder=6))
    ax.text(bx + 2.2, y0 + box_h - 2.1, num, color=accent, fontsize=11,
            fontweight="bold", ha="center", va="center", zorder=7)
    # titre centre dans le bandeau
    ax.text(bx + box_w / 2 + 1.4, y0 + box_h - 2.1, title, color=WHITE,
            fontsize=10.0, fontweight="bold", ha="center", va="center", zorder=6)
    # detail
    ax.text(cx, y0 + (box_h - 4.2) / 2, detail, color=DARK, fontsize=8.8,
            ha="center", va="center", zorder=5)

# fleches entre les boites
for i in range(n - 1):
    x_from = centers[i][0] + box_w
    x_to   = centers[i + 1][0]
    ax.add_patch(FancyArrowPatch((x_from, y0 + box_h / 2), (x_to, y0 + box_h / 2),
                 arrowstyle="-|>", mutation_scale=16, color=NAVY, lw=2.0, zorder=2))

# branche "Fault_Report" sous l'etape 5
bx5, cx5 = centers[3]
ax.add_patch(FancyArrowPatch((cx5, y0), (cx5, y0 - 7.5),
             arrowstyle="-|>", mutation_scale=14, color=RED, lw=1.8))
ax.add_patch(FancyBboxPatch((cx5 - 12, y0 - 14.8), 24, 7.0,
             boxstyle="round,pad=0.2,rounding_size=1.0", fc="#FDEDEC", ec=RED, lw=1.3))
ax.text(cx5, y0 - 11.3,
        "Fault_Report(DEADLINE_MISS)\nWARNING — 1er dépassement seulement",
        color=RED, fontsize=8.7, fontweight="bold", ha="center", va="center")

# boucle de re-export "toutes les 2 s" sous l'etape 6
bx6, cx6 = centers[4]
ax.add_patch(FancyArrowPatch((cx6, y0), (cx6, y0 - 7.5),
             arrowstyle="-|>", mutation_scale=14, color=SKY, lw=1.8,
             connectionstyle="arc3,rad=0"))
ax.text(cx6, y0 - 9.0, "périodique : 2 s", color=BLUE, fontsize=9.0,
        fontweight="bold", ha="center", va="center")

# legende des phases (accolades sous les groupes)
def phase_bracket(i0, i1, label, color):
    x_a = centers[i0][0] - 0.4
    x_b = centers[i1][0] + box_w + 0.4
    yb = y0 + box_h + 2.2
    ax.plot([x_a, x_a, x_b, x_b], [yb - 1, yb, yb, yb - 1], color=color, lw=1.6)
    ax.text((x_a + x_b) / 2, yb + 1.2, label, color=color, fontsize=10.5,
            fontweight="bold", ha="center", va="bottom")

phase_bracket(0, 1, "Mesure", BLUE)
phase_bracket(2, 3, "Surveillance", GREEN)
phase_bracket(4, 4, "Diffusion", SKY)

# pied
ax.text(50, 2.0,
        "Même charge, même cible (STM32F407 @168 MHz) — seule la politique d'ordonnancement "
        "change (build-time) → comparaison RM / EDF / CBS équitable",
        color="#4A6E8C", fontsize=9.5, ha="center", va="center", style="italic")

fig.savefig(OUT, dpi=170, bbox_inches="tight", facecolor="white", pad_inches=0.15)
print("OK ->", OUT)

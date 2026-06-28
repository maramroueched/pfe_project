# -*- coding: utf-8 -*-
"""Ajoute 2 slides (Methode de mesure WCET + Resultats/Comparaison RM-EDF-CBS)
apres le slide 20 (1-based) de la presentation, en reprenant son style."""

import os, csv, shutil, copy
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

from pptx import Presentation
from pptx.util import Inches, Pt, Emu
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE

PPTX = r"C:\Users\roich\Downloads\ECU_SDV_Presentation_corrige.pptx"
CSV  = r"C:\Users\roich\STM32CubeIDE\workspace_1.18.0\pfe_project\Docs\timing\wcet_compare.csv"
HERE = os.path.dirname(os.path.abspath(__file__))
CHART = os.path.join(HERE, "_sched_img", "wcet_compare.png")
os.makedirs(os.path.dirname(CHART), exist_ok=True)

# ---- Palette reprise de la presentation ----
NAVY   = "0D2444"   # barre / strips
BG     = "2A6099"   # fond (overlay 50%)
BGLINE = "3465A4"
SKY    = "87CEEB"   # sous-titre
DOT    = "3FA4D8"
FOOT   = "4A6E8C"
WHITE  = "FFFFFF"
DARK   = "0A1628"   # texte sur carte claire
BLUE   = "1565A8"   # code / accent
RED    = "C0392B"
CARD   = "EAF1F8"   # fond carte clair
CARDHD = "153A66"   # strip d'en-tete de carte
RM_C, EDF_C, CBS_C = "2E86C1", "E67E22", "28B463"

# --------------------------------------------------------------------------
# 1) Graphique comparatif
# --------------------------------------------------------------------------
def build_chart():
    rows = []
    with open(CSV, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            rows.append(r)
    # exclure les services entierement nuls (SVC_CAN_Reader)
    rows = [r for r in rows
            if int(r["RM_wcet_avg_us"]) + int(r["EDF_wcet_avg_us"]) + int(r["CBS_wcet_avg_us"]) > 0]
    names = [r["service"] for r in rows]
    rm  = [int(r["RM_wcet_avg_us"])  for r in rows]
    edf = [int(r["EDF_wcet_avg_us"]) for r in rows]
    cbs = [int(r["CBS_wcet_avg_us"]) for r in rows]

    x = np.arange(len(names))
    w = 0.27
    fig, ax = plt.subplots(figsize=(9.2, 3.0), dpi=150)
    fig.patch.set_facecolor("white")
    b1 = ax.bar(x - w, rm,  w, label="RM",  color="#"+RM_C,  edgecolor="#222", linewidth=0.4)
    b2 = ax.bar(x,     edf, w, label="EDF", color="#"+EDF_C, edgecolor="#222", linewidth=0.4)
    b3 = ax.bar(x + w, cbs, w, label="CBS", color="#"+CBS_C, edgecolor="#222", linewidth=0.4)

    ax.set_yscale("log")
    ax.set_ylabel("WCET moyen (µs) — échelle log", fontsize=9)
    ax.set_title("WCET moyen par service et par politique d'ordonnancement",
                 fontsize=11, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(names, rotation=30, ha="right", fontsize=7.5)
    ax.tick_params(axis="y", labelsize=8)
    ax.legend(loc="upper left", fontsize=8.5, ncol=3, framealpha=0.9)
    ax.grid(axis="y", linestyle=":", alpha=0.5)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    fig.tight_layout()
    fig.savefig(CHART, dpi=150, bbox_inches="tight", facecolor="white")
    plt.close(fig)

# --------------------------------------------------------------------------
# Helpers de mise en page (style de la presentation)
# --------------------------------------------------------------------------
def rect(slide, l, t, w, h, fill, line=None, line_w=0, rounded=False):
    shp = slide.shapes.add_shape(
        MSO_SHAPE.ROUNDED_RECTANGLE if rounded else MSO_SHAPE.RECTANGLE,
        Inches(l), Inches(t), Inches(w), Inches(h))
    shp.fill.solid()
    shp.fill.fore_color.rgb = RGBColor.from_string(fill)
    if line:
        shp.line.color.rgb = RGBColor.from_string(line)
        shp.line.width = Pt(line_w)
    else:
        shp.line.fill.background()
    shp.shadow.inherit = False
    return shp

def text(slide, l, t, w, h, runs, align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP,
         space_after=2, line_spacing=None):
    """runs: liste de paragraphes ; chaque paragraphe = liste de (txt,size,bold,color,font)."""
    tb = slide.shapes.add_textbox(Inches(l), Inches(t), Inches(w), Inches(h))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    for m in (tf.margin_left, ):
        pass
    tf.margin_left = Pt(4); tf.margin_right = Pt(4)
    tf.margin_top = Pt(2); tf.margin_bottom = Pt(2)
    first = True
    for para in runs:
        p = tf.paragraphs[0] if first else tf.add_paragraph()
        first = False
        p.alignment = align
        p.space_after = Pt(space_after)
        if line_spacing:
            p.line_spacing = line_spacing
        for (txt, size, bold, color, font) in para:
            r = p.add_run(); r.text = txt
            r.font.size = Pt(size); r.font.bold = bold
            r.font.color.rgb = RGBColor.from_string(color)
            r.font.name = font
    return tb

def chrome(slide, title, subtitle, footer):
    """Fond + barre d'en-tete + titre + sous-titre + pastille + pied de page."""
    # fond (overlay translucide comme la presentation)
    bg = rect(slide, 0, 0, 10.0, 5.625, BG)
    bg.fill.fore_color.rgb = RGBColor.from_string(BG)
    # alpha 50% via XML
    sp = bg.fill.fore_color._xFill
    from pptx.oxml.ns import qn
    srgb = sp.find(qn('a:srgbClr'))
    a = srgb.makeelement(qn('a:alpha'), {'val': '50000'})
    srgb.append(a)
    # barre
    rect(slide, 0, 0, 10.0, 1.10, NAVY)
    text(slide, 0.45, 0.05, 8.6, 0.62, [[(title, 21, True, WHITE, "Calibri")]],
         anchor=MSO_ANCHOR.MIDDLE)
    text(slide, 0.45, 0.66, 8.8, 0.34, [[(subtitle, 11, False, SKY, "Calibri")]])
    text(slide, 9.18, 0.30, 0.5, 0.42, [[("●", 14, False, DOT, "Calibri")]])
    # pied
    text(slide, 0.30, 5.34, 9.4, 0.26, [[(footer, 8, False, FOOT, "Calibri")]])
    rect(slide, 0.0, 5.30, 10.0, 0.012, BGLINE)

def card(slide, l, t, w, h, header):
    rect(slide, l, t, w, h, CARD, rounded=True)
    rect(slide, l, t, w, 0.40, CARDHD, rounded=True)
    text(slide, l + 0.12, t + 0.02, w - 0.24, 0.36,
         [[(header, 11, True, WHITE, "Calibri")]], anchor=MSO_ANCHOR.MIDDLE)

# --------------------------------------------------------------------------
# 2) Slide A : Methode de mesure WCET
# --------------------------------------------------------------------------
def slide_method(prs, blank):
    s = prs.slides.add_slide(blank)
    chrome(s, "Mesure du WCET — Méthodologie",
           "wcet_monitor.c · compteur de cycles DWT · export CSV / RPi4",
           "ECU SDV Embarqué  ·  PFE 2026  ·  Mesure WCET — méthode")

    # ---- Carte gauche : chaine de mesure (etapes numerotees) ----
    card(s, 0.40, 1.28, 4.55, 3.92, "Chaîne de mesure (par tâche)")
    steps = [
        ("1", "Activation du compteur de cycles ARM (DWT→CYCCNT) dans "
              "wcet_monitor_init() — un cycle = 1/168 MHz ≈ 5,95 ns."),
        ("2", "À l'entrée de chaque tâche : wcet_monitor_start(id) capture "
              "CYCCNT et le tick courant."),
        ("3", "À la sortie : wcet_monitor_stop(id) calcule les cycles écoulés "
              "et les convertit en µs."),
        ("4", "Agrégation glissante : min / moyenne / max + compteur "
              "d'exécutions, par tâche."),
        ("5", "Détection d'échéance manquée : si temps de réponse > période → "
              "deadline_miss + Fault_Report (1er seulement)."),
        ("6", "Export : Metrics_DumpCSV() (en-tête tagué RM/EDF/CBS) et "
              "protocol_send(DATA_WCET_STATS) vers le RPi4 toutes les 2 s."),
    ]
    y = 1.78
    for num, txt in steps:
        rect(s, 0.55, y, 0.30, 0.30, BLUE, rounded=True)
        text(s, 0.55, y - 0.02, 0.30, 0.34, [[(num, 11, True, WHITE, "Calibri")]],
             align=PP_ALIGN.CENTER, anchor=MSO_ANCHOR.MIDDLE)
        text(s, 0.95, y - 0.05, 3.90, 0.55, [[(txt, 9, False, DARK, "Calibri")]],
             line_spacing=0.95)
        y += 0.555

    # ---- Carte droite haut : le code ----
    card(s, 5.10, 1.28, 4.50, 2.18, "Cœur de la mesure (wcet_monitor.c)")
    code = (
        "start = DWT->CYCCNT;\n"
        "...  /* exécution de la tâche */\n"
        "cyc  = DWT->CYCCNT - start;\n"
        "us   = cyc / (SystemCoreClock/1e6);\n"
        "if (us > m->wcet_max) m->wcet_max = us;\n"
        "if (resp_ticks > period) m->deadline_misses++;"
    )
    text(s, 5.25, 1.74, 4.22, 1.62, [[(code, 9.5, False, BLUE, "Courier New")]],
         line_spacing=1.05)

    # ---- Carte droite bas : parametres cles ----
    card(s, 5.10, 3.62, 4.50, 1.58, "Paramètres clés")
    params = [
        [("▸  Horloge cœur : ", 9.5, True, DARK, "Calibri"),
         ("168 MHz (STM32F407)", 9.5, False, DARK, "Calibri")],
        [("▸  Résolution : ", 9.5, True, DARK, "Calibri"),
         ("≈ 5,95 ns / cycle (non intrusif, matériel)", 9.5, False, DARK, "Calibri")],
        [("▸  Période d'export : ", 9.5, True, DARK, "Calibri"),
         ("2 s, comparable RM / EDF / CBS", 9.5, False, DARK, "Calibri")],
        [("▸  Même charge, même cible : ", 9.5, True, DARK, "Calibri"),
         ("seule la politique change (build-time)", 9.5, False, DARK, "Calibri")],
    ]
    text(s, 5.25, 4.06, 4.25, 1.10, params, line_spacing=1.0, space_after=3)
    return s

# --------------------------------------------------------------------------
# 3) Slide B : Resultats & comparaison
# --------------------------------------------------------------------------
def slide_results(prs, blank):
    s = prs.slides.add_slide(blank)
    chrome(s, "Résultats WCET — Comparaison RM / EDF / CBS",
           "campagne wcet_compare · 13 services applicatifs · même charge",
           "ECU SDV Embarqué  ·  PFE 2026  ·  Mesure WCET — résultats")

    # ---- 3 KPI cards en haut ----
    kpis = [
        ("0 échéance manquée", "Aucun deadline_miss sur les 3 politiques : toutes "
         "respectent les échéances à cette charge.", CBS_C),
        ("EDF = plus de gigue", "Pics de WCET max bien plus élevés (ex. Detecteur_Pluie "
         "88 µs en RM/CBS → 7878 µs en EDF) : surcoût du démon de re-priorisation 1 ms.", EDF_C),
        ("RM ≈ CBS, stables", "WCET max proche de la moyenne : exécution déterministe. "
         "ACM_Sensors reste la tâche la plus lourde (~3,7 ms).", RM_C),
    ]
    cw = 3.03
    for i, (ti, body, accent) in enumerate(kpis):
        lx = 0.40 + i * (cw + 0.13)
        rect(s, lx, 1.26, cw, 1.30, CARD, rounded=True)
        rect(s, lx, 1.26, 0.09, 1.30, accent)  # barre d'accent gauche
        text(s, lx + 0.18, 1.31, cw - 0.28, 0.34, [[(ti, 10.5, True, NAVY, "Calibri")]])
        text(s, lx + 0.18, 1.66, cw - 0.30, 0.86, [[(body, 8.3, False, DARK, "Calibri")]],
             line_spacing=0.97)

    # ---- Graphique : hauteur calee entre les KPI et le pied, centre ----
    pic = s.shapes.add_picture(CHART, Inches(0.40), Inches(2.64), height=Inches(2.52))
    pic.left = Inches((10.0 - pic.width / 914400.0) / 2.0)
    return s

# --------------------------------------------------------------------------
# 4) Reordonner : placer les 2 nouveaux slides apres le slide 20 (1-based => index 19)
# --------------------------------------------------------------------------
def move_after(prs, after_index_0based):
    sldIdLst = prs.slides._sldIdLst
    ids = list(sldIdLst)            # ordre courant
    new_a, new_b = ids[-2], ids[-1] # les 2 derniers = nouveaux
    sldIdLst.remove(new_a); sldIdLst.remove(new_b)
    ids = list(sldIdLst)
    anchor = ids[after_index_0based]
    anchor.addnext(new_b)           # inserer B juste apres l'ancre
    anchor.addnext(new_a)           # puis A avant B  -> ordre A,B
    # resultat: anchor, A, B, ...

def main():
    build_chart()
    # Backup de l'original au 1er passage ; ensuite on repart TOUJOURS du backup
    # pour rester idempotent (re-executions sans empiler les slides).
    bak = PPTX.replace(".pptx", "_backup.pptx")
    if not os.path.exists(bak):
        shutil.copyfile(PPTX, bak)
        print("Backup ->", bak)
    else:
        shutil.copyfile(bak, PPTX)
        print("Restauré depuis le backup avant modification.")

    prs = Presentation(PPTX)
    blank = prs.slide_layouts[0]   # 'Blank Slide'
    n0 = len(prs.slides)
    slide_method(prs, blank)
    slide_results(prs, blank)
    # slide 20 (1-based) = index 19
    move_after(prs, 19)
    prs.save(PPTX)
    print("OK : %d -> %d slides. Nouveaux en positions 21 et 22 (1-based)." %
          (n0, len(prs.slides)))

if __name__ == "__main__":
    main()

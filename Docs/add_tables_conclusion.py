# -*- coding: utf-8 -*-
"""Ajoute 2 slides apres le slide de resultats-graphique :
  1) Tableau consolide des mesures WCET (min/moy/max) RM / EDF / CBS
  2) Conclusion de la comparaison
Reutilise les helpers de style de add_wcet_slides.py."""

import os, shutil
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR

import add_wcet_slides as W   # chrome / rect / text / move_after + constantes couleur

PPTX = W.PPTX
BAK2 = PPTX.replace(".pptx", "_backup_tables.pptx")

# couleurs
NAVY, CARD, DARK, WHITE = W.NAVY, W.CARD, W.DARK, W.WHITE
RM_C, EDF_C, CBS_C = W.RM_C, W.EDF_C, W.CBS_C
HDRTXT = "0A1628"
ALT    = "DCE7F4"   # ligne alternee

# Donnees extraites de Comparaison_RM_EDF_CBS.docx (min, avg, max en us)
# service, periode_ms, RM(min,avg,max), EDF(min,avg,max), CBS(min,avg,max)
ROWS = [
    ("Detecteur_Pluie", 1000, (73,74,88),     (73,405,7878),   (73,75,88)),
    ("BCM_DoorLock",    100,  (61,62,76),     (61,114,765),    (61,61,69)),
    ("BCM_Headlight",   50,   (4,18,703),     (4,89,1966),     (4,17,628)),
    ("BCM_Lighting",    100,  (10,10,41),     (4,45,807),      (10,23,666)),
    ("BCM_Indicator",   100,  (17,131,151),   (16,275,1080),   (16,143,412)),
    ("BCM_Horn",        100,  (67,69,129),    (67,103,671),    (67,67,82)),
    ("ACM_Sensors",     20,   (2239,3666,5945),(4367,6066,11894),(2462,4022,6341)),
    ("ACM_Decision",    20,   (209,223,1243), (209,302,3060),  (208,224,1485)),
    ("ACM_Actuators",   10,   (89,95,2019),   (89,133,5969),   (89,131,7664)),
    ("ACM_Safety",      50,   (62,64,124),    (62,126,1051),   (62,65,272)),
    ("SEAT_Joystick",   50,   (55,97,1493),   (55,297,8339),   (55,104,1993)),
    ("SEAT_Profiles",   100,  (8,8,9),        (8,8,22),        (8,8,23)),
    ("SEAT_VCAN_RX",    50,   (4,9,497),      (4,22,1160),     (4,36,2962)),
    ("SVC_CAN_Reader",  50,   (0,0,0),        (0,0,0),         (0,0,0)),
]

# --------------------------------------------------------------------------
def style_cell(cell, txt, size, bold, color, fill, align):
    cell.margin_left = Pt(2); cell.margin_right = Pt(2)
    cell.margin_top = Pt(0);  cell.margin_bottom = Pt(0)
    cell.vertical_anchor = MSO_ANCHOR.MIDDLE
    cell.fill.solid(); cell.fill.fore_color.rgb = RGBColor.from_string(fill)
    cell.text = txt
    p = cell.text_frame.paragraphs[0]
    p.alignment = align
    if p.runs:
        r = p.runs[0]
        r.font.size = Pt(size); r.font.bold = bold
        r.font.name = "Calibri"; r.font.color.rgb = RGBColor.from_string(color)

def slide_tables(prs, blank):
    s = prs.slides.add_slide(blank)
    W.chrome(s, "Résultats WCET — Tableau de mesures RM / EDF / CBS",
             "min / moyenne / max (µs) par service · fenêtre ≈ 5 s · U ≈ 0,50",
             "ECU SDV Embarqué  ·  PFE 2026  ·  Mesures WCET (RM/EDF/CBS)")

    ncols = 11               # Service, T, RMx3, EDFx3, CBSx3
    nrows = 2 + len(ROWS)    # 2 lignes d'en-tete
    left, top = Inches(0.31), Inches(1.30)
    width, height = Inches(9.38), Inches(3.78)
    gfx = s.shapes.add_table(nrows, ncols, left, top, width, height)
    tbl = gfx.table
    tbl.first_row = False; tbl.horz_banding = False
    tbl.first_col = False; tbl.last_row = False; tbl.last_col = False; tbl.vert_banding = False

    # largeurs de colonnes
    widths = [1.45, 0.55] + [0.82]*9
    for i, w in enumerate(widths):
        tbl.columns[i].width = Inches(w)
    # hauteurs
    tbl.rows[0].height = Inches(0.24)
    tbl.rows[1].height = Inches(0.22)
    for r in range(2, nrows):
        tbl.rows[r].height = Inches(0.225)

    # --- En-tete ligne 0 : groupes ---
    tbl.cell(0,0).merge(tbl.cell(1,0))      # Service
    tbl.cell(0,1).merge(tbl.cell(1,1))      # T (ms)
    style_cell(tbl.cell(0,0), "Service", 9, True, WHITE, NAVY, PP_ALIGN.LEFT)
    style_cell(tbl.cell(0,1), "T(ms)", 8.5, True, WHITE, NAVY, PP_ALIGN.CENTER)
    groups = [(2, "RM  (µs)", RM_C), (5, "EDF  (µs)", EDF_C), (8, "CBS  (µs)", CBS_C)]
    for c0, lab, col in groups:
        tbl.cell(0,c0).merge(tbl.cell(0,c0+2))
        style_cell(tbl.cell(0,c0), lab, 9.5, True, WHITE, col, PP_ALIGN.CENTER)

    # --- En-tete ligne 1 : min/moy/max ---
    def tint(hexcol):  # version claire de la couleur de groupe
        r = int(hexcol[0:2],16); g = int(hexcol[2:4],16); b = int(hexcol[4:6],16)
        r = int(r+(255-r)*0.72); g = int(g+(255-g)*0.72); b = int(b+(255-b)*0.72)
        return "%02X%02X%02X" % (r,g,b)
    subs = ["min","moy","max"]
    for gi,(c0,_,col) in enumerate(groups):
        for k in range(3):
            style_cell(tbl.cell(1,c0+k), subs[k], 8, True, HDRTXT, tint(col),
                       PP_ALIGN.CENTER)

    # --- Donnees ---
    for ri,(name, per, rm, edf, cbs) in enumerate(ROWS):
        r = ri + 2
        base = ALT if ri % 2 else "FFFFFF"
        zero = (name == "SVC_CAN_Reader")
        txtcol = "8A99A8" if zero else DARK
        style_cell(tbl.cell(r,0), name, 8, False, txtcol, base, PP_ALIGN.LEFT)
        style_cell(tbl.cell(r,1), str(per), 8, False, txtcol, base, PP_ALIGN.CENTER)
        for gi, vals in enumerate((rm, edf, cbs)):
            for k in range(3):
                c = 2 + gi*3 + k
                ismax = (k == 2)
                style_cell(tbl.cell(r,c), str(vals[k]), 8, ismax and not zero,
                           txtcol, base, PP_ALIGN.RIGHT)

    # note bas de tableau
    W.text(s, 0.31, 5.10, 9.4, 0.25,
           [[("Période en ms, valeurs en µs (compteur DWT).  ", 8.5, False, WHITE, "Calibri"),
             ("max = temps de réponse pire cas observé (en gras).  ", 8.5, True, WHITE, "Calibri"),
             ("0 deadline ratée sur les 3 politiques.", 8.5, False, "B7E3C6", "Calibri")]],
           align=PP_ALIGN.CENTER)
    return s

# --------------------------------------------------------------------------
def policy_card(s, l, t, w, h, title, accent, verdict, body):
    W.rect(s, l, t, w, h, CARD, rounded=True)
    W.rect(s, l, t, w, 0.42, accent, rounded=True)
    W.text(s, l+0.14, t+0.03, w-0.28, 0.38, [[(title, 12, True, WHITE, "Calibri")]],
           anchor=MSO_ANCHOR.MIDDLE)
    W.text(s, l+0.16, t+0.50, w-0.30, 0.32, [[(verdict, 10.5, True, accent, "Calibri")]])
    W.text(s, l+0.16, t+0.86, w-0.32, h-1.0, [[(body, 9.2, False, DARK, "Calibri")]],
           line_spacing=1.02)

def slide_conclusion(prs, blank):
    s = prs.slides.add_slide(blank)
    W.chrome(s, "Conclusion — Comparaison RM / EDF / CBS",
             "charge nominale · U ≈ 0,50 (borne RM ≈ 0,71) · 14 tâches · STM32F407",
             "ECU SDV Embarqué  ·  PFE 2026  ·  Conclusion comparaison")

    # bandeau verdict
    W.rect(s, 0.40, 1.24, 9.20, 0.66, "153A66", rounded=True)
    W.text(s, 0.58, 1.27, 8.9, 0.60,
           [[("✓  À charge nominale, les trois ordonnanceurs sont ordonnançables et "
              "respectent TOUTES les échéances — 0 deadline ratée. ", 11, True, WHITE, "Calibri"),
             ("La différence se joue sur le surcoût d'ordonnancement.", 11, False, "BFE3F2", "Calibri")]],
           anchor=MSO_ANCHOR.MIDDLE, line_spacing=0.98)

    # 3 cartes politiques
    cw, ch, ct = 2.98, 1.92, 2.06
    policy_card(s, 0.40, ct, cw, ch, "RM — le plus efficace ici", RM_C,
                "Temps de réponse les plus courts",
                "Priorités statiques (assignées une fois) → surcoût d'ordonnancement "
                "quasi nul, aucune tâche démon périodique. Le plus rapide sur la "
                "majorité des services à cette charge.")
    policy_card(s, 3.51, ct, cw, ch, "EDF — le plus coûteux", EDF_C,
                "Forte gigue (jitter)",
                "Le démon retrie et réaffecte toutes les priorités chaque ms. "
                "Exemple marquant : Detecteur_Pluie passe de 88 µs (RM) à 7878 µs (EDF).")
    policy_card(s, 6.62, ct, cw, ch, "CBS — proche de RM", CBS_C,
                "Compromis isolation / coût",
                "Le démon se limite à décrémenter un budget en gardant les priorités "
                "fixes → moyenne proche de RM, avec l'isolation d'une tâche fautive "
                "tenue en réserve.")

    # classement surcout
    W.rect(s, 0.40, 4.12, 9.20, 0.42, CARD, rounded=True)
    W.text(s, 0.58, 4.13, 8.9, 0.40,
           [[("Surcoût d'ordonnancement :   ", 11, True, NAVY, "Calibri"),
             ("RM", 12, True, RM_C, "Calibri"),
             ("  <  ", 11, True, DARK, "Calibri"),
             ("CBS", 12, True, CBS_C, "Calibri"),
             ("  <  ", 11, True, DARK, "Calibri"),
             ("EDF", 12, True, EDF_C, "Calibri")]],
           align=PP_ALIGN.CENTER, anchor=MSO_ANCHOR.MIDDLE)

    # perspective
    W.rect(s, 0.40, 4.66, 9.20, 0.60, "1B3A2A", rounded=True)
    W.text(s, 0.58, 4.69, 8.9, 0.54,
           [[("Perspective :  ", 10.5, True, "8FE0AE", "Calibri"),
             ("les avantages théoriques d'EDF (ordonnançable jusqu'à U=1) et de CBS "
              "(isolation d'un dépassement) n'apparaissent qu'en surcharge — absente ici. "
              "Un 2ᵉ scénario [profils RM-break U≈0,85 · overload U>1 · rogue] les révélerait.",
              10, False, WHITE, "Calibri")]],
           anchor=MSO_ANCHOR.MIDDLE, line_spacing=0.97)
    return s

# --------------------------------------------------------------------------
def main():
    if not os.path.exists(BAK2):
        shutil.copyfile(PPTX, BAK2); print("Backup ->", BAK2)
    else:
        shutil.copyfile(BAK2, PPTX); print("Restauré depuis backup_tables.")

    prs = Presentation(PPTX)
    blank = prs.slide_layouts[0]
    n0 = len(prs.slides)
    slide_tables(prs, blank)
    slide_conclusion(prs, blank)
    # apres le slide resultats-graphique (index 21 = 1-based 22)
    W.move_after(prs, 21)
    prs.save(PPTX)
    print("OK : %d -> %d slides (tableau + conclusion en positions 23 et 24)." %
          (n0, len(prs.slides)))

if __name__ == "__main__":
    main()

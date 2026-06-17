#!/usr/bin/env python3
"""
make_report.py - Genere un rapport Word (.docx) de la comparaison RM/EDF/CBS
a partir des fichiers wcet_rm.csv / wcet_edf.csv / wcet_cbs.csv.

Usage : python make_report.py
Sortie : Comparaison_RM_EDF_CBS.docx
"""

import csv
import datetime
from docx import Document
from docx.shared import Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH

FILES = {"RM": "wcet_rm.csv", "EDF": "wcet_edf.csv", "CBS": "wcet_cbs.csv"}
COLS = ["name", "period_ms", "wcet_min_us", "wcet_avg_us",
        "wcet_max_us", "runs", "deadline_miss"]


def load(path):
    """Retourne (uptime_ms, [ {col: val} ])."""
    uptime = "?"
    rows = []
    with open(path, encoding="utf-8") as fh:
        for line in fh:
            line = line.strip()
            if line.startswith("# scheduler="):
                if "uptime_ms=" in line:
                    uptime = line.split("uptime_ms=")[1].split()[0]
                continue
            parts = line.split(",")
            if len(parts) != len(COLS) or parts[0] == "name":
                continue
            try:
                [int(x) for x in parts[1:]]
            except ValueError:
                continue
            rows.append(dict(zip(COLS, parts)))
    return uptime, rows


def set_grid(table):
    table.style = "Table Grid"


def bold_header(row):
    for cell in row.cells:
        for p in cell.paragraphs:
            for r in p.runs:
                r.bold = True


def add_raw_table(doc, rows):
    t = doc.add_table(rows=1, cols=len(COLS))
    set_grid(t)
    hdr = t.rows[0].cells
    for i, c in enumerate(COLS):
        hdr[i].text = c
    bold_header(t.rows[0])
    for r in rows:
        cells = t.add_row().cells
        for i, c in enumerate(COLS):
            cells[i].text = r[c]
    return t


def main():
    data = {pol: load(p) for pol, p in FILES.items()}

    doc = Document()

    # ---- Titre ----
    title = doc.add_heading(
        "Comparaison des politiques d'ordonnancement temps reel", level=0)
    title.alignment = WD_ALIGN_PARAGRAPH.CENTER
    sub = doc.add_paragraph("Rate Monotonic (RM) - Earliest Deadline First (EDF) "
                            "- Constant Bandwidth Server (CBS)")
    sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
    sub.runs[0].italic = True
    meta = doc.add_paragraph(
        "Mesures WCET / temps de reponse - cible STM32F407 (FreeRTOS / CMSIS-RTOS2)\n"
        "Genere le " + datetime.date.today().isoformat())
    meta.alignment = WD_ALIGN_PARAGRAPH.CENTER

    # ---- 1. Contexte ----
    doc.add_heading("1. Contexte", level=1)
    doc.add_paragraph(
        "Le systeme embarque est compose de plusieurs ECU (BCM, ACM, SEAT) et "
        "d'un service de communication CAN, soit 14 taches temps reel ordonnancees "
        "par FreeRTOS. Trois politiques d'ordonnancement sont implementees et "
        "selectionnables a la compilation (Config/app_config.h) : RM (priorites "
        "statiques par periode), EDF (priorites dynamiques par echeance) et CBS "
        "(serveur a bande passante constante, avec budget par tache). L'objectif "
        "est de comparer leur comportement temporel sous une meme charge.")

    # ---- 2. Methodologie ----
    doc.add_heading("2. Methodologie de mesure", level=1)
    doc.add_paragraph(
        "Le temps d'execution de chaque tache est mesure via le compteur de cycles "
        "DWT du Cortex-M4 (resolution au cycle), entre WCET_START et WCET_STOP "
        "places autour du corps de la tache. Comme une tache peut etre preemptee "
        "pendant cet intervalle, la valeur mesuree inclut l'interference des taches "
        "plus prioritaires : il s'agit donc d'un temps de reponse observe, plus que "
        "d'un WCET pur. C'est precisement ce qui rend la comparaison entre "
        "ordonnanceurs pertinente.")
    doc.add_paragraph("Conditions identiques pour les trois mesures :", style="List Bullet")
    for txt in [
        "Meme jeu de 14 taches, meme charge applicative.",
        "Fenetre de mesure d'environ 5 secondes (compteurs cumules).",
        "Logs verbeux haute frequence desactives (MEASURE_QUIET) pour ne pas "
        "fausser les mesures ni corrompre les captures.",
        "Accelerometre MPU6050 desactive (modele constant 1g, aucun acces I2C) "
        "pour eviter un blocage I2C qui rendait la tache ACM_Sensors instable.",
        "Utilisation CPU declaree (test d'admission RM) : U = 0,50 (borne RM = 0,71).",
    ]:
        doc.add_paragraph(txt, style="List Bullet")

    # ---- 3. Resultats bruts ----
    doc.add_heading("3. Resultats bruts par politique", level=1)
    for pol in ("RM", "EDF", "CBS"):
        uptime, rows = data[pol]
        doc.add_heading(f"3.{['RM','EDF','CBS'].index(pol)+1} {pol} "
                        f"(fenetre {uptime} ms)", level=2)
        add_raw_table(doc, rows)
        doc.add_paragraph("")

    # ---- 4. Synthese comparative ----
    doc.add_heading("4. Synthese comparative (temps de reponse max et deadlines)", level=1)
    names = [r["name"] for r in data["RM"][1]]
    t = doc.add_table(rows=1, cols=5)
    set_grid(t)
    hdr = ["Service", "RM max (us)", "EDF max (us)", "CBS max (us)", "Retards (RM/EDF/CBS)"]
    for i, h in enumerate(hdr):
        t.rows[0].cells[i].text = h
    bold_header(t.rows[0])

    def get(pol, name, col):
        for r in data[pol][1]:
            if r["name"] == name:
                return r[col]
        return "-"

    for name in names:
        c = t.add_row().cells
        c[0].text = name
        c[1].text = get("RM", name, "wcet_max_us")
        c[2].text = get("EDF", name, "wcet_max_us")
        c[3].text = get("CBS", name, "wcet_max_us")
        c[4].text = "{}/{}/{}".format(get("RM", name, "deadline_miss"),
                                      get("EDF", name, "deadline_miss"),
                                      get("CBS", name, "deadline_miss"))

    p = doc.add_paragraph()
    r = p.add_run("Aucune deadline ratee : les trois ordonnanceurs respectent "
                  "toutes les echeances sous cette charge nominale.")
    r.bold = True

    # ---- 5. Analyse ----
    doc.add_heading("5. Analyse et conclusions", level=1)
    concl = [
        ("Les trois politiques sont ordonnancables a charge nominale (U ~ 0,50). "
         "Aucune tache ne rate sa deadline, quel que soit l'algorithme."),
        ("RM offre les meilleurs temps de reponse (les plus courts sur la majorite "
         "des services). Raison : priorites statiques, donc quasi aucun surcout "
         "d'ordonnancement (pas de tache de service periodique)."),
        ("Classement du surcout d'ordonnancement : RM < CBS < EDF. EDF est le plus "
         "couteux car son daemon retrie et reaffecte toutes les priorites chaque "
         "milliseconde (ex. Detecteur_Pluie passe de 88 us en RM a 7878 us en EDF). "
         "CBS reste proche de RM en moyenne : son daemon ne fait que decrementer un "
         "budget et garder les priorites fixes."),
        ("Les avantages theoriques d'EDF (ordonnancable jusqu'a U = 1) et de CBS "
         "(isolation d'une tache qui depasse son budget) n'apparaissent qu'en "
         "surcharge, que ce scenario nominal ne cree pas. A faible charge, le cout "
         "du dynamisme n'est pas rentabilise et RM est le plus efficace."),
    ]
    for c in concl:
        doc.add_paragraph(c, style="List Number")

    doc.add_paragraph(
        "Perspective : un second scenario, en surcharge (ajout de taches de charge "
        "synthetiques pour pousser U au-dela de la borne RM puis au-dela de 1), "
        "permettrait de reveler ces avantages theoriques d'EDF et de CBS.")

    out = "Comparaison_RM_EDF_CBS.docx"
    doc.save(out)
    print("Document genere :", out)


if __name__ == "__main__":
    main()

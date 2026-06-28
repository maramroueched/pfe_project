# -*- coding: utf-8 -*-
"""Genere un document Word comparant les schedulers RM / EDF / CBS,
avec des diagrammes de Gantt. Ancre dans l'implementation du projet
(Scheduler/Src/{rm,edf,cbs}_scheduler.c)."""

import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Patch

from docx import Document
from docx.shared import Pt, Inches, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "_sched_img")
os.makedirs(IMG, exist_ok=True)

# Palette
C1, C2, C3 = "#2E86C1", "#28B463", "#E67E22"
GREY = "#AAB7B8"

# --------------------------------------------------------------------------
# Helpers de dessin
# --------------------------------------------------------------------------
def _base_ax(ax, tmax, rows):
    ax.set_xlim(0, tmax)
    ax.set_ylim(0, len(rows))
    ax.set_xticks(range(0, tmax + 1))
    ax.set_yticks([i + 0.5 for i in range(len(rows))])
    ax.set_yticklabels(reversed(rows), fontsize=10)
    ax.set_xlabel("temps (ticks de 1 ms)", fontsize=10)
    ax.grid(axis="x", linestyle=":", color=GREY, alpha=0.6)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)

def _block(ax, row_idx, nrows, start, dur, color, label=None, hatch=None):
    y = (nrows - 1 - row_idx) + 0.15
    ax.barh(y, dur, left=start, height=0.7, align="edge",
            color=color, edgecolor="black", linewidth=0.7, hatch=hatch)
    if label:
        ax.text(start + dur / 2.0, y + 0.35, label, ha="center", va="center",
                fontsize=8, color="white", fontweight="bold")

def _release(ax, row_idx, nrows, t, color):
    """Fleche montante = arrivee du job (release)."""
    y = (nrows - 1 - row_idx)
    ax.annotate("", xy=(t, y + 0.95), xytext=(t, y + 0.1),
                arrowprops=dict(arrowstyle="-|>", color=color, lw=1.4))

def _deadline(ax, row_idx, nrows, t, color):
    """Fleche descendante = echeance (deadline)."""
    y = (nrows - 1 - row_idx)
    ax.annotate("", xy=(t, y + 0.1), xytext=(t, y + 0.95),
                arrowprops=dict(arrowstyle="-|>", color=color, lw=1.4, ls="-"))

# --------------------------------------------------------------------------
# 1) RM : priorites fixes selon la periode
# --------------------------------------------------------------------------
def fig_rm():
    rows = ["tau1  (C=1, T=4)\nprio HAUTE", "tau2  (C=2, T=6)\nprio basse"]
    n = len(rows)
    tmax = 12
    fig, ax = plt.subplots(figsize=(9, 2.8))
    _base_ax(ax, tmax, rows)

    # tau1 (idx0) periode 4 : execute 0-1, 4-5, 8-9
    for s in (0, 4, 8):
        _block(ax, 0, n, s, 1, C1, "1")
        _release(ax, 0, n, s, C1)
    # tau2 (idx1) periode 6 : preempte par tau1
    # 0: tau1 prend 0-1, tau2 1-3 ; release 0,6
    _release(ax, 1, n, 0, C2)
    _block(ax, 1, n, 1, 2, C2, "2")
    _release(ax, 1, n, 6, C2)
    # a t=6 tau2 demarre, tau1 arrive a 8 -> preemption
    _block(ax, 1, n, 6, 2, C2, "2")

    ax.set_title("Rate Monotonic — priorite fixe : periode courte = priorite haute",
                 fontsize=11, fontweight="bold")
    ax.text(3.0, -0.9, "tau1 preempte toujours tau2 (priorite figee a l'admission)",
            fontsize=8.5, color="#555")
    fig.tight_layout()
    p = os.path.join(IMG, "rm.png")
    fig.savefig(p, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return p

# --------------------------------------------------------------------------
# 2) EDF : priorite dynamique selon l'echeance absolue la plus proche
# --------------------------------------------------------------------------
def fig_edf():
    rows = ["tau1  (C=2, T=5)", "tau2  (C=4, T=7)"]
    n = len(rows)
    tmax = 14
    fig, ax = plt.subplots(figsize=(9, 2.8))
    _base_ax(ax, tmax, rows)

    # Releases / deadlines
    for s in (0, 5, 10):
        _release(ax, 0, n, s, C1)
        _deadline(ax, 0, n, s + 5, C1)
    for s in (0, 7):
        _release(ax, 1, n, s, C2)
        _deadline(ax, 1, n, s + 7, C2)

    # Sequence EDF (cf. texte) :
    # 0-2 tau1 (d=5 < d=7)
    _block(ax, 0, n, 0, 2, C1, "2")
    # 2-6 tau2 (d=7)
    _block(ax, 1, n, 2, 4, C2, "4")
    # 6-8 tau1 (release a 5, d=10 < tau2 futur d=14)
    _block(ax, 0, n, 6, 2, C1, "2")
    # 8-12 tau2 (release a 7, d=14)
    _block(ax, 1, n, 8, 4, C2, "4")
    # 12-14 tau1 (release a 10, d=15)
    _block(ax, 0, n, 12, 2, C1, "2")

    ax.set_title("Earliest Deadline First — priorite dynamique : echeance la plus proche d'abord",
                 fontsize=11, fontweight="bold")
    ax.text(0.2, -0.95,
            "Fleche ^ = arrivee   |   Fleche v = echeance.  A chaque instant, le job dont la "
            "fleche v est la plus proche s'execute.",
            fontsize=8.5, color="#555")
    fig.tight_layout()
    p = os.path.join(IMG, "edf.png")
    fig.savefig(p, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return p

# --------------------------------------------------------------------------
# 3) CBS : isolation temporelle par budget + throttling
# --------------------------------------------------------------------------
def fig_cbs():
    rows = ["Serveur A\n(Q=2, P=4) sain",
            "Serveur B\n(Q=2, P=6) en surcharge",
            "Budget q de B"]
    n = len(rows)
    tmax = 12
    fig, ax = plt.subplots(figsize=(9, 3.6))
    _base_ax(ax, tmax, rows)

    # A : bien dimensionne, 2 ticks / periode 4
    for s in (0, 4, 8):
        _release(ax, 0, n, s, C2)
        _block(ax, 0, n, s, 2, C2, "2")

    # B : veut 4 ticks mais Q=2 -> consomme 2, puis THROTTLE jusqu'au reapprovisionnement
    _release(ax, 1, n, 0, C3)
    _block(ax, 1, n, 2, 2, C3, "2")            # s'execute apres A
    _block(ax, 1, n, 4, 2, "#F1948A", "STOP", hatch="////")  # throttle (prio idle)
    # reapprovisionnement a la deadline du serveur (P=6)
    _release(ax, 1, n, 6, C3)
    _block(ax, 1, n, 6, 2, C3, "2")
    _block(ax, 1, n, 8, 2, "#F1948A", "STOP", hatch="////")

    # Courbe du budget q de B (ligne en dents de scie sur la 3e ligne)
    base = (n - 1 - 2)  # idx 2
    xs = [0, 2, 3, 4, 6, 6, 7, 8, 10, 12]
    qs = [2, 2, 1, 0, 0, 2, 1, 0, 0, 0]
    ys = [base + 0.15 + 0.7 * (q / 2.0) for q in qs]
    ax.step(xs, ys, where="post", color="#922B21", lw=1.8)
    ax.axhline(base + 0.15, color=GREY, lw=0.8, ls=":")
    ax.text(0.1, base + 0.9, "q max = Q", fontsize=8, color="#922B21")

    ax.set_title("Constant Bandwidth Server — chaque tache a un budget Q par periode P",
                 fontsize=11, fontweight="bold")
    ax.text(0.2, -0.95,
            "Quand le budget de B est epuise, B est rabaisse a la priorite Idle (zone hachuree) : "
            "A reste protege. B repart au reapprovisionnement.",
            fontsize=8.5, color="#555")

    legend = [Patch(facecolor=C2, label="execution A"),
              Patch(facecolor=C3, label="execution B"),
              Patch(facecolor="#F1948A", hatch="////", label="B throttle (budget epuise)")]
    ax.legend(handles=legend, loc="upper right", fontsize=8, ncol=1)
    fig.tight_layout()
    p = os.path.join(IMG, "cbs.png")
    fig.savefig(p, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return p

# --------------------------------------------------------------------------
# Document Word
# --------------------------------------------------------------------------
def add_heading(doc, text, level):
    h = doc.add_heading(text, level=level)
    return h

def add_para(doc, text, bold=False, italic=False, size=11):
    p = doc.add_paragraph()
    r = p.add_run(text)
    r.bold = bold
    r.italic = italic
    r.font.size = Pt(size)
    return p

def add_bullets(doc, items):
    for it in items:
        p = doc.add_paragraph(style="List Bullet")
        if isinstance(it, tuple):
            r = p.add_run(it[0]); r.bold = True
            p.add_run(it[1])
        else:
            p.add_run(it)

def add_code(doc, text):
    p = doc.add_paragraph()
    r = p.add_run(text)
    r.font.name = "Consolas"
    r.font.size = Pt(9)
    r.font.color.rgb = RGBColor(0x21, 0x21, 0x21)
    pf = p.paragraph_format
    pf.left_indent = Inches(0.3)
    pf.space_before = Pt(2)
    pf.space_after = Pt(6)
    return p

def build():
    rm_png = fig_rm()
    edf_png = fig_edf()
    cbs_png = fig_cbs()

    doc = Document()
    # Style de base
    style = doc.styles["Normal"]
    style.font.name = "Calibri"
    style.font.size = Pt(11)

    # ---- Page de titre ----
    t = doc.add_paragraph()
    t.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = t.add_run("Ordonnancement temps reel embarque\nRM vs EDF vs CBS")
    r.bold = True
    r.font.size = Pt(24)
    sub = doc.add_paragraph()
    sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
    rs = sub.add_run("Comparaison des trois politiques d'ordonnancement "
                     "implementees dans le projet (FreeRTOS / STM32F407)")
    rs.italic = True
    rs.font.size = Pt(12)
    rs.font.color.rgb = RGBColor(0x55, 0x55, 0x55)
    doc.add_paragraph()

    # ---- Introduction ----
    add_heading(doc, "1. Introduction", 1)
    add_para(doc,
        "Un ordonnanceur (scheduler) temps reel decide quelle tache obtient le "
        "processeur a chaque instant. L'objectif est de garantir que chaque tache "
        "periodique termine son traitement avant son echeance (deadline). Ce "
        "document compare trois politiques implementees dans le projet :")
    add_bullets(doc, [
        ("RM (Rate Monotonic) — ", "priorites FIXES, calculees une seule fois selon la periode."),
        ("EDF (Earliest Deadline First) — ", "priorites DYNAMIQUES, recalculees selon l'echeance la plus proche."),
        ("CBS (Constant Bandwidth Server) — ", "isolation temporelle : chaque tache recoit un budget de CPU borne."),
    ])
    add_para(doc,
        "Dans le projet, la politique est selectionnee a la compilation et toutes "
        "partagent la meme API (Scheduler_RegisterTask / Scheduler_Start), le "
        "scheduler natif de FreeRTOS servant de moteur de base par manipulation "
        "des priorites.", italic=True, size=10)

    # ---- RM ----
    add_heading(doc, "2. Rate Monotonic (RM)", 1)
    add_para(doc, "Principe", bold=True)
    add_para(doc,
        "RM affecte une priorite FIXE a chaque tache : plus la periode est courte, "
        "plus la priorite est elevee. Cette priorite ne change jamais en cours "
        "d'execution. C'est l'ordonnancement a priorite fixe optimal pour des taches "
        "periodiques a echeance egale a la periode.")
    add_para(doc, "Test d'admission (Liu & Layland)", bold=True)
    add_para(doc,
        "Avant le demarrage, on verifie que l'utilisation totale du CPU reste sous "
        "une borne. Si U depasse la borne, l'ensemble est rejete :")
    add_code(doc,
        "U = somme( Ci / Ti )   <=   n * ( 2^(1/n) - 1 )\n"
        "(borne ~= 0.69 quand n est grand)")
    add_para(doc, "Dans le projet (rm_scheduler.c) :", bold=True)
    add_bullets(doc, [
        "rm_start() calcule U = somme(wcet_us/1e6 / (period_ms/1000)).",
        "Si U > borne -> Fault_Report(FAULT_SCHEDULER_ADMISSION_FAIL, FATAL) : l'ensemble est refuse.",
        "Sinon les taches sont triees par periode (qsort) et la plus courte periode recoit la priorite FreeRTOS la plus haute (RM_BASE_PRIO + n-1-i).",
    ])
    doc.add_picture(rm_png, width=Inches(6.3))
    cap = doc.add_paragraph(); cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cr = cap.add_run("Figure 1 — RM : tau1 (periode courte) preempte systematiquement tau2."); cr.italic = True; cr.font.size = Pt(9)
    add_para(doc, "Avantages / limites", bold=True)
    add_bullets(doc, [
        ("+ ", "Simple, deterministe, faible cout a l'execution (priorites figees)."),
        ("+ ", "Analyse hors-ligne, comportement previsible -> ideal pour le critique/certifiable."),
        ("- ", "Sous-utilise le CPU (borne < 100 %)."),
        ("- ", "Une tache longue mais peu prioritaire peut rater son echeance meme si U < 1."),
    ])

    # ---- EDF ----
    add_heading(doc, "3. Earliest Deadline First (EDF)", 1)
    add_para(doc, "Principe", bold=True)
    add_para(doc,
        "EDF est un ordonnancement a priorite DYNAMIQUE : a chaque instant, la tache "
        "dont l'echeance absolue est la plus proche recoit la priorite la plus haute. "
        "Les priorites sont donc recalculees en continu. EDF est optimal sur "
        "monoprocesseur : si un ensemble est ordonnancable, il l'est avec un test "
        "simple U <= 1 (100 % du CPU exploitable).")
    add_para(doc, "Dans le projet (edf_scheduler.c) :", bold=True)
    add_bullets(doc, [
        "Chaque tache memorise next_release_tick (echeance absolue courante).",
        "Une tache demon (Sched_Daemon) appelle edf_periodic_update() toutes les 1 ms.",
        "compare_edf() trie les taches par temps restant avant echeance (next_release_tick - now).",
        "La plus proche echeance recoit prio = tskIDLE_PRIORITY + 10 + (n - i) ; les priorites FreeRTOS sont reaffectees dynamiquement (vTaskPrioritySet).",
    ])
    doc.add_picture(edf_png, width=Inches(6.3))
    cap = doc.add_paragraph(); cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cr = cap.add_run("Figure 2 — EDF : l'ordre d'execution suit l'echeance la plus proche, pas la periode."); cr.italic = True; cr.font.size = Pt(9)
    add_para(doc, "Avantages / limites", bold=True)
    add_bullets(doc, [
        ("+ ", "Exploite jusqu'a 100 % du CPU (test U <= 1)."),
        ("+ ", "Optimal sur monoprocesseur ; accepte plus d'ensembles que RM."),
        ("- ", "Surcout a l'execution (recalcul/tri periodique des priorites)."),
        ("- ", "En surcharge (U > 1), effet domino : une tache fautive peut faire rater les echeances des autres."),
    ])

    # ---- CBS ----
    add_heading(doc, "4. Constant Bandwidth Server (CBS)", 1)
    add_para(doc, "Principe", bold=True)
    add_para(doc,
        "CBS apporte l'ISOLATION TEMPORELLE. Chaque tache est encapsulee dans un "
        "'serveur' caracterise par un budget Q et une periode P : la tache ne peut "
        "consommer plus de Q unites de CPU par periode P. Si elle depasse, elle est "
        "'throttlee' (bridee) jusqu'au reapprovisionnement de son budget. Ainsi une "
        "tache qui deborde (overrun) ne peut pas voler le temps des autres. CBS se "
        "construit typiquement au-dessus d'EDF.")
    add_para(doc, "Dans le projet (cbs_scheduler.c) :", bold=True)
    add_bullets(doc, [
        "Chaque serveur a Q (budget en ticks, derive du WCET), P (periode), q (budget courant) et d (echeance).",
        "Le tick hook (vApplicationTickHook) memorise la tache reellement active a chaque SysTick (cbs_note_running).",
        "cbs_periodic_update() decremente q de la tache active ; si q <= 0 -> throttled = 1 et priorite abaissee a tskIDLE_PRIORITY.",
        "A l'echeance (now >= d), le budget est reapprovisionne (q = Q), d += P, et la priorite normale est restauree.",
    ])
    doc.add_picture(cbs_png, width=Inches(6.3))
    cap = doc.add_paragraph(); cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    cr = cap.add_run("Figure 3 — CBS : B depasse son budget et est bride ; A reste protege (isolation)."); cr.italic = True; cr.font.size = Pt(9)
    add_para(doc, "Avantages / limites", bold=True)
    add_bullets(doc, [
        ("+ ", "Isolation : un overrun reste confine a son serveur, les autres taches sont protegees."),
        ("+ ", "Permet de melanger taches critiques (dimensionnees) et taches non fiables/aperiodiques."),
        ("- ", "Plus complexe : gestion de budget, deadlines, reapprovisionnement a chaque tick."),
        ("- ", "Necessite un bon dimensionnement de Q ; un Q trop faible bride une tache pourtant correcte."),
    ])

    # ---- Tableau comparatif ----
    add_heading(doc, "5. Tableau comparatif", 1)
    headers = ["Critere", "RM", "EDF", "CBS"]
    data = [
        ["Type de priorite", "Fixe (statique)", "Dynamique (echeance)", "Dynamique + budget"],
        ["Critere de choix", "Periode la plus courte", "Echeance la plus proche", "Echeance + budget Q dispo"],
        ["Test d'admission", "U <= n(2^(1/n)-1)", "U <= 1", "Somme Qi/Pi <= 1"],
        ["Utilisation CPU max", "~69 % (asympt.)", "100 %", "100 % (borne par budgets)"],
        ["Cout execution", "Tres faible", "Moyen (tri/MAJ)", "Eleve (budget par tick)"],
        ["Isolation temporelle", "Non", "Non", "Oui (throttling)"],
        ["Comport. en surcharge", "Taches basses ratent", "Effet domino possible", "Faute confinee au serveur"],
        ["Fichier projet", "rm_scheduler.c", "edf_scheduler.c", "cbs_scheduler.c"],
    ]
    table = doc.add_table(rows=1, cols=4)
    table.style = "Light Grid Accent 1"
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    hdr = table.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = ""
        run = hdr[i].paragraphs[0].add_run(h)
        run.bold = True
        run.font.size = Pt(10)
    for row in data:
        cells = table.add_row().cells
        for i, val in enumerate(row):
            cells[i].text = ""
            run = cells[i].paragraphs[0].add_run(val)
            run.font.size = Pt(9)
            if i == 0:
                run.bold = True

    # ---- Conclusion ----
    add_heading(doc, "6. Synthese / quand choisir quoi", 1)
    add_bullets(doc, [
        ("RM : ", "systemes critiques simples ou la previsibilite et l'analyse hors-ligne priment sur l'efficacite CPU."),
        ("EDF : ", "quand on veut maximiser l'utilisation du CPU et accepter plus de taches, charge bien maitrisee."),
        ("CBS : ", "quand on doit faire cohabiter des taches critiques et des taches a temps d'execution incertain (aperiodiques, tierces) sans qu'un debordement ne contamine le reste."),
    ])
    add_para(doc,
        "Dans ce projet, les trois sont interchangeables a la compilation, ce qui "
        "permet de mesurer et comparer leur WCET par service sur la meme cible "
        "(campagne wcet_compare).", italic=True, size=10)

    out = os.path.join(HERE, "Schedulers_RM_EDF_CBS.docx")
    doc.save(out)
    print("OK ->", out)

if __name__ == "__main__":
    build()

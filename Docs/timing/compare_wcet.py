#!/usr/bin/env python3
"""
compare_wcet.py — Compare les métriques WCET des services entre RM / EDF / CBS.

Entrée  : les captures série produites par Metrics_DumpCSV() (une par politique).
          Chaque capture contient un ou plusieurs blocs CSV de la forme :

              # scheduler=RM uptime_ms=60000
              name,period_ms,wcet_min_us,wcet_avg_us,wcet_max_us,runs,deadline_miss
              Detecteur_Pluie,1000,12,15,40,60,0
              ...

          Le script prend, pour chaque politique, le DERNIER bloc (le plus
          complet, métriques cumulées). La politique est lue dans la ligne
          « # scheduler=... » ; à défaut, déduite du nom de fichier.

Usage   :
    python compare_wcet.py wcet_rm.csv wcet_edf.csv wcet_cbs.csv
    python compare_wcet.py captures/*.log        # n'importe quels fichiers texte

Sortie  : un tableau comparatif à l'écran + un fichier wcet_compare.csv.
"""

import sys
import os
import glob

POLICIES = ("RM", "EDF", "CBS")
HEADER = "name,period_ms,wcet_min_us,wcet_avg_us,wcet_max_us,runs,deadline_miss"
FIELDS = HEADER.split(",")


def policy_from_name(path):
    stem = os.path.basename(path).lower()
    for p in POLICIES:
        if p.lower() in stem:
            return p
    return None


def parse_file(path):
    """Retourne {policy: {task: {field: int/str}}} en gardant le dernier bloc."""
    result = {}
    current_policy = policy_from_name(path)
    with open(path, "r", errors="ignore") as fh:
        for raw in fh:
            line = raw.strip().lstrip("﻿")
            if line.startswith("# scheduler="):
                # ex: "# scheduler=RM uptime_ms=60000"
                token = line.split("scheduler=", 1)[1].split()[0].upper()
                current_policy = token
                continue
            parts = line.split(",")
            if len(parts) != len(FIELDS):
                continue
            if parts[0] == "name":          # ligne d'en-tête
                continue
            # ligne de données : champs 1..6 doivent être des entiers
            try:
                nums = [int(x) for x in parts[1:]]
            except ValueError:
                continue
            pol = current_policy or "?"
            row = dict(zip(FIELDS[1:], nums))
            row["name"] = parts[0]
            # overwrite → la dernière occurrence (dernier bloc) gagne
            result.setdefault(pol, {})[parts[0]] = row
    return result


def main(argv):
    files = []
    for a in argv:
        files.extend(glob.glob(a) or [a])
    if not files:
        print(__doc__)
        return 1

    data = {}          # policy -> {task -> row}
    for f in files:
        for pol, tasks in parse_file(f).items():
            data.setdefault(pol, {}).update(tasks)

    present = [p for p in POLICIES if p in data] + \
              [p for p in data if p not in POLICIES]
    if not present:
        print("Aucun bloc CSV reconnu. Vérifie le format des captures.")
        return 1

    # union ordonnée des tâches (ordre de première apparition)
    tasks = []
    for p in present:
        for t in data[p]:
            if t not in tasks:
                tasks.append(t)

    # ---- tableau écran : wcet_max + deadline_miss par politique ----
    wcol = max(len("service"), max(len(t) for t in tasks)) + 2
    head = "service".ljust(wcol)
    for p in present:
        head += f"| {p} wcet_max  dl "
    print(head)
    print("-" * len(head))
    for t in tasks:
        line = t.ljust(wcol)
        for p in present:
            r = data[p].get(t)
            if r:
                line += f"| {r['wcet_max_us']:>9} {r['deadline_miss']:>4} "
            else:
                line += "|     -       -  "
        print(line)

    # "meilleure" politique par tâche : moins de deadline miss, puis wcet_max min
    print("\nMeilleure politique par service (min deadline_miss, puis min wcet_max) :")
    for t in tasks:
        cand = [(data[p][t]["deadline_miss"], data[p][t]["wcet_max_us"], p)
                for p in present if t in data[p]]
        if cand:
            best = min(cand)
            print(f"  {t.ljust(wcol)} -> {best[2]}  "
                  f"(dl={best[0]}, wcet_max={best[1]} us)")

    # ---- export CSV fusionné ----
    out = "wcet_compare.csv"
    cols = ["service"]
    for p in present:
        cols += [f"{p}_wcet_min_us", f"{p}_wcet_avg_us",
                 f"{p}_wcet_max_us", f"{p}_deadline_miss"]
    with open(out, "w") as fh:
        fh.write(",".join(cols) + "\n")
        for t in tasks:
            cells = [t]
            for p in present:
                r = data[p].get(t)
                if r:
                    cells += [str(r["wcet_min_us"]), str(r["wcet_avg_us"]),
                              str(r["wcet_max_us"]), str(r["deadline_miss"])]
                else:
                    cells += ["", "", "", ""]
            fh.write(",".join(cells) + "\n")
    print(f"\nCSV fusionné écrit : {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

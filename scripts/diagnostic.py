# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les lecteurs sur les questions seules et rapprocher les deux mesures."""
import argparse
from collections import Counter
import json
from pathlib import Path
import subprocess
import sys

from cahier import charger, lectures

RAPPORT = Path("docs/diagnostic.tsv")
FAMILLES = dict(A="chronologie", B="bilan", C="comparaison", D="cadence",
                E="inversion", F="partage", G="groupes", M="moyenne",
                P="pourcentage", R="arrondi", U="conversion", V="prix", X="progression")
ENTETE = ("# Author : Dmytro Shytyi , date 21:12:2026\n"
          "# id\tstatut\tfamilles\técole\tprose\tétape\tgrandeurs\tétapes du registre\t"
          "arrêt du registre\toctet\tindices\tcalcul annoté\topérations requises\tréserve\n")


def journal(chemin, n):
    lignes = [json.loads(x) for x in chemin.read_text(encoding="utf-8").splitlines()]
    if len(lignes) != n or any(r["id"] != i or r["statut"] not in
                               {"exact", "refus", "texte", "erreur", "variable"}
                               or (r["statut"] == "exact") != (r["obtenu"] == r["attendu"])
                               for i, r in enumerate(lignes, 1)):
        raise ValueError(f"{chemin} contient une ligne incohérente ou hors ordre.")
    return lignes


def familles(n):
    resultat = {}
    for ligne in RAPPORT.read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        i, _, codes, *_ = ligne.split("\t")
        if (not 1 <= int(i) <= n or i in resultat or not 1 <= len(codes) <= 2
                or any(c not in FAMILLES for c in codes)):
            raise ValueError(f"Vérifier la famille du cas {i}.")
        resultat[i] = codes
    return resultat


def rapport(sonde, lignes, bilan):
    classes = familles(len(lignes))
    notes = lectures()
    texte = "".join(l[1] + "\n" for l in lignes)
    traces = subprocess.run([sonde], input=texte, encoding="utf-8", stdout=subprocess.PIPE,
                            check=True, timeout=120).stdout.splitlines()
    compte = Counter()
    print(ENTETE, end="")
    for ligne, r, trace in zip(lignes, bilan, traces, strict=True):
        i, question, formule, operation = ligne[:4]
        champs = trace.split("\t")
        if len(champs) != 7 or not 0 <= int(champs[-1]) <= len(question.encode()):
            raise ValueError(f"Trace incorrecte pour le cas {i}.")
        if r["statut"] == "exact":
            continue
        codes = classes.get(i, "?")
        compte[FAMILLES.get(codes[0], "à examiner")] += 1
        print(i, r["statut"], codes, *champs, ", ".join(r["indices"]) or "-", formule,
              operation, notes[i][2] if i in notes else "-", sep="\t")
    print(dict(compte.most_common()), file=sys.stderr)


def comparer(avant, apres):
    gains, pertes, erreurs = [], [], []
    for a, b in zip(avant, apres, strict=True):
        if a["attendu"] != b["attendu"]:
            raise ValueError(f"Référence modifiée pour le cas {a['id']}.")
        if a["statut"] != "exact" and b["statut"] == "exact":
            gains.append(b["id"])
        if a["statut"] == "exact" and b["statut"] != "exact":
            pertes.append(b["id"])
        if b["statut"] == "erreur" and (a["statut"] != "erreur" or a["obtenu"] != b["obtenu"]):
            erreurs.append(b["id"])
    print("Gains", len(gains), gains, "Pertes", pertes, "Nouvelles erreurs", erreurs,
          file=sys.stderr)
    return bool(pertes or erreurs)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("mesure", type=Path)
    p.add_argument("--avant", type=Path)
    p.add_argument("--sonde", type=Path, default=Path("build/diagnostic-lecteurs"))
    args = p.parse_args()
    cas = charger()
    mesure = journal(args.mesure, len(cas))
    rapport(args.sonde, cas, mesure)
    if args.avant:
        sys.exit(comparer(journal(args.avant, len(cas)), mesure))

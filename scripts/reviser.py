# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer une édition distincte du lot ukrainien sans modifier les références."""
from collections import Counter
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory

from cahier import charger

DOSSIER = Path("build/corpus-uk")
SOURCE = DOSSIER / "gsm8k.jsonl"
EDITION = DOSSIER / "revise.jsonl"
TABLE = Path("exemples/revisions.tsv")
NATURES = {"hypothèse": 26, "modification": 20, "donnée du corrigé": 2}


def revisions(table=TABLE):
    resultat = {}
    precedent = 0
    for ligne in table.read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, nature, motif, texte = ligne.split("\t")
        i = int(numero)
        if (numero != str(i) or not precedent < i <= 1319 or not motif.strip()
                or not re.search("[А-ЯІЇЄҐа-яіїєґ]", texte) or texte.startswith("?") or texte[-1] not in "?."
                or any(c in texte for c in "#=<>") or not texte.isprintable()):
            raise ValueError(f"Vérifier la révision {numero}.")
        resultat[i] = nature, motif, texte
        precedent = i
    if Counter(r[0] for r in resultat.values()) != NATURES:
        raise ValueError("Vérifier les catégories et le nombre de révisions.")
    return resultat


def lire(chemin):
    return [json.loads(l) for l in chemin.read_text(encoding="utf-8").splitlines()]


def appliquer(source, variantes):
    resultat = []
    for i, (q, ligne) in enumerate(zip(source, charger(), strict=True), 1):
        texte = ligne[1]
        if q["id"] != i or q["question"] != texte or type(q["answer"]) is not int:
            raise ValueError(f"Source différente pour le numéro {i}.")
        if i in variantes:
            texte = variantes[i][2]
            if texte == q["question"]:
                raise ValueError(f"Révision sans changement pour le numéro {i}.")
        resultat.append(dict(q, question=texte))
    if len({q["question"] for q in resultat}) != len(resultat):
        raise ValueError("Deux énoncés identiques dans le lot révisé.")
    return resultat


if __name__ == "__main__":
    lignes = appliquer(lire(SOURCE), revisions())
    with TemporaryDirectory(dir=DOSSIER) as dossier:
        cible = Path(dossier, EDITION.name)
        with cible.open("w", encoding="utf-8", newline="\n") as f:
            for q in lignes:
                print(json.dumps(q, ensure_ascii=False), file=f)
        cible.replace(EDITION)

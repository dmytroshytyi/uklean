# Author : Dmytro Shytyi , date 22:12:2026
"""Comparer les quatre mesures sur le même lot après leur passage dans Lean."""
from collections import Counter
import json
from pathlib import Path
import sys


def lire(nom):
    chemin = Path("build/corpus-uk", nom + ".jsonl")
    return [json.loads(l) for l in chemin.read_text(encoding="utf-8").splitlines()]


def controler(questions, initial, scolaire, sans_complement, examen):
    lignes = ["# Author : Dmytro Shytyi , date 22:12:2026",
              "# Numéro, première lecture, modification, motif, question."]
    origines = Counter()
    complements = {"km_tour": "0.25", "salaire_horaire": "5"}
    passages = zip(questions, initial, scolaire, sans_complement, examen, strict=True)
    for i, (q, a, b, sans, c) in enumerate(passages, 1):
        if (q["id"] != i or any(r["id"] != i or r["attendu"] != q["answer"] for r in (a, b, c))
                or c["statut"] != "exact" or c["obtenu"] != q["answer"]
                or not (c["commande"] or "").startswith("#eval ") or "origine" in a):
            raise ValueError(f"Vérifier la référence et le module de la ligne {i}.")
        origine = c.get("origine", "ordinaire")
        # Seules les deux questions ouvertes changent au dernier passage.
        if sans != (b if origine == "complément" else c):
            raise ValueError(f"Vérifier le passage sans donnée externe pour {i}.")
        origines[origine] += 1
        if origine in {"ordinaire", "scolaire"}:
            if c != b or (origine == "ordinaire" and a != c) or (origine == "scolaire" and (
                    a["statut"] == "exact" or not c.get("convention"))):
                raise ValueError(f"Lecture précédente modifiée pour {i}.")
        elif origine == "complément":
            d = c["donnee"]
            if a != b or a["statut"] != "variable" or complements.pop(d["grandeur"], None) != d["valeur"]:
                raise ValueError(f"Donnée absente ou superflue pour {i}.")
        elif origine == "modification":
            x, y = c["lectures"]["premiere"], c["lectures"]["seconde"]
            if (a != b or a["statut"] not in {"erreur", "refus"} or x == y or y != str(c["obtenu"])
                    or (a["statut"] == "erreur" and x != str(a["obtenu"]))
                    or not c["convention"] or not c["question_posee"].endswith("?")):
                raise ValueError(f"Modification sans témoin pour {i}.")
            lignes.append("\t".join((str(i), x, y, c["convention"], c["question_posee"])))
        else:
            raise ValueError(f"Origine inconnue pour {i}.")
    if origines != {"ordinaire": 1271, "scolaire": 32, "modification": 14, "complément": 2} or complements:
        raise ValueError(f"Revoir les provenances du lot publié. {origines}")
    print("Sans donnée externe", dict(Counter(r["statut"] for r in sans_complement)))
    print("Accord conditionnel", sum(origines.values()), dict(origines))
    return "\n".join(lignes) + "\n"


if __name__ == "__main__":
    noms = ("gsm8k", "resultats", "scolaire", "sans-complement", "examen")
    texte = controler(*(lire(n) for n in noms))
    chemin = Path("docs/examen.tsv")
    if sys.argv[1:] == ["--ecrire"]:
        chemin.write_text(texte, encoding="utf-8")
    elif sys.argv[1:] or texte != chemin.read_text(encoding="utf-8"):
        raise SystemExit("Vérifier les deux lectures de chaque conflit dans docs/examen.tsv.")

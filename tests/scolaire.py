# Author : Dmytro Shytyi , date 21:12:2026
"""Comparer les deux journaux une fois les calculs terminés."""
from pathlib import Path
import sys

sys.path.insert(0, "scripts")
from diagnostic import journal


def controler(avant, apres):
    gains = []
    for a, b in zip(avant, apres, strict=True):
        i = a["id"]
        if i != b["id"] or a["attendu"] != b["attendu"] or "origine" in a:
            raise ValueError(f"Provenance ou référence incorrecte pour {i}.")
        if "origine" not in b:
            if a != b:
                raise ValueError(f"Résultat modifié sans convention pour {i}.")
            continue
        if (b["origine"] != "scolaire" or not b.get("convention") or
                a["statut"] not in {"refus", "erreur"} or b["statut"] != "exact"):
            raise ValueError(f"Convention à examiner pour {i}.")
        if a["statut"] == "erreur" and b.get("lectures") != {
                "premiere": str(a["obtenu"]), "seconde": str(b["obtenu"])}:
            raise ValueError(f"Lecture initiale perdue pour {i}.")
        gains.append(i)
    return gains


if __name__ == "__main__":
    dossier = Path("build/corpus-uk")
    simple = journal(dossier / "resultats.jsonl", 1319)
    profil = journal(dossier / "scolaire.jsonl", 1319)
    gains = controler(simple, profil)
    total = sum(l["statut"] == "exact" for l in profil)
    print("Gains sous hypothèse", len(gains), gains, "total", total)
    if total < 1303:
        raise SystemExit("Couverture scolaire en recul.")

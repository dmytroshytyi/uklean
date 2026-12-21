# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer les exercices annotés indépendamment du lecteur de texte libre."""
import hashlib
from pathlib import Path

FICHIER = Path("exemples/cahier.tsv")
QUESTIONS = "7272f3c906d9abfb131cfcecb19c975403b47b375a67d7c16a86b25236749388"


def charger():
    lignes = [l.split("\t") for l in FICHIER.read_text(encoding="utf-8").splitlines()
              if not l.startswith("#")]
    if len(lignes) != 1319 or any(len(l) != 7 or l[0] != str(i)
                                  for i, l in enumerate(lignes, start=1)):
        raise ValueError("Vérifier la numérotation et les colonnes du cahier.")
    questions = "\n".join(l[1] for l in lignes)
    if hashlib.sha256(questions.encode()).hexdigest() != QUESTIONS:
        raise ValueError("Le texte ou l’ordre des énoncés a changé.")
    return lignes


def lectures():
    lignes = [l.split("\t") for l in Path("exemples/lectures.tsv").read_text(encoding="utf-8").splitlines()
              if not l.startswith("#")]
    d = {l[0]: l[1:] for l in lignes}
    if (len(d) != len(lignes) or any(len(l) != 8 for l in lignes) or
            set(d) != {l[0] for l in charger() if l[-1] != "lecture"}):
        raise ValueError("Vérifier la correspondance des lectures commentées.")
    return d

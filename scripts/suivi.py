# Author : Dmytro Shytyi , date 21:12:2026
"""Construire le relevé hors ligne. Aucune annotation ne rejoint l'atelier."""
from collections import Counter
import json
from pathlib import Path
import re
import sys

from diagnostic import FAMILLES, RAPPORT, charger, familles

PAGE = Path("demo/Diagnostic.html")
BALISE = '<script id="donnees" type="application/json">\n'


def donnees():
    cahier = charger()
    groupes = familles(len(cahier))
    lignes = []
    for ligne in RAPPORT.read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        r = ligne.split("\t")
        identifiant = r[0]
        cas = cahier[int(identifiant) - 1]
        if (len(r) != 21 or identifiant != cas[0] or r[11:13] != cas[2:4]
                or not re.fullmatch(r"(prose|tarifs)\.c#L[1-9][0-9]*", r[14])
                or not r[16] or r[1] == "exact"
                or (r[18] == "exact") != (r[19] == r[20])
                or (r[18] in ("exact", "erreur")) != (r[19] != "—")):
            raise ValueError(f"Vérifier la ligne {identifiant} du relevé.")
        lignes.append([*r, cas[1]])
    comptes = Counter((r[17], r[18]) for r in lignes)
    if (len(groupes) != 786 or len({r[14] for r in lignes}) != 40
            or comptes != {("refus", "refus"): 686, ("texte", "texte"): 55,
                           ("exact", "exact"): 37, ("refus", "exact"): 4,
                           ("variable", "variable"): 2, ("erreur", "erreur"): 2}):
        raise ValueError("Le bilan ne correspond pas à la mesure publiée.")
    # Un énoncé ne doit pas pouvoir fermer le bloc de données du document.
    return json.dumps([FAMILLES, lignes], ensure_ascii=False).replace("<", r"\u003c")


if __name__ == "__main__":
    page = PAGE.read_text(encoding="utf-8")
    avant, suite = page.split(BALISE)
    _, apres = suite.split("</script>", 1)
    resultat = avant + BALISE + donnees() + "\n</script>" + apres
    if sys.argv[1:] == ["--ecrire"]:
        PAGE.write_text(resultat, encoding="utf-8")
    elif sys.argv[1:] or resultat != page:
        raise SystemExit("Exécuter python3 -B scripts/suivi.py --ecrire.")

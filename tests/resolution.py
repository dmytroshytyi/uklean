# Author : Dmytro Shytyi , date 21:12:2026
"""Contrôler le décompte sans exécuter le navigateur ni charger le corpus."""
import sys

sys.path.insert(0, "scripts")
from resoudre import couverture

references = [dict(id=i, answer=2*i) for i in range(1, 5)]
notes = {"3": ["-"]*5 + ["?libre a*b"], "4": ["-"]*5 + ["?entier a/b"]}
journal = [
    dict(id=1, origine="règles", statut="nombre", valeur="2"),
    dict(id=2, origine="cahier", statut="nombre", valeur="4"),
    dict(id=3, origine="cahier", statut="variable", valeur=["3", "6"]),
    dict(id=3, origine="corrigé", statut="nombre", valeur="6"),
    dict(id=4, origine="cahier", statut="incompatible", valeur=None),
    dict(id=4, origine="corrigé", statut="nombre", valeur="8"),
]

lignes = list(couverture(references, notes, journal))
assert [l["rapprochement"] for l in lignes] == ["règles", "cahier", "corrigé", "corrigé"]
assert lignes[2]["lecture"]["valeur"] == ["3", "6"]
assert lignes[3]["lecture"]["statut"] == "incompatible"


def refuser(essai):
    try:
        list(couverture(references, notes, essai))
    except ValueError:
        return
    raise AssertionError("Une lecture incorrecte a été acceptée.")


for i, ligne in enumerate(journal):
    refuser(journal[:i] + journal[i+1:])
    refuser(journal[:i] + [ligne] + journal[i:])
    if ligne["statut"] == "nombre":
        refuser(journal[:i] + [dict(ligne, valeur="1/2")] + journal[i+1:])
refuser([journal[1], journal[0], *journal[2:]])
refuser([dict(journal[0], origine="corrigé"), *journal[1:]])
refuser(journal[:2] + [dict(journal[2], statut="nombre", valeur="6")] + journal[3:])
refuser(journal[:3] + [dict(journal[3], origine="règles")] + journal[4:])

# Le second passage ne peut traiter que les réserves annoncées.
assert list(couverture(references, notes, journal[2:], reserves_seules=True)) == lignes[2:]
for lot in (journal, journal[3:], journal[2:-1], journal[2:] + journal[:1]):
    try:
        list(couverture(references, notes, lot, reserves_seules=True))
    except ValueError:
        continue
    raise AssertionError("Une relecture déplacée ou incomplète a été acceptée.")

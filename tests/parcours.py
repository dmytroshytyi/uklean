# Author : Dmytro Shytyi , date 21:12:2026
"""Tester les provenances du parcours sur un petit journal sans navigateur."""
from guidage import rapprocher
from scolaire import parcours

references = [dict(id=i, answer=i) for i in range(1, 6)]
mesures = [
    dict(id=1, statut="exact", obtenu=1, attendu=1, commande="#eval solution"),
    dict(id=2, statut="exact", obtenu=2, attendu=2, commande="Ferme.resultat", origine="proposition"),
    dict(id=3, statut="refus", obtenu=None, attendu=3, commande=None),
    dict(id=4, statut="refus", obtenu=None, attendu=4, commande=None),
    dict(id=5, statut="erreur", obtenu=10, attendu=5, commande="#eval solution"),
]
choix = {3: ("?lecture non", "Diviser les charges."), 4: ("?condition oui", "Inclure les frais.")}
validations = {i: dict(id=i, origine=mode, statut="nombre", valeur=str(i))
               for i, (mode, _) in choix.items()}


def bilan(journal=mesures, clics=validations, reserves=frozenset({5})):
    return list(rapprocher(references, journal, choix, clics, reserves))


lignes = bilan()
assert [l.get("origine") for l in lignes] == ["autonome", "proposition", "choix", "confirmation", None]
assert lignes[2]["decision"] == "?lecture non" and lignes[2]["obtenu_sans_clic"] is None
assert lignes[4]["obtenu_sans_clic"] == 10 and "valeur" not in lignes[4]


def refuser(**essai):
    try:
        bilan(**essai)
    except ValueError:
        return
    raise AssertionError("Le bilan a accepté une provenance ou un calcul incorrect.")


refuser(journal=mesures[:-1])
refuser(journal=[mesures[1], mesures[0], *mesures[2:]])
refuser(journal=[dict(mesures[0], origine="proposition"), *mesures[1:]])
refuser(journal=[mesures[0], dict(mesures[1], origine="autonome"), *mesures[2:]])
refuser(journal=[dict(mesures[0], obtenu=2), *mesures[1:]])
refuser(clics={3: validations[3]})
refuser(clics={**validations, 3: dict(validations[3], origine="?lecture oui")})
refuser(clics={**validations, 3: dict(validations[3], valeur="7")})
refuser(reserves={1, 5})
refuser(reserves={4, 5})
refuser(reserves=set())

# Le profil scolaire ne peut masquer ni une réussite autonome ni
# une autre lecture déjà chiffrée. Les deux valeurs restent consultables.
base = [mesures[0], mesures[-1]]
exercices = [references[0], references[-1]]
variante = dict(base[1], statut="exact", obtenu=5, origine="scolaire",
                convention="Retenir la seconde lecture.",
                lectures={"premiere": "10", "seconde": "5"})
controle = parcours(exercices, base, [base[0], variante])
assert [r["origine"] for r in controle] == ["autonome", "scolaire"]
assert controle[1]["obtenu_sans_clic"] == 10 and controle[1]["valeur"] == "5"
try:
    parcours(exercices, base, [dict(base[0], origine="scolaire", convention="Ajout indu."), variante])
except ValueError:
    pass
else:
    raise AssertionError("Une réussite autonome a reçu une convention.")
for autre in [
    dict(variante, origine="proposition"),
    dict(variante, convention=""),
    dict(variante, lectures={"premiere": "9", "seconde": "5"}),
    dict(variante, commande=None),
    dict(variante, attendu=9),
    dict(variante, id=1),
    dict(base[1], obtenu=5),
]:
    try:
        parcours(exercices, base, [base[0], autre])
    except ValueError:
        continue
    raise AssertionError("Une convention incorrecte a été acceptée.")

# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les contrôles du suivi sans télécharger le corpus."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, "scripts")
from suivi import RAPPORT, actualiser, charger

texte = RAPPORT.read_text(encoding="utf-8")
releve = {int(r[0]): r for r in (l.split("\t") for l in texte.splitlines()
                                 if not l.startswith("#"))}
questions, simple, assiste = [], [], []
for i, (_, question, *_) in enumerate(charger(), 1):
    # La valeur des anciens succès est arbitraire dans ce test de cohérence.
    a, b, valeur, reference = releve[i][17:] if i in releve else ("exact", "exact", "0", "0")
    questions.append(dict(id=i, question=question, answer=int(reference)))
    for journal, statut in [(simple, a), (assiste, b)]:
        resultat = int(valeur) if statut in {"exact", "erreur"} else None
        journal.append(dict(id=i, statut=statut, obtenu=resultat, attendu=int(reference)))
    if a != b:
        assiste[-1]["origine"] = "proposition"


def ecrire(nom, lignes):
    chemin = Path(dossier, nom)
    chemin.write_text("".join(json.dumps(r) + "\n" for r in lignes), encoding="utf-8")
    return chemin


def refuser(a, b, q):
    try:
        actualiser(texte, a, b, q)
    except ValueError:
        return
    raise AssertionError("Une mesure incohérente a été acceptée.")


with TemporaryDirectory() as dossier:
    q = ecrire("questions", questions)
    a = ecrire("simple", simple)
    b = ecrire("assiste", assiste)
    assert actualiser(texte, a, b, q) == texte
    scolaire = ecrire("scolaire", [dict(simple[0], origine="scolaire"), *simple[1:]])
    refuser(scolaire, b, q)
    refuser(a, scolaire, q)
    refuser(ecrire("tronque", simple[:-1]), b, q)
    refuser(a, ecrire("doublon", [assiste[1], *assiste[1:]]), q)
    refuser(a, b, ecrire("autre", [dict(questions[0], question="?"), *questions[1:]]))
    refuser(a, b, ecrire("corrige", [dict(questions[0], answer=-1), *questions[1:]]))
    # Simuler un gain afin de tester son origine même lorsque les deux
    # modes ont obtenu les mêmes réponses sur tout le corpus.
    k = next(i for i, r in enumerate(simple) if r["statut"] == assiste[i]["statut"] == "refus")
    gain = dict(assiste[k], statut="exact", obtenu=questions[k]["answer"])
    avec = ecrire("gain", assiste[:k] + [dict(gain, origine="proposition")] + assiste[k+1:])
    assert actualiser(texte, a, avec, q) != texte
    refuser(avec, a, q)
    refuser(a, ecrire("origine", assiste[:k] + [gain] + assiste[k+1:]), q)
    for ancien in (True, False):
        i = next(k for k, r in enumerate(simple) if r["statut"] == "exact"
                 and (r["id"] not in releve) == ancien)
        perte = dict(simple[i], statut="refus", obtenu=None)
        avant = ecrire("perte", simple[:i] + [perte] + simple[i+1:])
        apres = ecrire("suite", assiste[:i] + [perte] + assiste[i+1:])
        refuser(avant, apres, q)
        promotion = dict(perte, origine="proposition")
        refuser(a, ecrire("substitution", assiste[:i] + [promotion] + assiste[i+1:]), q)

# Vérifier la répartition des gains par famille, y compris les familles
# dont les résultats n'ont pas changé depuis la première mesure.
guide = Path("docs/diagnostic.md").read_text(encoding="utf-8").splitlines()
for code in {r[2][0] for r in releve.values()} | {""}:
    cas = [r for r in releve.values() if not code or r[2][0] == code]
    autonome = sum(r[17] == "exact" for r in cas)
    reste = sum(r[18] != "exact" for r in cas)
    apporte = len(cas) - autonome - reste
    debut = f"| {code} | " if code else "| | Total | "
    fin = f"| {len(cas)} | {autonome} | {apporte} | {reste} |"
    assert sum(l.startswith(debut) and l.endswith(fin) for l in guide) == 1, code

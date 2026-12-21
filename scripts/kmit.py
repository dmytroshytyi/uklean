# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer les deux lots de Kmit Math 5 et contrôler les journaux Lean."""
from collections import Counter
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

# Kmit Math 5, Oleksandr Shynkarenko, CC BY 4.0. Les données restent dans build/.
REVISION = "82080b331f15b2415f527aed64c003a464d64bb3"
URL = f"https://huggingface.co/datasets/alexshynkarenk0/kmit-math-5/resolve/{REVISION}/data/test.jsonl"
SHA256 = "e4000e92f1eaf1b5182d38eaccdcdb7a4b463d00768c796769d5810b24058013"
DOSSIER = Path("build/kmit")
EFFECTIFS = {"developpement": 5020, "controle": 1281}


def obtenir():
    DOSSIER.mkdir(exist_ok=True, parents=True)
    source = DOSSIER / "kmit.jsonl"
    with TemporaryDirectory(dir=DOSSIER) as dossier:
        fichier = source if source.exists() else Path(dossier) / "source.jsonl"
        if fichier != source:
            subprocess.run(["curl", "--proto", "=https", "--retry", "2", "-fsSL",
                            "--max-time", "120", "-o", fichier, URL], check=True)
        if hashlib.sha256(fichier.read_bytes()).hexdigest() != SHA256:
            raise ValueError("Empreinte incorrecte pour Kmit Math 5.")
        if fichier != source:
            fichier.replace(source)
    return source


def repartir():
    lots = {nom: [] for nom in EFFECTIFS}
    questions, identifiants = set(), set()
    for i, ligne in enumerate(obtenir().read_text(encoding="utf-8").splitlines(), 1):
        cas = json.loads(ligne)
        cle, texte = cas["id"], cas["statement"]
        if cas["answer_kind"] != "number" or cle in identifiants or texte in questions:
            raise ValueError(f"Question dupliquée ou réponse invalide à la ligne {i}.")
        questions.add(texte)
        identifiants.add(cle)
        valeur = Fraction(cas["answer"].replace(",", "."))
        groupe = int(hashlib.sha256(cle.encode()).hexdigest(), 16) % 5
        lot = "controle" if groupe == 0 else "developpement"
        lots[lot].append(dict(id=i, skill=cas["skill"], question=texte,
                              answer=int(valeur) if valeur.denominator == 1 else str(valeur)))
    for nom, lignes in lots.items():
        if len(lignes) != EFFECTIFS[nom] or len({x["skill"] for x in lignes}) != 35:
            raise ValueError(f"Lot incomplet pour {nom}.")
    return lots


def verifier(nom, cas):
    journal = DOSSIER / (nom + "-lean.jsonl")
    bilan = Counter()
    for ligne, entree in zip(journal.read_text(encoding="utf-8").splitlines(), cas, strict=True):
        sortie = json.loads(ligne)
        if sortie["id"] != entree["id"] or sortie["attendu"] != entree["answer"]:
            raise ValueError(f"Journal décalé à la ligne {entree['id']}.")
        if sortie["statut"] == "exact" and sortie["obtenu"] != entree["answer"]:
            raise ValueError(f"Résultat incohérent à la ligne {entree['id']}.")
        bilan[sortie["statut"]] += 1
    print(nom, dict(bilan))
    return bilan["exact"] == len(cas)


if __name__ == "__main__":
    donnees = repartir()
    if sys.argv[1:] == ["--verifier"]:
        if not all([verifier(nom, lignes) for nom, lignes in donnees.items()]):
            raise SystemExit("Examiner les écarts dans build/kmit/.")
    elif not sys.argv[1:]:
        for nom, lignes in donnees.items():
            with (DOSSIER / (nom + ".jsonl")).open("w", encoding="utf-8") as sortie:
                for ligne in lignes:
                    print(json.dumps(ligne, ensure_ascii=False), file=sortie)
    else:
        raise SystemExit("Usage : python3 scripts/kmit.py [--verifier]")

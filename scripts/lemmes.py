# Author : Dmytro Shytyi , date 21:12:2026
"""Générer le rôle verbal v dans le format TSV de l'index nominal."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

from noms import EMPREINTE, EXPORT, normaliser
from verbes import EXCLUS


def extraire(source):
    index = {}
    empreinte = sha256()
    lemme = None
    with source.open("rb") as flux:
        for ligne in iter(lambda: flux.readline(512), b""):
            if not ligne.endswith(b"\n"):
                raise ValueError("Ligne VESUM tronquée.")
            empreinte.update(ligne)
            if ligne[0] != 32:
                lemme = normaliser(ligne.split(b" ", 1)[0])
            if not lemme or b" verb:" not in ligne:
                continue
            mot, balises = ligne.split(maxsplit=2)[:2]
            if not balises.startswith(b"verb:") or EXCLUS.intersection(balises.decode().split(":")):
                continue
            forme = normaliser(mot)
            if forme and index.setdefault(forme, lemme) != lemme:
                index[forme] = None
    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM incorrecte.")
    print("Formes ambiguës écartées", sum(v is None for v in index.values()), flush=True)
    return sorted(f"{forme}\t{lemme}\tv\n".encode() for forme, lemme in index.items() if lemme)


if __name__ == "__main__":
    cible = Path("build/lemmes.tsv")
    lignes = extraire(EXPORT)
    with TemporaryDirectory(dir=cible.parent) as dossier:
        fichier = Path(dossier) / "lemmes.tsv"
        with fichier.open("wb") as sortie:
            sortie.writelines(lignes)
        fichier.replace(cible)
    print(f"{len(lignes)} formes verbales dans {cible}.")

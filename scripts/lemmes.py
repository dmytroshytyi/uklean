# Author : Dmytro Shytyi , date 21:12:2026
"""Générer les formes verbales et leurs flexions dans le format TSV de l'index nominal."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

from noms import EMPREINTE, EXPORT, normaliser
from verbes import EXCLUS


def accord(traits):
    """Masque des sujets nominaux possibles. Le code 9 distingue l’infinitif."""
    if b"inf" in traits:
        return "9"
    if b"past" in traits:
        for genre, marque in zip((b"m", b"f", b"n", b"p"), "1248"):
            if genre in traits:
                return marque
    if b"3" in traits:
        if b"s" in traits:
            return "7"
        if b"p" in traits:
            return "8"
    if b"impr" in traits or b"impers" in traits:
        return "0"
    if traits & {b"pres", b"futr"} and traits & {b"s", b"p"}:
        if b"1" in traits:
            return "A" if b"s" in traits else "B"
        if b"2" in traits:
            return "C" if b"s" in traits else "D"
    return "v"


def extraire(source):
    index = {}
    accords = {}
    flexions = {}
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
            if not forme:
                continue
            if index.setdefault(forme, lemme) != lemme:
                index[forme] = None
            # Les rôles e et y indiquent la troisième personne au présent.
            # Le passé singulier k permet l'accord avec plusieurs genres.
            traits = set(balises.split(b":"))
            marque = accord(traits)
            if accords.setdefault(forme, marque) != marque:
                accords[forme] = "v"
            role = None
            if {b"pres", b"3"} <= traits:
                role = "e" if b"s" in traits else "y" if b"p" in traits else None
            elif b"past" in traits and traits & {b"m", b"f", b"n"}:
                role = "k"
            if role and flexions.setdefault(forme, role) != role:
                flexions[forme] = None
    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM incorrecte.")
    print("Formes verbales sans lemme unique", sum(v is None for v in index.values()), flush=True)
    lignes = []
    for forme, lemme in index.items():
        if not lemme:
            # La forme commune indique seulement un verbe possible.
            lignes.append(f"{forme}\t{forme}\th\n".encode())
            continue
        lignes.append(f"{forme}\t{lemme}\t{accords[forme]}\n".encode())
        if role := flexions.get(forme):
            lignes.append(f"{forme}\t{lemme}\t{role}\n".encode())
    return sorted(lignes)


if __name__ == "__main__":
    cible = Path("build/lemmes.tsv")
    lignes = extraire(EXPORT)
    with TemporaryDirectory(dir=cible.parent) as dossier:
        fichier = Path(dossier) / "lemmes.tsv"
        with fichier.open("wb") as sortie:
            sortie.writelines(lignes)
        fichier.replace(cible)
    print(f"{len(lignes)} entrées verbales dans {cible}.")

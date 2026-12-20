# Author : Dmytro Shytyi , date 21:12:2026
"""Extraire les formes utiles au comptage à partir de VESUM 6.8.6."""
import argparse
import hashlib
from pathlib import Path
import re
from tempfile import TemporaryDirectory

EXPORT = Path("build/dict_corp_vis.txt")
EMPREINTE = "bff17035d8f088efc9f059acda38be639bc8462235e80a4d8edbc465e7a5ae11"
LETTRES = "абвгґдеєжзиіїйклмнопрстуфхцчшщьюя"
MOT = re.compile(f"[{LETTRES}]+(?:'[{LETTRES}]+)*")
EXCLUS = {"abbr", "bad", "pron", "pname", "lname", "geo", "numr"}
VARIANTES = {"rare", "arch", "slang", "alt", "var", "up92", "obsc", "vulg"}
# Dans le vocabulaire de comptage, retenir la série цукерка, цукерки, цукерок.
# VESUM donne aussi цукерок comme nom masculin de même pluriel.
PREFERENCE = {("цукерки", "f"): "цукерка"}


def normaliser(mot):
    texte = mot.decode("utf-8").lower().replace("’", "'").replace("ʼ", "'")
    if len(texte.encode("utf-8")) <= 62 and MOT.fullmatch(texte):
        return texte
    return None


def role(traits):
    # Le genre remplace la marque de nombre au singulier dans VESUM.
    singulier = traits[2] in ("m", "f", "n")
    cas = traits[3]
    if "prop" in traits:
        if singulier and "fname" in traits and traits[1] == "anim":
            return {"v_naz": "n", "v_rod": "p"}.get(cas)
        return None
    if singulier:
        return {"v_naz": "s", "v_zna": "s", "v_mis": "l"}.get(cas)
    if traits[2] == "p":
        return {"v_naz": "f", "v_zna": "f", "v_rod": "m"}.get(cas)
    return None


def extraire(source):
    empreinte = hashlib.sha256()
    index = {}
    lemme = None
    with source.open("rb") as flux:
        for ligne in iter(lambda: flux.readline(512), b""):
            empreinte.update(ligne)
            if not ligne.endswith(b"\n"):
                raise ValueError("Ligne VESUM trop longue ou incomplète.")
            # Seule la ligne sans retrait donne le lemme du groupe.
            if not ligne.startswith(b" "):
                lemme = normaliser(ligne.split(b" ", 1)[0])
            if not lemme or b" noun:" not in ligne:
                continue
            mot, balises = ligne.split(maxsplit=2)[:2]
            if not balises.startswith(b"noun:"):
                continue
            traits = balises.decode("utf-8").split(":")
            if len(traits) < 4 or EXCLUS.intersection(traits):
                continue
            usage = role(traits)
            if not usage:
                continue
            forme = normaliser(mot)
            if not forme:
                continue

            # À priorité égale, deux lemmes différents rendent le rôle ambigu.
            cle = (forme, usage)
            priorite = 1 if VARIANTES.intersection(traits) else 0
            if PREFERENCE.get(cle) == lemme:
                priorite = -1
            rang, ancien = index.get(cle, (2, None))
            if priorite < rang:
                index[cle] = (priorite, lemme)
            elif priorite == rang and ancien != lemme:
                index[cle] = (priorite, None)

    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM 6.8.6 incorrecte. Relancer make vesum.")
    return sorted(f"{forme}\t{lemme}\t{usage}\n".encode("utf-8")
                  for (forme, usage), (_, lemme) in index.items() if lemme)


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("destination", type=Path, nargs="?", default=Path("build/noms.tsv"))
    cible = options.parse_args().destination
    if cible.resolve() == EXPORT.resolve():
        options.error("Le fichier de sortie doit être distinct du dictionnaire.")
    try:
        lignes = extraire(EXPORT)
        cible.parent.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=cible.parent) as dossier:
            fichier = Path(dossier) / "noms.tsv"
            with fichier.open("wb") as sortie:
                sortie.writelines(lignes)
            fichier.replace(cible)
    except (OSError, ValueError) as erreur:
        options.error(str(erreur))
    print(f"{len(lignes)} entrées vérifiées dans {cible}.")


if __name__ == "__main__":
    main()

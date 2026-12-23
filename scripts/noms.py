# Author : Dmytro Shytyi , date 21:12:2026
"""Extraire les formes et leurs rôles à partir de VESUM 6.8.6."""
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
        return {"v_naz": "s", "v_zna": "s", "v_mis": "l", "v_oru": "i", "v_rod": "g"}.get(cas)
    if traits[2] == "p":
        return {"v_naz": "f", "v_zna": "f", "v_rod": "m", "v_oru": "i", "v_mis": "r"}.get(cas)
    return None


def role_phrase(traits, forme):
    """Séparer le cas syntaxique des rôles de comptage historiques."""
    nature = traits[0]
    if nature == "adj":
        if len(traits) >= 3 and "prop" not in traits:
            return {"v_naz": "j", "v_zna": "J"}.get(traits[2])
    elif nature == "adv":
        return "b"
    elif nature == "verb":
        if "impers" in traits and forme.endswith(("но", "то")):
            return "t"
    elif nature == "noun" and len(traits) >= 4:
        propre = "prop" in traits
        if propre and "fname" not in traits:
            return None
        if traits[3] == "v_naz" and not propre:
            return "q"
        return {"v_dav": "d", "v_zna": "z"}.get(traits[3])
    return None


# Un seul octet par lecture. Les quatre colonnes suivent m, f, n, pluriel.
# Les noms propres de lieux restent hors des rôles du comptage.
ACCORD = {"q": "ABCD", "z": "EFGH", "j": "IJKL", "J": "MNOP"}
LIEUX = {"v_rod": "X", "v_mis": "Y", "v_zna": "Z"}


def marque_accord(usage, traits):
    if usage not in ACCORD:
        return usage
    genre = traits[1 if usage in ("j", "J") else 2]
    if genre not in ("m", "f", "n", "p"):
        return None
    if usage == "J" and "ranim" in traits and genre in ("m", "p"):
        return "Q" if genre == "m" else "R"
    return ACCORD[usage]["mfnp".index(genre)]


def extraire(source):
    empreinte = hashlib.sha256()
    index = {}
    animation = {}
    # Conserver les candidats de même rang pour un contrôle en contexte.
    candidats = {"i": {}, "f": {}}
    lemme = None
    with source.open("rb") as flux:
        for ligne in iter(lambda: flux.readline(512), b""):
            empreinte.update(ligne)
            if not ligne.endswith(b"\n"):
                raise ValueError("Ligne VESUM trop longue ou incomplète.")
            # Seule la ligne sans retrait donne le lemme du groupe.
            if not ligne.startswith(b" "):
                lemme = normaliser(ligne.split(b" ", 1)[0])
            if not lemme:
                continue
            mot, balises = ligne.split(maxsplit=2)[:2]
            # Les mots de liaison bornent la recherche des dépendances.
            if balises.startswith((b"prep", b"conj:")):
                if not (EXCLUS | VARIANTES).intersection(balises.decode().split(":")):
                    forme = normaliser(mot)
                    if forme:
                        usage = "W" if balises.startswith(b"prep") else "0"
                        index[forme, usage] = (0, forme, usage)
                continue
            if not balises.startswith((b"noun:", b"adv", b"adj:", b"verb:")):
                continue
            if (balises.startswith(b"adj:") and b":v_naz" not in balises and b":v_zna" not in balises) or (
                balises.startswith(b"verb:") and b":impers" not in balises
            ):
                continue
            traits = balises.decode("utf-8").split(":")
            # Les homonymes même exclus du comptage interdisent une classe unique.
            nom = traits[0] == "noun" and len(traits) >= 4
            if nom:
                classe = {"anim": 1, "inanim": 2}.get(traits[1], 3)
                animation[lemme] = animation.get(lemme, 0) | classe
            lieu = nom and "geo" in traits and "prop" in traits
            interrogatif = (balises.startswith(b"adj:") and b":pron:int:rel:def" in balises)
            exclus = EXCLUS - {"geo"} if lieu else EXCLUS - {"pron"} if interrogatif else EXCLUS
            if exclus.intersection(traits):
                continue
            forme = normaliser(mot)
            if not forme:
                continue
            usages = (LIEUX.get(traits[3]),) if lieu else (
                role(traits) if nom else None, role_phrase(traits, forme))
            for usage in usages:
                if not usage:
                    continue
                # À priorité égale, deux lemmes différents rendent le rôle ambigu.
                cle = (forme, usage)
                priorite = 1 if VARIANTES.intersection(traits) else 0
                if PREFERENCE.get(cle) == lemme:
                    priorite = -1
                code = marque_accord(usage, traits)
                # Deux séries interrogatives distinctes pour le sujet et l'objet.
                if interrogatif and code:
                    code = "STUV123456"[ord(code) - ord("I")]
                rang, ancien, accord = index.get(cle, (2, None, None))
                if priorite < rang:
                    if usage in candidats:
                        candidats[usage].pop(forme, None)
                    index[cle] = (priorite, lemme, code)
                elif priorite == rang and ancien != lemme:
                    if usage in candidats:
                        candidats[usage].setdefault(forme, {ancien}).add(lemme)
                    index[cle] = (priorite, None, None)
                elif priorite == rang and accord != code:
                    index[cle] = (priorite, ancien, None)

    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM 6.8.6 incorrecte. Relancer make vesum.")
    # Le rôle 0 lit la première entrée de chaque forme. Conserver en tête
    # les rôles historiques dans leur ordre, puis les nouveaux cas et enfin
    # les propriétés lexicales. Le tri principal reste celui des formes.
    noms = {lemme for (_, usage), (_, lemme, _) in index.items()
            if lemme and usage in "sfligrm"}
    for lemme in noms:
        usage = {1: "a", 2: "o"}.get(animation.get(lemme))
        if usage:
            index[lemme, usage] = (0, lemme, usage)

    # Un locatif ambigu peut encore désigner exactement le même lieu
    # dans deux propositions. Conserver la forme, sans choisir un lemme.
    ambigus = {forme for (forme, usage), (_, lemme, _) in index.items()
               if usage in ("l", "r") and not lemme}
    for forme in ambigus:
        index[forme, "u"] = (0, forme, "u")

    # Une quantité et sa question peuvent partager le même génitif
    # ambigu. Ne conserver que sa forme, sans choisir le sens.
    for forme in [f for (f, r), (_, l, _) in index.items() if r == "m" and not l]:
        index[forme, "c"] = (0, forme, "c")

    del animation, ambigus, noms

    def priorite_role(ligne):
        forme, sep, reste = ligne.partition(b"\t")
        usage = ligne[-2:-1]
        if usage.isupper() or usage.isdigit() or usage in b"jtbdzqcwx":
            rang = 3
        else:
            rang = 2 if usage in (b"a", b"o") else int(usage in (b"i", b"r", b"g", b"u"))
        return forme + sep + bytes([rang]) + reste

    # Libérer les entrées au fil de la conversion avant le tri.
    lignes = []
    while index:
        (forme, usage), (_, lemme, code) = index.popitem()
        if lemme and (code or usage != "J"):
            lignes.append(f"{forme}\t{lemme}\t{code or usage}\n".encode("utf-8"))
    del index
    # Ces listes servent à confirmer un lemme lu ailleurs dans la phrase.
    # Leur ordre de tri ne donne aucune préférence à un candidat.
    for usage, marque in (("i", "w"), ("f", "x")):
        lignes.extend(f"{forme}\t{lemme}\t{marque}\n".encode("utf-8")
                      for forme, choix in candidats[usage].items() for lemme in choix)
    del candidats
    lignes.sort(key=priorite_role)
    return lignes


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

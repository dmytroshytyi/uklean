# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer l’index des noms à intégrer dans le compilateur WebAssembly."""
import gzip
import hashlib
from pathlib import Path

EMPREINTE = "7f7c236709757fa1ee2847c573b2c54c0b28ca23d76d210e784f412141583634"


VERBES = "ee317e9b9fbf9de6a2108b12ef208e9be7f5d03f62c8f4a1bb249a462c6e63a1"


def ajouter(bloc, reference, mot):
    # Ne conserver que le nombre d’octets à retirer et la fin à ajouter.
    commun = 0
    for a, b in zip(reference, mot):
        if a != b:
            break
        commun += 1
    bloc.append(len(reference) - commun)
    # Les lettres ukrainiennes n’utilisent que des octets de valeur >= 128.
    # Réserver 127 à l’apostrophe. Les tailles et les rôles restent sous 127.
    bloc.extend(mot[commun:].replace(b"'", b"\x7f"))


def compacter(chemin=Path("build/noms.tsv"), somme=EMPREINTE):
    donnees = chemin.read_bytes()
    if hashlib.sha256(donnees).hexdigest() != somme:
        raise SystemExit(f"Index {chemin} incorrect. Relancer make -B {chemin}.")
    bloc = bytearray()
    precedente = b""
    for ligne in donnees.splitlines():
        forme, lemme, role = ligne.split(b"\t")
        ajouter(bloc, precedente, forme)
        ajouter(bloc, forme, lemme)
        bloc.extend(role)
        precedente = forme
    return gzip.compress(bloc, compresslevel=9, mtime=0), len(donnees)

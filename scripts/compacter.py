# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer l’index des noms à intégrer dans le compilateur WebAssembly."""
import gzip
import hashlib
from pathlib import Path

EMPREINTE = "8c5fefe7a0fa9ab1e111932d7041050a009d2b3335d63fad6e0c68ccd46d4c51"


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


def compacter(chemin=Path("build/noms.tsv")):
    donnees = chemin.read_bytes()
    if hashlib.sha256(donnees).hexdigest() != EMPREINTE:
        raise SystemExit("Index des noms incorrect. Relancer python3 scripts/noms.py.")
    bloc = bytearray()
    precedente = b""
    for ligne in donnees.splitlines():
        forme, lemme, role = ligne.split(b"\t")
        ajouter(bloc, precedente, forme)
        ajouter(bloc, forme, lemme)
        bloc.extend(role)
        precedente = forme
    return gzip.compress(bloc, compresslevel=9, mtime=0), len(donnees)

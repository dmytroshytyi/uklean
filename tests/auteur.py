# Author : Dmytro Shytyi , date 22:12:2026
"""Vérifier la signature du terminal sans modifier les sorties destinées aux outils."""
import json
import os
from pathlib import Path
from select import select
import subprocess as sp
import sys


def verifier_auteur(app, **options):
    auteur = b"Dmytro Shytyi"
    for option in ("--version", "--help", "-h"):
        info = sp.run([app, option], capture_output=True, check=True, timeout=10, **options)
        assert info.stdout.splitlines()[0].count(auteur) == 1 and not info.stderr

    # L'utilisateur doit voir la signature avant de saisir la première ligne.
    lecteur, terminal = os.openpty()
    try:
        with sp.Popen([app], stdin=sp.PIPE, stdout=sp.PIPE, stderr=terminal, **options) as p:
            try:
                assert select([lecteur], [], [], 5)[0], "Signature absente au démarrage."
                assert os.read(lecteur, 256).strip() == b"uklean | Auteur : " + auteur
                sortie, _ = p.communicate(b"", timeout=100)
                assert p.returncode == 2 and not sortie
            finally:
                if p.poll() is None:
                    p.kill()
    finally:
        os.close(lecteur)
        os.close(terminal)

    texte = Path("tests/registre.tsv").read_bytes().splitlines()[1].split(b"\t")[1]
    trace = sp.run([app, "proposer"], input=texte, capture_output=True,
                   check=True, timeout=10, **options)
    assert not trace.stderr and bytes.fromhex(json.loads(trace.stdout)["source"]) == texte


if __name__ == "__main__":
    verifier_auteur(sys.argv[1])

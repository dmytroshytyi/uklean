# Author : Dmytro Shytyi , date 21:12:2026
"""Transmettre le registre original au vérificateur natif."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def donnees(fichier, limite=4096):
    with fichier.open("rb") as f:
        contenu = f.read(limite + 1)
    if not 0 < len(contenu) <= limite or b"\0" in contenu:
        raise ValueError("Taille ou octet nul.")
    return contenu.decode("utf-8")


def sans_doublons(paires):
    objet = dict(paires)
    if len(objet) != len(paires):
        raise ValueError("Clé répétée.")
    return objet


def verifier(original, proposition, executable):
    p = json.loads(proposition, object_pairs_hook=sans_doublons)
    if isinstance(p, dict) and "version" in p:
        # Conserver tous les octets du candidat, y compris les espaces.
        with tempfile.TemporaryDirectory() as dossier:
            fichier = Path(dossier) / "trace.json"
            fichier.write_bytes(proposition.encode())
            return subprocess.run([executable, "proposition", fichier], input=original.encode(),
                                  capture_output=True, timeout=60, check=True).stdout.decode()
    if (not isinstance(p, dict) or set(p) != {"regle", "nom", "x", "y", "calcul"}
            or any(type(p[k]) is not int for k in ("x", "y"))
            or any(not isinstance(p[k], str) for k in ("regle", "nom", "calcul"))):
        raise ValueError("Champs JSON invalides.")
    commande = [executable, "proposition", p["regle"], p["nom"],
                str(p["x"]), str(p["y"]), p["calcul"]]
    return subprocess.run(commande, input=original, text=True, capture_output=True,
                          timeout=60, check=True).stdout


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("proposition", type=Path)
    parser.add_argument("--uklean", default="build/uklean")
    args = parser.parse_args()
    try:
        module = verifier(donnees(args.original), donnees(args.proposition, 131071), args.uklean)
    except (ValueError, RecursionError, OSError, subprocess.SubprocessError) as e:
        sys.exit(f"Proposition refusée. {e}")
    sys.stdout.write(module)

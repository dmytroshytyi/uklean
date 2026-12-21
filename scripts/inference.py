# Author : Dmytro Shytyi , date 21:12:2026
"""Embarquer la preuve de déduction des deux côtés des données du texte."""
from pathlib import Path

source = Path("lean/Inference.lean").read_bytes()
_, corps = source.split(b"-- DEBUT\n")
corps, _ = corps.split(b"-- FIN\n")
types, preuves = corps.split(b"-- DONNEES\n")
_, preuves = preuves.split(b"-- PREUVES\n")
with Path("build/inference.inc").open("w", encoding="utf-8") as f:
    f.write("/* Author : Dmytro Shytyi , date 21:12:2026 */\n")
    for nom, donnees in (("types", types), ("preuves", preuves)):
        f.write("static const unsigned char " + nom + "_inference[] = {\n")
        for i in range(0, len(donnees), 20):
            f.write("    " + ", ".join(map(str, donnees[i:i+20])) + ",\n")
        f.write("};\n")

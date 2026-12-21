# Author : Dmytro Shytyi , date 21:12:2026
"""Partager le même vérificateur Lean entre les deux compilateurs."""
from pathlib import Path

source = Path("politique/Certificat.lean").read_bytes()
with Path("build/politique.inc").open("w") as sortie:
    sortie.write("/* Author : Dmytro Shytyi , date 21:12:2026 */\n")
    sortie.write("static const unsigned char certificat[] = {\n")
    for pos in range(0, len(source), 20):
        sortie.write("    " + ", ".join(map(str, source[pos:pos+20])) + ",\n")
    sortie.write("};\n")

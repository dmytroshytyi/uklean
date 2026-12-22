# Author : Dmytro Shytyi , date 21:12:2026
"""Partager le même vérificateur Lean entre les deux compilateurs."""
from pathlib import Path

with Path("build/politique.inc").open("w") as sortie:
    sortie.write("/* Author : Dmytro Shytyi , date 21:12:2026 */\n")
    for nom in ("Certificat", "Extraction", "Automate", "AccordSource"):
        source = Path(f"politique/{nom}.lean").read_bytes()
        sortie.write(f"static const unsigned char {nom.lower()}[] = {{\n")
        for pos in range(0, len(source), 20):
            sortie.write("    " + ", ".join(map(str, source[pos:pos+20])) + ",\n")
        sortie.write("};\n")

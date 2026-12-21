# Author : Dmytro Shytyi , date 21:12:2026
"""Embarquer les définitions et les preuves communes aux scénarios IPv4."""
from pathlib import Path

source = Path("lean/IPv4.lean").read_bytes()
debut, borne, _ = source.partition(b"def demonstration := essai ")
if not borne or not debut or b"#eval" in debut:
    raise SystemExit("Vérifier la séparation du modèle et du scénario IPv4.")
lignes = [", ".join(map(str, debut[i:i+16])) for i in range(0, len(debut), 16)]
Path("build/ipv4.inc").write_text(
    "/* Author : Dmytro Shytyi , date 21:12:2026 */\n"
    "static const unsigned char ipv4[] = {\n    " + ",\n    ".join(lignes) + "\n};\n",
    encoding="utf-8")

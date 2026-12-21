# Author : Dmytro Shytyi , date 21:12:2026
"""Proposer des frontières de phrases sans lire de réponse ni exécuter de code proposé."""
import argparse
import json
import re
import subprocess
import sys


def coupures(texte):
    # Le séparateur peut précéder une question, un pronom ou un sujet
    # commençant par une majuscule. Un chiffre décimal reste intact.
    frontieres = re.compile(
        r"(?<![.?!;,]) (?! )(?=[А-ЯІЇЄҐ]|(?:скільки|він|вона|вони|який|яка)\b)"
        r"|,(?= +(?:[А-ЯІЇЄҐ]|(?:скільки|він|вона|вони|який|яка)\b))")
    return [len(texte[:m.start()].encode()) for m in frontieres.finditer(texte) if m.start()]


def proposer(texte, executable="build/uklean"):
    brut = texte.encode()
    if not 0 < len(brut) < 4096:
        return None
    positions = coupures(texte)
    for indices in ([], positions) if 0 < len(positions) <= 48 else ([],):
        r = subprocess.run([executable, "proposer", *map(str, indices)], input=brut,
                           capture_output=True, timeout=30)
        if r.returncode == 2:
            continue
        r.check_returncode()
        return json.loads(r.stdout)
    return None


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uklean", default="build/uklean")
    args = parser.parse_args()
    proposition = proposer(sys.stdin.buffer.read(4096).decode(), args.uklean)
    if not proposition:
        sys.exit("Aucune proposition.")
    print(json.dumps(proposition, separators=(",", ":")))

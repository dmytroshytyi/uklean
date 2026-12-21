# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer une question hors ligne et deux fichiers de réponse vérifiés."""
import argparse
from base64 import b64encode
from html import escape
from pathlib import Path
import subprocess
import sys


def page(source, app):
    with source.open("rb") as f:
        texte = f.read(2048)
    liens = []
    commun = None
    for choix, titre in (("oui", "Так"), ("non", "Ні")):
        r = subprocess.run([app, "politique", "choisir", choix], input=texte,
                           capture_output=True, timeout=60, check=True)
        version, initial, a, b, temoin, reponse = r.stdout.decode().splitlines()
        question = next(l for l in r.stderr.decode().splitlines() if l.startswith("Чи прийняти "))
        if reponse != choix or (commun and commun != (version, initial, a, b, temoin, question)):
            raise ValueError("Décisions incohérentes.")
        commun = version, initial, a, b, temoin, question
        donnee = b64encode(r.stdout).decode("ascii")
        liens.append(f'<a href="data:text/plain;base64,{donnee}" download="decision-{choix}.txt">'
                     f'<strong>{titre}</strong>{escape(a if choix == "oui" else b)}</a>')
    return f"""<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Уточнення правила IPv4</title>
<style>
body{{max-width:42rem;margin:6vh auto;padding:1rem;font:1.1rem/1.5 system-ui;color:#143142}}
h1{{line-height:1.2;font-size:1.6rem}} a{{display:block;border:2px solid #197266;
border-radius:.7rem;padding:1rem;margin:1rem 0;text-decoration:none;color:inherit}}
a:hover,a:focus{{background:#e2f5ee}}strong{{display:block;color:#12695c}}
</style>
<p>uklean · IPv4</p><blockquote>{escape(initial)}</blockquote>
<h1>{escape(question)}</h1>
<p>Виберіть відповідь, щоб зберегти рішення для цієї умови.</p>
{''.join(liens)}</html>"""


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--uklean", default="build/uklean")
    args = parser.parse_args()
    try:
        print(page(args.source, args.uklean))
    except (ValueError, StopIteration, OSError, subprocess.SubprocessError) as e:
        sys.exit(f"Question indisponible. {e}")

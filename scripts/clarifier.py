# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer une question hors ligne et des fichiers de réponse vérifiés."""
import argparse
from base64 import b64encode
from html import escape
from pathlib import Path
import subprocess
import sys


def page(source, app):
    with source.open("rb") as f:
        texte = f.read(2048)
    commande = [app, "politique"]
    def lancer(*options):
        return subprocess.run([*commande, *options], input=texte,
                              capture_output=True, timeout=60, check=True)

    def questions(r):
        return [s for s in r.stderr.decode().splitlines() if s.startswith("Чи прийняти ")]

    demandes = questions(lancer("question"))
    if len(demandes) not in (1, 2):
        raise ValueError("Nombre de questions inattendu.")
    choix_possibles = ["oui", "non"] if len(demandes) == 1 else [
        "oui,oui", "non,oui", "oui,non", "non,non"]
    liens = []
    commun = None
    for i, choix in enumerate(choix_possibles):
        r = lancer("choisir", choix)
        *entete, reponse = r.stdout.decode().splitlines()
        if (reponse != choix or questions(r) != demandes or
                (commun is not None and commun != entete)):
            raise ValueError("Décisions incohérentes.")
        commun = entete
        titre = " / ".join("Так" if c == "oui" else "Ні" for c in choix.split(","))
        donnee = b64encode(r.stdout).decode("ascii")
        nom = choix.replace(",", "-")
        liens.append(f'<a href="data:text/plain;base64,{donnee}" download="decision-{nom}.txt">'
                     f'<strong>{titre}</strong>{escape(entete[2+i])}</a>')
    initial = commun[1]
    questions_html = "".join(f"<h2>{escape(s)}</h2>" for s in demandes)
    return f"""<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="author" content="Dmytro Shytyi">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Уточнення правила IPv4</title>
<style>
body{{max-width:42rem;margin:6vh auto;padding:1rem;font:1.1rem/1.5 system-ui;color:black;background:white}}
h2{{line-height:1.2;font-size:1.6rem}} a{{display:block;border:2px solid black;
border-radius:.7rem;padding:1rem;margin:1rem 0;text-decoration:none;color:inherit}}
a:hover,a:focus{{color:white;background:black}}strong{{display:block}}
</style>
<p>uklean · IPv4 | Автор — Dmytro Shytyi</p><blockquote>{escape(initial)}</blockquote>
{questions_html}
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

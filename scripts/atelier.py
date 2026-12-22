# Author : Dmytro Shytyi , date 21:12:2026
"""Intégrer uniquement le moteur et contrôler la page autonome."""
from pathlib import Path
import hashlib
import re
import sys

page = Path("demo/Atelier.html")
html = page.read_text(encoding="utf-8")
balise = '<script id="moteur">\n'
if html.count(balise) != 1:
    raise SystemExit("Bloc du moteur absent ou dupliqué.")
avant, suite = html.split(balise)
moteur, apres = suite.split("</script>", 1)
if sys.argv[1:] == ["--ecrire"]:
    moteur = Path("build/wasm/uklean.js").read_text(encoding="utf-8").rstrip() + "\n"
elif sys.argv[1:]:
    raise SystemExit("Usage : python3 scripts/atelier.py [--ecrire]")
if "</script" in moteur.lower():
    raise SystemExit("Fin de script inattendue.")
empreinte = hashlib.sha256(Path("regles/recits.tsv").read_bytes()).hexdigest()
if "// SHA-256 de regles/recits.tsv " + empreinte not in moteur:
    raise SystemExit("Recompiler les règles avec make atelier-web.")
# Une seule lecture du fragment est autorisée dans la proposition
# d’import. Le test du navigateur contrôle le consentement au clic.
lecture = "function proposerLien(){\n const fragment=location.hash;"
if apres.count(lecture) != 1:
    raise SystemExit("Vérifier le point d’entrée de l’import manuel.")
interface = avant + apres.replace(lecture, "", 1)
for cle in ("exercicesGzip", "const journaux", "const exemples", "const formules",
            "proposerCahier", "location.hash", 'id="exemple"', '<pre lang="uk">'):
    if cle in interface:
        raise SystemExit(f"Donnée préremplie dans l’atelier, marqueur {cle}.")
# La signature reste distincte du texte copié et de la réponse du moteur.
for zone in ("<header>", '<div class="terminal">'):
    debut = avant.split(zone, 1)[-1].split("</div>", 1)[0]
    if zone not in avant or 'data-t="auteur"' not in debut or "Dmytro Shytyi" not in debut:
        raise SystemExit(f"Signature absente dans {zone}.")
for titre in ("Автор", "Auteur", "Author"):
    if f'auteur:"{titre} — Dmytro Shytyi"' not in avant:
        raise SystemExit(f"Traduction absente pour {titre}.")
# Contrôler la saisie effective même si les noms des données changent.
if not re.search(r'<textarea\b[^>]*\bid="uk"[^>]*>\s*</textarea>', avant):
    raise SystemExit("Le champ ukrainien doit être présent et vide.")
resultat = avant + balise + moteur + "</script>" + apres
if resultat != html:
    page.write_text(resultat, encoding="utf-8")

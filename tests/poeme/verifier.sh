#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
# Exécuter depuis la racine du dépôt, après la construction du compilateur.
set -eu
export LC_ALL=C.UTF-8
programme=${1:-build/uklean}
test "$(lean -g)" = 6be762c4573d467cf3159beda61a8e74cc269a36 || {
    echo "Lean 4.37.1 requis. Vérifier le chemin de recherche." >&2
    exit 1
}

tmp=$(mktemp -d build/poeme.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM

# Le compilateur soumet chaque module généré à Lean avant de l'écrire.
"$programme" < tests/poeme/Angle.txt > "$tmp/Angle.lean"
"$programme" semantique < exemples/recits/poeme.txt > "$tmp/Recit.lean"
for nom in Angle Recit; do
    cmp -s "tests/poeme/$nom.lean" "$tmp/$nom.lean" || {
        echo "Le module produit diffère de tests/poeme/$nom.lean ou la référence manque." >&2
        exit 1
    }
done

# Contrôler les copies de référence sans les publier.
cp tests/poeme/CentFenetres.lean tests/poeme/Contexte.lean demo/ArithmetiqueDuSoir.html "$tmp/"
for nom in CentFenetres Contexte; do
    lean -DwarningAsError=true "$tmp/$nom.lean"
done

# Les trois fichiers téléchargés depuis la page doivent être identiques aux sources.
python3 - "$tmp" <<'PY'
from html.parser import HTMLParser
from pathlib import Path
import json
import re
import sys
import xml.etree.ElementTree as ET

dossier = Path(sys.argv[1])
sources = {"lean": "CentFenetres.lean", "recit": "Recit.lean", "contexte": "Contexte.lean"}


class Page(HTMLParser):
    def __init__(self):
        super().__init__()
        self.blocs = {}
        self.courant = None

    def handle_starttag(self, nom, attributs):
        attributs = dict(attributs)
        cle = attributs.get("id")
        if cle not in sources:
            return
        if cle in self.blocs or nom != "script" or attributs.get("type") != "text/plain":
            raise SystemExit(f"Bloc HTML invalide ou dupliqué pour {cle}.")
        self.courant = cle
        self.blocs[cle] = ""

    def handle_data(self, contenu):
        if self.courant:
            self.blocs[self.courant] += contenu

    def handle_endtag(self, nom):
        if nom == "script":
            self.courant = None


page = Page()
html = (dossier / "ArithmetiqueDuSoir.html").read_bytes().decode("utf-8")
page.feed(html)
page.close()
for cle, nom in sources.items():
    if cle not in page.blocs or page.blocs[cle].encode("utf-8") != (dossier / nom).read_bytes():
        raise SystemExit(f"Source absente ou différente dans la page pour {nom}.")

# Contrôler aussi les entrées visibles et les noms utilisés pour les extraits.
def donnees(nom):
    prefixe = "const " + nom + "="
    return json.JSONDecoder().raw_decode(html, html.index(prefixe) + len(prefixe))[0]


poemes = donnees("poemes")
parties = donnees("declarations")
if list(map(len, parties)) != [1, 4, 2, 2, 1, 2]:
    raise SystemExit("Douze correspondances attendues dans six parties.")
for i, groupes in enumerate(parties):
    module = page.blocs["contexte" if i in (0, 2) else "recit"]
    for groupe in groupes:
        for nom in groupe:
            if not re.search(r"^(def|theorem) " + re.escape(nom) + " ", module, re.M):
                raise SystemExit(f"Déclaration manquante pour la partie {i + 1}, {nom}.")

# La version animée suit les mêmes six strophes, vers par vers.
animation = ET.parse("demo/ArithmetiqueDuSoir.svg")
svg = {"s": "http://www.w3.org/2000/svg"}
# Comparer les déclarations, y compris les preuves et les chaînes ukrainiennes.
# Les lignes du SVG sont plus courtes pour rester lisibles sur téléphone.
scenes = animation.findall("./s:g[@id='lean']/s:g", svg)
if len(scenes) != len(parties):
    raise SystemExit("Une scène Lean par strophe est requise.")
modules = {cle: page.blocs[cle] for cle in ("contexte", "recit")}


def mots_lean(code):
    # Seuls les espaces en dehors des chaînes peuvent varier.
    return re.findall(r'"[^"]*"|[^"\s]+', code)


def verifier_extrait(cle, bloc, nom):
    lignes = ["".join(t.itertext()) for t in bloc.findall("s:text", svg)]
    extrait = "\n".join(lignes)
    motif = r"^(?:def|theorem) " + re.escape(nom) + r" .*(?:\n +.+)*"
    source = re.search(motif, modules[cle], re.M)
    if not source or mots_lean(extrait) != mots_lean(source.group()):
        raise SystemExit(f"Le code animé diffère de {sources[cle]} pour {nom}.")
    modules[cle] = modules[cle][:source.start()] + extrait + modules[cle][source.end():]


for i, (scene, groupes) in enumerate(zip(scenes, parties)):
    cle = "contexte" if i in (0, 2) else "recit"
    if scene.findtext("s:text[@class='file']", namespaces=svg) != sources[cle]:
        raise SystemExit(f"Source Lean incorrecte dans la scène {i + 1}.")
    if i == 1:
        definition = scene.find("s:g[@data-definition='ajout']", svg)
        if definition is None:
            raise SystemExit("Définition de la progression absente.")
        verifier_extrait(cle, definition, "ajout")
    extraits = scene.findall("s:g[@data-lean]", svg)
    if len(extraits) != len(groupes):
        raise SystemExit(f"Nombre de correspondances incorrect dans la scène {i + 1}.")
    for bloc, noms in zip(extraits, groupes):
        nom = bloc.get("data-lean")
        if nom not in noms:
            raise SystemExit(f"Déclaration inattendue dans la scène {i + 1}, {nom}.")
        verifier_extrait(cle, bloc, nom)

# Soumettre aussi à Lean les retours à la ligne et l’indentation de l’animation.
for cle, contenu in modules.items():
    (dossier / ("Film" + sources[cle])).write_text(contenu, encoding="utf-8")

texte = []
for langue in ("uk", "fr", "en"):
    vers = poemes[langue]["vers"]
    groupes = animation.findall(f".//s:g[@id='{langue}']/s:g", svg)
    strophes = [[ligne.text for ligne in groupe.findall("s:text", svg)] for groupe in groupes]
    if strophes != [list(filter(None, strophe.splitlines())) for strophe in vers]:
        raise SystemExit(f"Les vers animés et la page diffèrent en langue {langue}.")
    if " ".join(" ".join(vers).split()) not in " ".join(page.blocs["lean"].split()):
        raise SystemExit(f"Le poème a changé en langue {langue}.")
    for i in (1, 3, 4, 5):
        texte.extend(ligne for ligne in vers[i].splitlines() if ligne)
if texte != Path("exemples/recits/poeme.txt").read_text(encoding="utf-8").splitlines()[1:]:
    raise SystemExit("Les entrées de la page et du compilateur diffèrent.")
if (dossier / "Angle.lean").read_text(encoding="utf-8").split("\n", 1)[1].strip() not in page.blocs["lean"]:
    raise SystemExit("La preuve historique ne contient pas la règle de l’angle.")
PY

for nom in FilmContexte FilmRecit; do
    lean -DwarningAsError=true "$tmp/$nom.lean"
done
echo "Régression du poème vérifiée dans un répertoire temporaire."

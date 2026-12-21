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

echo "Régression du poème vérifiée dans un répertoire temporaire."

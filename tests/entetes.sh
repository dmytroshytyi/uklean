#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
set -eu
# Les entrées Git de type 160000 désignent des dépôts indépendants.
git ls-files --stage | awk '$1 != "160000" {sub(/^[^\t]*\t/, ""); print}' |
while IFS= read -r fichier; do
    case "$fichier" in
        bin/uklean-linux-x86_64)
            # Vérifier le pointeur de l'index, même si Git LFS a extrait le binaire.
            git cat-file blob ":$fichier" | git lfs pointer --check --stdin
            continue ;;
        *.sh) ligne=2 ;;
        *) ligne=1 ;;
    esac
    if ! sed -n "$ligne"p "$fichier" | grep -Eq 'Author : Dmytro Shytyi , date [0-3][0-9]:[01][0-9]:[0-9]{4}'; then
        echo "En-tête absent dans $fichier" >&2
        exit 1
    fi
done

# Le commentaire de la première ligne reste invisible dans la documentation.
for page in README*.md docs/*.md distribution/publication.md; do
    sed -n '2,10p' "$page" | grep -Fq 'Dmytro Shytyi' || {
        echo "Signature invisible dans $page" >&2
        exit 1
    }
done
python3 -B - <<'PY'
from pathlib import Path
from xml.etree import ElementTree

for fichier in Path("docs").glob("*.svg"):
    dessin = ElementTree.parse(fichier)
    textes = dessin.iter("{http://www.w3.org/2000/svg}text")
    if not any("Dmytro Shytyi" in "".join(t.itertext()) for t in textes):
        raise SystemExit(f"Signature absente du dessin {fichier}.")
PY

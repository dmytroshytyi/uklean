#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
set -eu
# Les entrées Git de type 160000 désignent des dépôts indépendants.
git ls-files --stage | awk '$1 != "160000" {sub(/^[^\t]*\t/, ""); print}' |
while IFS= read -r fichier; do
    case "$fichier" in
        *.sh) ligne=2 ;;
        *) ligne=1 ;;
    esac
    if ! sed -n "$ligne"p "$fichier" | grep -Eq 'Author : Dmytro Shytyi , date [0-3][0-9]:[01][0-9]:[0-9]{4}'; then
        echo "En-tête absent dans $fichier" >&2
        exit 1
    fi
done

#!/bin/sh
# Author : Dmytro Shytyi , date 22:12:2026
# Simuler une liaison qui écrit une sortie partielle avant son échec.
set -eu
d=$(mktemp -d build/publication.XXXXXXXX)
trap 'rm -rf "$d"' EXIT
trap 'exit 1' HUP INT TERM
printf '%s\n' ancienne > "$d/uklean"
cat > "$d/liaison" <<'FIN'
set -eu
while [ "$1" != -o ]; do shift; done
printf '%s\n' partielle > "$2"
test "$(cat "$DOSSIER/uklean")" = ancienne || exit 2
touch "$DOSSIER/lecture"
test "$SUCCES" = oui
printf '%s\n' nouvelle > "$2"
FIN

lier() {
    DOSSIER="$d" SUCCES="$1" make -s -W src/main.c OUT="$d" OBJETS= \
        CC="sh $d/liaison" "$d/uklean"
}

if lier non 2>"$d/erreur"; then exit 1; fi
test -f "$d/lecture" || { cat "$d/erreur" >&2; exit 1; }
test "$(cat "$d/uklean")" = ancienne
lier oui
test "$(cat "$d/uklean")" = nouvelle
test -z "$(find "$d" -name '.edition.*' -print)"
echo "Ancien exécutable conservé pendant la liaison et remplacé après succès."

#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=${1:-build/uklean}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
export CBMC=$(command -v "${CBMC:-cbmc}")
ancienne=$tmp/avant
nouvelle=$tmp/apres
choix=$tmp/choix
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 1 до 255 і довжина від 20 до 1500 байтів.' > "$ancienne"
sed 's/від 1 до/від 2 до/;s/1500/1499/' "$ancienne" > "$nouvelle"

# Une inclusion stricte conserve les octets de la règle et du C.
"$app" politique dossier "$ancienne" < "$nouvelle" > "$tmp/Dossier.lean"
"$app" politique livrer "$ancienne" < "$nouvelle" > "$tmp/filtre.c" 2> "$tmp/rapport"
grep -q 'Premier écart. TTL 1, longueur 20.' "$tmp/rapport"
grep -q 'Accept the IPv4 packet' "$tmp/rapport"
grep -q 'Accepter le paquet IPv4' "$tmp/rapport"
lean --run "$tmp/Dossier.lean" "$nouvelle" "$tmp/filtre.c"
if lean --run "$tmp/Dossier.lean" "$ancienne" "$tmp/filtre.c"; then exit 1; fi
cp "$tmp/filtre.c" "$tmp/modifie"
echo >> "$tmp/modifie"
if lean --run "$tmp/Dossier.lean" "$nouvelle" "$tmp/modifie"; then exit 1; fi

# Une lecture ambiguë exige une décision liée à cette demande.
echo 'Прийняти пакет IPv4, якщо TTL > 1 і довжина від 20 до 1500 байтів.' > "$tmp/demande"
"$app" politique choisir non < "$tmp/demande" > "$choix"
"$app" politique livrer "$nouvelle" "$choix" < "$tmp/demande" > "$tmp/rejoue.c"
cmp "$tmp/rejoue.c" "$tmp/filtre.c"

refuser() {
    attendu=$1
    shift
    code=0
    "$app" politique livrer "$@" > "$tmp/vide" 2> "$tmp/rapport" || code=$?
    test "$code" = "$attendu" && test ! -s "$tmp/vide" || { cat "$tmp/rapport"; exit 1; }
}
refuser 3 "$nouvelle" < "$ancienne"
grep -q 'Accepté uniquement par v2' "$tmp/rapport"
refuser 2 "$ancienne" < "$tmp/demande"
sed 's/1500/1490/g' "$choix" > "$tmp/alteration"
refuser 3 "$ancienne" "$tmp/alteration" < "$tmp/demande"
CBMC=/bin/false refuser 4 "$ancienne" < "$nouvelle"

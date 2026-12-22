#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=${1:-build/uklean}
cbmc=${CBMC:-cbmc}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
controle() {
    "$cbmc" --c17 -DUKLEAN_CBMC --bounds-check --pointer-check \
        --signed-overflow-check --unsigned-overflow-check --pointer-overflow-check \
        --unwinding-assertions --verbosity 4 "$1"
}
refuser() {
    code=0
    controle "$tmp/faute.c" > "$tmp/journal" || code=$?
    test "$code" = 10 || { cat "$tmp/journal"; exit 1; }
    grep -q 'FAILURE' "$tmp/journal"
}
for bornes in '0, 255, 0, 65535' '2, 128, 24, 1500' '255, 255, 65535, 65535'; do
    echo "def politique : Politique := ⟨$bornes⟩" | "$app" politique c > "$tmp/filtre.c"
    controle "$tmp/filtre.c"
done
sed 's/paquet\[8\]/paquet[20]/g' "$tmp/filtre.c" > "$tmp/faute.c"
refuser
for nom in automate calculatrice; do
    "$app" automate c < "exemples/recits/$nom.txt" > "$tmp/automate.c"
    controle "$tmp/automate.c"
done
sed 's/return 0u;/return 1u;/' "$tmp/automate.c" > "$tmp/faute.c"
refuser
sed 's/return 2LL;/return 3LL;/' "$tmp/automate.c" > "$tmp/faute.c"
refuser
# Vérifier aussi la correspondance avec le modèle IPv4 du dépôt.
regle='Прийняти пакет IPv4, якщо TTL від 0 до 255 і довжина від 0 до 65535 байтів.'
echo "$regle" | "$app" politique preuve-c > "$tmp/module"
{
    cat lean/IPv4.lean
    sed '/^import /d' "$tmp/module"
    cat tests/Fragments.lean
} > "$tmp/Liaison.lean"
lean -DwarningAsError=true "$tmp/Liaison.lean"
echo "$regle" | "$app" politique c > "$tmp/fragment.c"
sed 's/position > (65535u/position >= (65535u/' "$tmp/fragment.c" > "$tmp/faute.c"
refuser
sed 's/paquet + v.debut,/paquet + v.debut + 1u,/' "$tmp/fragment.c" > "$tmp/faute.c"
refuser
cc -std=c17 -Wall -Wextra -Wpedantic -Werror -I"$tmp" tests/fragments.c -o "$tmp/valider"
"$tmp/valider"

# La publication exige un rapport positif avec des assertions contrôlées.
outil=$(command -v "$cbmc")
echo "$regle" | CBMC="$outil" "$app" politique c-verifie > "$tmp/valide.c"
cmp "$tmp/fragment.c" "$tmp/valide.c"
CBMC="$outil" "$app" automate c-verifie < exemples/recits/calculatrice.txt > "$tmp/valide.c"
cmp "$tmp/automate.c" "$tmp/valide.c"
for faux in "$tmp/absent" /bin/false /bin/true; do
    code=0
    CBMC="$faux" "$app" automate c-verifie < exemples/recits/calculatrice.txt > "$tmp/vide" || code=$?
    test "$code" = 4 && test ! -s "$tmp/vide" || exit 1
done

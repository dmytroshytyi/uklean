#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
comparer() {
    "$app" automate comparer "$1" "$2" > "$tmp/Trace.lean"
    lean -DwarningAsError=true "$tmp/Trace.lean" > "$tmp/resultat"
    grep -F "$3" "$tmp/resultat"
}
a="$tmp/premier"
b="$tmp/second"
echo 'Старт A. A + X -> B. B + Y -> A. B + Z -> B.' > "$a"
echo 'Старт C. D + Z -> D. D + Y -> C. C + X -> D. E + H -> E.' > "$b"
comparer "$a" "$b" 'Automates équivalents.'
echo 'Старт A. A + X -> B. B + Y -> A.' > "$b"
comparer "$a" "$b" 'v2 est un raffinement strict de v1.'
grep -F '[("x", none), ("z", none)]' "$tmp/resultat"
# Altérer le signal et retirer un couple accessible de la simulation.
for changement in 's/def temoin1 .*/def temoin1 : List Observation := [("x",none)]/' \
                    's/def relation2 .*/def relation2 : List Couple := [⟨1,1,0⟩]/'; do
    sed "$changement" "$tmp/Trace.lean" > "$tmp/Faute.lean"
    if lean "$tmp/Faute.lean" > "$tmp/refus"; then exit 1; fi
    grep -q 'error:' "$tmp/refus"
done
comparer "$b" "$a" 'v1 est un raffinement strict de v2.'
echo 'Старт A. A + X -> B. B + Y -> C. C + W -> A.' > "$b"
comparer "$a" "$b" 'Automates incomparables.'
grep -F '[("x", none), ("y", none), ("w", none)]' "$tmp/resultat"
sed 's/1+1/7+5/' exemples/recits/calculatrice.txt > "$b"
comparer exemples/recits/calculatrice.txt "$b" 'Automates incomparables.'
grep -F 'some 12' "$tmp/resultat"
echo 'Старт A. A + X -> B. A + X -> C.' > "$b"
if "$app" automate comparer "$a" "$b" > "$tmp/refus"; then exit 1; fi
test ! -s "$tmp/refus"

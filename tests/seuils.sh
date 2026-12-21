#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
a="$tmp/v1"
b="$tmp/v2"
module="$tmp/Seuils.lean"
comparer() {
    "$app" seuils comparer "$1" "$2" > "$module"
    lean -DwarningAsError=true "$module" > "$tmp/bilan"
    grep -F "$3" "$tmp/bilan"
}
refus() {
    if "$app" seuils comparer "$a" "$b" > "$tmp/refus" 2> "$tmp/log"; then exit 1; fi
    test ! -s "$tmp/refus"
}
echo 'Якщо число x не менше за число 500, то число y дорівнює числу 10.' > "$a"
sed 's/500/501/' "$a" > "$b"
comparer "$a" "$b" 'v1 est un raffinement strict de v2.'
grep -F 'v2 seule admet x = 500, y = 0, z = 0.' "$tmp/bilan"
comparer "$b" "$a" 'v2 est un raffinement strict de v1.'
sed 's/не менше за число 500/більше за число 499/' "$a" > "$b"
comparer "$a" "$b" 'Versions équivalentes.'
# Le premier seuil libre dépasse la plus grande constante écrite.
printf '%s\r\n' 'Число x більше за число 9999.' 'Число y не менше за число 45.' 'Число z дорівнює числу 20.' > "$a"
sed 's/20/21/' "$a" > "$b"
comparer "$a" "$b" 'Versions incomparables.'
grep -F 'v1 seule admet x = 10000, y = 45, z = 20.' "$tmp/bilan"
grep -F 'v2 seule admet x = 10000, y = 45, z = 21.' "$tmp/bilan"
for faute in 's/ecart1 10000 45 20/ecart1 10000 45 21/' 's/10000 < x/10001 < x/g; s/10000 = x/10001 = x/g'; do
    sed "$faute" "$module" > "$tmp/Erreur.lean"
    if lean "$tmp/Erreur.lean" > "$tmp/rejet"; then exit 1; fi
    grep -q 'error:' "$tmp/rejet"
done
for phrase in '' 'Число x менше за число y.' 'Число x плюс число 1 більше за число 4.' \
    'Число x не менше за число 10000.' 'Число x дорівнює число 4.' '#eval 1'; do
    echo "$phrase" > "$b"
    refus
done
printf 'a\0b' > "$b"
refus
cat "$a" "$a" "$a" > "$b"
refus

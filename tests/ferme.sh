#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
controle() {
    printf '%s\n' "$1" > "$tmp/texte"
    "$app" ferme proposer < "$tmp/texte" > "$tmp/candidat"
    "$app" ferme verifier "$tmp/candidat" < "$tmp/texte" > "$tmp/Ferme.lean"
    test "$(lean -DwarningAsError=true "$tmp/Ferme.lean")" = "$2"
    "$app" ferme auto < "$tmp/texte" > "$tmp/Auto.lean"
    cmp "$tmp/Ferme.lean" "$tmp/Auto.lean"
    "$app" semantique --auto < "$tmp/texte" > "$tmp/Lecture.lean"
    cmp "$tmp/Ferme.lean" "$tmp/Lecture.lean"
}
refus() {
    if "$app" ferme verifier "$tmp/candidat" < "$tmp/texte" > "$tmp/sortie" 2> "$tmp/log"; then exit 1; fi
    test ! -s "$tmp/sortie"
}
controle 'Фермер Петро має 45 тварин на своїй фермі, всі вони або кози, або качки. У нього вдвічі більше кіз, ніж качок. Скільки ніг у тварин разом?' 150
controle 'Фермер Іван має 40 тварин на своїй фермі, всі або гуси, або кролі. У нього втричі більше гусей, ніж кролів. Скільки ніг у тварин разом?' 100
controle 'На фермі є 20 тварин, всі або корови, або кури. Вони мають у цілому 70 ніг. Скільки з цих тварин є коровами?' 15
# Deux classes de même effectif donnent le même nombre. Changer la cible
# doit néanmoins invalider la proposition.
controle 'На фермі є 20 тварин, всі або кури, або корови. Вони мають у цілому 60 ніг. Скільки з цих тварин є курми?' 10
cp "$tmp/candidat" "$tmp/reference"
for faute in 's/курей/корів/' 's/60/62/' 's/кури/гуси/' 's/$/ #eval 10/'; do
    sed "$faute" "$tmp/reference" > "$tmp/candidat"
    refus
done
cp "$tmp/reference" "$tmp/candidat"
cp "$tmp/texte" "$tmp/reference"
for faute in 's/60/61/' 's/60/90/' 's/корови/качки/' 's/всі/не всі/' 's/$/ Додай 1./'; do
    sed "$faute" "$tmp/reference" > "$tmp/texte"
    refus
done
printf 'a\0b' > "$tmp/texte"
refus

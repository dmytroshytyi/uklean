#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
programme=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM

question() {
    awk -F '\t' -v n="$1" '$1 == n {print $2; exit}' exemples/cahier.tsv
}

compiler() {
    "$programme" semantique --auto --cahier > "$tmp/module" 2> "$tmp/log" || {
        cat "$tmp/log" >&2
        exit 1
    }
}

refuser() {
    attendu=$1
    shift
    code=0
    "$programme" semantique "$@" > "$tmp/module" 2> "$tmp/log" || code=$?
    test "$code" = "$attendu"
    test ! -s "$tmp/module"
}

# Le numéro désigne le choix du sondage. Un commentaire, une commande
# ou un identifiant sans chiffre ne peuvent pas prendre sa place.
question 761 | "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -q '^def solution : Rat := ((16 : Rat) / 1)' "$tmp/module"
question 761 | sed 's/#7/#eval/' | refuser 2 --auto
question 761 | sed 's/#7/# 7/' | refuser 2 --auto
question 761 | sed 's/#7/#2/' | refuser 2 --auto
question 761 | sed 's/#7/#7 #/' | refuser 2 --auto
printf '%s\n' 'Обчисли 2 + 3. #7' | refuser 2 --auto

# La lecture libre prévaut même si le texte appartient au cahier.
question 1 | compiler
grep -q 'Relation entre grandeurs' "$tmp/log"
grep -q 'theorem resultat : solution = 18 ' "$tmp/module"

# La ration du troupeau passe aussi par la lecture libre.
question 5 | compiler
grep -q 'Relation entre grandeurs' "$tmp/log"
grep -Fq 'def solution : Rat := ((20 : Rat) / 1)' "$tmp/module"
question 5 | sed 's/15/16/' | compiler
grep -q 'Relation entre grandeurs' "$tmp/log"
grep -Fq 'def solution : Rat := ((19 : Rat) / 1)' "$tmp/module"

# La portion et sa variante se calculent désormais sans annotation.
question 44 | compiler
grep -q 'Relation entre grandeurs' "$tmp/log"
grep -Fq 'def solution : Rat := ((48 : Rat) / 1)' "$tmp/module"
question 44 | sed 's/1800/1850/' | compiler
grep -q 'Relation entre grandeurs' "$tmp/log"
grep -Fq 'def solution : Rat := ((36 : Rat) / 1)' "$tmp/module"

# La vente laisse la base de la fraction ouverte. Seul le texte exact
# peut recevoir la lecture du cahier, sur demande explicite.
question 1162 | compiler
grep -q 'Cahier ukrainien, exercice 1162\.' "$tmp/log"
grep -q 'theorem resultat : solution = 170 ' "$tmp/module"
question 1162 | refuser 3 --auto
question 1162 | sed 's/80/88/' | refuser 3 --auto --cahier
question 1162 | refuser 5 --auto --cahier --vesum "$tmp/absent"
question 1162 | refuser 2 --cahier

# L’absence de donnée donne deux témoins. Une contradiction se vérifie dans Lean.
for n in 513 975; do
    question "$n" | "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
    grep -q '^theorem deuxPossibilites' "$tmp/module"
    grep -q 'Relation entre grandeurs' "$tmp/log"
done
question 513 | compiler
grep -q 'Diagnostic du cahier (incomplet)' "$tmp/log"
grep -q '^theorem deuxPossibilites' "$tmp/module"
question 291 | compiler
grep -q 'Diagnostic du cahier (contradictoire)' "$tmp/log"
grep -q '^theorem controle : compatible = false ' "$tmp/module"
question 183 | compiler
grep -q 'decide (valeur = 0)' "$tmp/module"
question 19 | compiler
grep -q 'Diagnostic du cahier (corrigé)' "$tmp/log"
grep -q 'theorem resultat : solution = 42 / 5 ' "$tmp/module"
printf 'Lectures du cahier et priorité des règles vérifiées.\n'

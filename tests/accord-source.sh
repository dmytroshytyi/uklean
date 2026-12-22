#!/bin/sh
# Author : Dmytro Shytyi , date 22:12:2026
set -eu
app=${1:-build/uklean}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
# Le destinataire utilise seulement le vérificateur de son dépôt.
independant() (
    export UKLEAN_DEMANDE="$tmp/source" UKLEAN_CANDIDAT="$tmp/candidat"
    unset UKLEAN_DECISION
    if test "$#" = 1; then export UKLEAN_DECISION="$1"; fi
    lean -DwarningAsError=true build/ControleAccord.lean
)
garantir() {
    "$app" politique garantir "$tmp/source" "$tmp/candidat" "$@" > "$tmp/Accord.lean"
    independant "$@"
    lean -DwarningAsError=true --run "$tmp/Accord.lean" "$tmp/source" "$tmp/candidat" "$@"
}
refuser() {
    code=0
    "$app" politique garantir "$tmp/source" "$tmp/candidat" "$@" > "$tmp/vide" 2> "$tmp/log" || code=$?
    if independant "$@" > "$tmp/second" 2>&1; then exit 1; fi
    grep -q 'error:' "$tmp/second"
    case $code in 2|4) test ! -s "$tmp/vide" ;; *) cat "$tmp/log"; exit 1 ;; esac
}
texte='Пропусти пакет IPv4, якщо TTL > 1 і довжина від 20 до 1500 байтів'
printf '%s включно.\r\n' "$texte" > "$tmp/source"
"$app" politique proposer < "$tmp/source" > "$tmp/candidat"
garantir
cp "$tmp/candidat" "$tmp/inclus"
cp "$tmp/candidat" "$tmp/source"
garantir
printf '%s.\n' "$texte" > "$tmp/source"
refuser
for choix in oui non; do
    "$app" politique choisir "$choix" < "$tmp/source" > "$tmp/recu"
    if test "$choix" = non; then
        refuser "$tmp/recu"
        sed 's/1500/1499/' "$tmp/inclus" > "$tmp/candidat"
    fi
    garantir "$tmp/recu"
    sed 's/2 1500/2 1499/' "$tmp/recu" > "$tmp/faux"
    if lean --run "$tmp/Accord.lean" "$tmp/source" "$tmp/candidat" "$tmp/faux" 2>/dev/null; then exit 1; fi
    refuser "$tmp/faux"
done
printf '%s включно.\n' "$texte" > "$tmp/source"
refuser
cp "$tmp/inclus" "$tmp/candidat"
refuser "$tmp/recu"
printf '%s і порт 443.\n' "$texte" > "$tmp/source"
refuser
printf '%s включно.\n' "$texte" > "$tmp/source"
printf '#eval 7\n' >> "$tmp/candidat"
refuser
printf '\0' >> "$tmp/source"
refuser
echo 'Consigne, candidat, décisions et refus vérifiés.'

# Chaque témoin doit rester valable quelle que soit l’autre réponse.
printf '%s\n' 'Прийми пакет IPv4 з TTL від 2 до 10 та довжиною від 20 до 1500 байтів.' > "$tmp/source"
for longueur in oui non; do
    for ttl in oui non; do
        t=10
        b=1500
        if test "$longueur" = non; then b=1499; fi
        if test "$ttl" = non; then t=9; fi
        "$app" politique choisir "$longueur,$ttl" < "$tmp/source" > "$tmp/recu"
        printf 'Прийняти пакет IPv4, якщо TTL від 2 до %s і довжина від 20 до %s байтів.\n' "$t" "$b" > "$tmp/candidat"
        garantir "$tmp/recu"
    done
done
refuser
for substitution in 's/^2 1500$/2 1499/' 's/^10 20$/10 21/' 's/^non,non$/oui,non/' 's/^non,non$/non/'; do
    sed "$substitution" "$tmp/recu" > "$tmp/faux"
    refuser "$tmp/faux"
done
echo 'Les quatre décisions sur deux bornes et les reçus modifiés ont été contrôlés.'

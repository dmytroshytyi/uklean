#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
texte='Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів.'
for fin in '' '\n' '\r\n'; do
    printf '%s%b' "$texte" "$fin" > "$tmp/original"
    "$app" politique attester < "$tmp/original" > "$tmp/Certificat.lean"
    lean -DwarningAsError=true --run "$tmp/Certificat.lean" "$tmp/original"
done
printf '%s\n' "$texte" > "$tmp/modifie"
if lean --run "$tmp/Certificat.lean" "$tmp/modifie" 2> "$tmp/log"; then exit 1; fi
grep -q 'Source différente' "$tmp/log"
for faute in 's/v_zna/v_naz/' 's/"байт"/"байти"/' 's/(10, /(11, /'; do
    sed "/^def analyses /, /^]/$faute" "$tmp/Certificat.lean" > "$tmp/Faute.lean"
    if lean "$tmp/Faute.lean" > "$tmp/log"; then exit 1; fi
    grep -q 'error:' "$tmp/log"
done
for fin in '\r' '\0' '\n\n'; do
    if printf '%s%b' "$texte" "$fin" | "$app" politique attester > "$tmp/log"; then exit 1; fi
    test ! -s "$tmp/log"
done

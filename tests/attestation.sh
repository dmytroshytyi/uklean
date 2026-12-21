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

# Contrôler une attestation de tiers en conservant les deux fichiers
# comme données. Aucune commande du certificat ne doit être exécutée.
export UKLEAN_ORIGINAL="$tmp/original" UKLEAN_CERTIFICAT="$tmp/recu"
controle=build/ControleDonnees.lean
for fin in '' '\n' '\r\n'; do
    printf '%s%b' "$texte" "$fin" > "$UKLEAN_ORIGINAL"
    "$app" politique certificat < "$UKLEAN_ORIGINAL" > "$UKLEAN_CERTIFICAT"
    lean -DwarningAsError=true "$controle"
done
cp "$UKLEAN_CERTIFICAT" "$tmp/reference"
refuser() {
    if lean "$controle" > "$tmp/log" 2>&1; then exit 1; fi
    grep -q 'error:' "$tmp/log"
}
for faute in 's/v_zna/v_naz/' 's/CRLF/LF/' 's/and the length/or the length/' 's/255/254/'; do
    sed "$faute" "$tmp/reference" > "$UKLEAN_CERTIFICAT"
    refuser
done
printf '#eval IO.FS.writeFile "%s/indesirable" "x"\n' "$tmp" > "$UKLEAN_CERTIFICAT"
refuser
test ! -e "$tmp/indesirable"
cp "$tmp/reference" "$UKLEAN_CERTIFICAT"
printf '%s\n' "$texte" > "$UKLEAN_ORIGINAL"
refuser
dd if=/dev/zero of="$UKLEAN_CERTIFICAT" bs=2048 count=1 2>/dev/null
refuser

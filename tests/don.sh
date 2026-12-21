#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
set -eu
app=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
texte='В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?'
printf '%s\n' "$texte" > "$tmp/original"
"$app" semantique --auto < "$tmp/original" > "$tmp/Don.lean"
for fin in '' '\n' '\r\n'; do
    printf '%s%b' "$texte" "$fin" > "$tmp/question"
    test "$("$app" don verifier "$tmp/Don.lean" < "$tmp/question")" = 17
done

refuser() {
    code=0
    "$app" don verifier "$1" < "$2" > "$tmp/sortie" 2> "$tmp/log" || code=$?
    test "$code" = "$3"
    test ! -s "$tmp/sortie"
    test -s "$tmp/log"
}

# Même calcul, mais autre verbe dans le récit fourni séparément.
sed 's/віддала/подарувала/' "$tmp/original" > "$tmp/question"
refuser "$tmp/Don.lean" "$tmp/question" 3
sed 's/віддала/не віддала/' "$tmp/original" > "$tmp/question"
refuser "$tmp/Don.lean" "$tmp/question" 3

# Les modifications du lexique et du vérificateur doivent aussi être détectées.
for faute in 's/"олені", "віддала"/"олені", "не", "віддала"/' \
             's/\.datif, "олені"/.datif, "оксана"/' \
             's/guard (!texte.contains "не")/guard true/' \
             's/12 + 5/12 - 5/' '$d'; do
    sed "$faute" "$tmp/Don.lean" > "$tmp/recu"
    refuser "$tmp/recu" "$tmp/original" 3
done
cp "$tmp/Don.lean" "$tmp/recu"
printf '#eval IO.FS.writeFile "%s/indesirable" "x"\n' "$tmp" >> "$tmp/recu"
refuser "$tmp/recu" "$tmp/original" 3
test ! -e "$tmp/indesirable"
printf '\0' > "$tmp/recu"
refuser "$tmp/recu" "$tmp/original" 3
refuser "$tmp/absent" "$tmp/original" 5
mkfifo "$tmp/tube"
refuser "$tmp/tube" "$tmp/original" 5

# Un module identique reste soumis au contrôle du noyau.
mkdir "$tmp/bin"
printf '#!/bin/sh\necho 17\nexit 1\n' > "$tmp/bin/lean"
chmod +x "$tmp/bin/lean"
PATH="$tmp/bin:$PATH" refuser "$tmp/Don.lean" "$tmp/original" 4
printf 'Certificat du don comparé et validé par Lean.\n'

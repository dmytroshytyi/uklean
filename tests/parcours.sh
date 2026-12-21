#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
# Le binaire doit charger VESUM même sans option.
set -eu
programme=$1
shift
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
head -n 1 tests/attendu.txt > "$tmp/obtenu"
for exemple in exemples/*.txt; do
    nom=$(basename "$exemple" .txt)
    "$programme" "$@" < "$exemple" > "$tmp/$nom.lean"
    grep -q '^theorem valide ' "$tmp/$nom.lean"
    test "$(grep -c '^theorem accord_' "$tmp/$nom.lean")" = 4
    if grep -Eq 'sorry|admit|axiom|unsafe|partial' "$tmp/$nom.lean"; then exit 1; fi
    grep -q '^theorem certificat ' "$tmp/$nom.lean"
    grep -q '^theorem acyclique ' "$tmp/$nom.lean"
    grep -q '^theorem contre_exemple ' "$tmp/$nom.lean"
    grep -E '^def (hypotheses|conclusion)(UK|EN|FR) ' "$tmp/$nom.lean" >> "$tmp/obtenu"
done
head -n 1 "$tmp/borne.lean" | grep -Fxq -- '-- Author : Dmytro Shytyi , date 20:12:2026'
diff -u tests/attendu.txt "$tmp/obtenu"
echo "Cinq triplets et trente définitions vérifiés."
"$programme" --vesum build/dict_corp_vis.txt < exemples/borne.txt > "$tmp/explicite"
cmp "$tmp/explicite" "$tmp/borne.lean"

# La suppression de chaque prémisse de la transitivité admet un contre-exemple.
"$programme" --sonder < exemples/transitivite.txt > "$tmp/sondes.lean"
grep -q 'sans_1 1 0 1 ∧ ¬ hypothesesUK 1 0 1 ∧ ¬ conclusionUK 1 0 1' "$tmp/sondes.lean"
grep -q 'sans_2 0 1 0 ∧ ¬ hypothesesUK 0 1 0 ∧ ¬ conclusionUK 0 1 0' "$tmp/sondes.lean"
sed 's/sans_2 0 1 0/sans_2 0 0 0/' "$tmp/sondes.lean" > "$tmp/Fausse.lean"
if lean "$tmp/Fausse.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'error:' "$tmp/log"

# Un datif en tête ne doit pas échanger le sujet et le complément.
sed '2c\
Якщо натуральному числу y дорівнює натуральне число x, то натуральне число x не більше від натурального числа y.' exemples/egalite.txt > "$tmp/datif"
"$programme" --trace < "$tmp/datif" > "$tmp/datif.lean" 2> "$tmp/log"
grep -q 'Condensation du lexique ukrainien$' "$tmp/log"
grep -q 'натуральний' "$tmp/datif.lean"
for fichier in egalite datif; do
    grep -E '^def (hypotheses|conclusion)UK ' "$tmp/$fichier.lean" > "$tmp/$fichier.def"
done
cmp "$tmp/egalite.def" "$tmp/datif.def"

"$programme" miroir < exemples/cycle.tsv > "$tmp/Cycle.lean"
head -n 1 "$tmp/Cycle.lean" | grep -Fxq -- '-- Author : Dmytro Shytyi , date 20:12:2026'
tail -n +2 exemples/borne.txt | "$programme" > "$tmp/sans"
cmp "$tmp/sans" "$tmp/borne.lean"
grep -q '^theorem acyclique ' "$tmp/Cycle.lean"
sed 's/(0, 1)/(1, 0)/' "$tmp/Cycle.lean" > "$tmp/Inverse.lean"
if lean "$tmp/Inverse.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'error:' "$tmp/log"

# Un cycle ne consomme jamais plus que le nombre de pas demandé.
for n in 0 1 2 128; do
    "$programme" miroir --developper прилад "$n" < exemples/cycle.tsv > "$tmp/m$n"
done
grep -Fxq 'def resultat : List (String × Nat) := [("прилад", 0)]' "$tmp/m0"
grep -Fxq 'def resultat : List (String × Nat) := [("прилад", 0), ("пристрій", 0), ("об’єкт", 1)]' "$tmp/m1"
grep '^def resultat ' "$tmp/m2" > "$tmp/stable"
grep -q 'обладнання' "$tmp/stable"
grep '^def resultat ' "$tmp/m128" | cmp - "$tmp/stable"
sed '/^def resultat /s/"прилад"/"intrus"/' "$tmp/m1" > "$tmp/Mot.lean"
if lean "$tmp/Mot.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'error:' "$tmp/log"

# Un lemme sans sommet doit invalider le certificat de projection.
sed 's/^def lemmes : List String := \[/&"intrus", /' "$tmp/borne.lean" > "$tmp/Orphelin.lean"
if lean "$tmp/Orphelin.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'error:' "$tmp/log"

# Chaque échec doit conserver une sortie vide et produire un diagnostic.
nombre=0
refus() {
    attendu=$1
    shift
    code=0
    "$programme" "$@" > "$tmp/sortie" 2> "$tmp/log" || code=$?
    if [ "$code" -ne "$attendu" ] || [ -s "$tmp/sortie" ] || [ ! -s "$tmp/log" ]; then
        cat "$tmp/log" >&2
        echo "Cas $nombre. Code attendu $attendu, code reçu $code." >&2
        exit 1
    fi
    nombre=$((nombre + 1))
}

sed '2s/від числа/від число/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/числу/число/' exemples/somme.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/Число/Замок/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
grep -q 'Homonymie' "$tmp/log"
sed '2s/Число/Прилад/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
grep -q 'hors du domaine' "$tmp/log"
sed '2s/Число/Натурального число/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/Число/Натуральні число/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '3s/nombre 1/nombre 2/' exemples/borne.txt > "$tmp/f"
refus 3 < "$tmp/f"
grep -q "Désaccord structurel entre l'ukrainien et le français" "$tmp/log"
# Deux contrôles d'accord entre eux ne peuvent remplacer la référence.
sed '3s/nombre 1/nombre 2/;4s/number 1/number 2/' exemples/borne.txt > "$tmp/f"
refus 3 < "$tmp/f"
grep -q "Désaccord structurel entre l'ukrainien et le français" "$tmp/log"
sed '4s/greater/less/' exemples/transitivite.txt > "$tmp/f"
refus 3 < "$tmp/f"
grep -q "Désaccord structurel entre l'ukrainien et l'anglais" "$tmp/log"
sed '4s/not less/less/' exemples/negation.txt > "$tmp/f"
refus 3 < "$tmp/f"
sed 's/число 1/число 0/;s/number 1/number 0/;s/nombre 1/nombre 0/' exemples/borne.txt > "$tmp/f"
refus 4 < "$tmp/f"
sed 's/число y/число x/g;s/числа y/числа x/g;s/nombre y/nombre x/g;s/number y/number x/g' exemples/transitivite.txt > "$tmp/f"
refus 3 < "$tmp/f"
grep -q 'témoin' "$tmp/log"
sed '2s/ x / х /' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/ x / 10000 /' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/ x / 01 /' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed '2s/$/ #eval 1/' exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
sed "s/ x / X /g" exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
printf '\377\n' > "$tmp/f"
refus 2 < "$tmp/f"
printf '\0\n' > "$tmp/f"
refus 2 < "$tmp/f"
printf '%05000d\n' 1 > "$tmp/f"
refus 2 < "$tmp/f"
cat exemples/borne.txt exemples/borne.txt > "$tmp/f"
refus 2 < "$tmp/f"
refus 2 < /dev/null
refus 2 --vesum < exemples/borne.txt
refus 5 --vesum "$tmp/absent" < exemples/borne.txt
printf 'число noun:n:v_naz\nчисло noun:n:v_naz\n' > "$tmp/dico"
refus 5 --vesum "$tmp/dico" < exemples/borne.txt
grep -q 'VESUM' "$tmp/log"
# Le répertoire isolé ne contient aucun dictionnaire par défaut.
ln -s "$(realpath "$programme")" "$tmp/uklean"
cp exemples/borne.txt "$tmp/phrase"
code=0
(cd "$tmp" && ./uklean < phrase > sortie 2> log) || code=$?
test "$code" -eq 5 && test ! -s "$tmp/sortie" || exit 1
grep -q 'VESUM' "$tmp/log"
nombre=$((nombre + 1))
# La table sémantique est obligatoire et une catégorie doit lever le doute.
dico=$(realpath build/dict_corp_vis.txt)
tables=tiers/dict_uk/data/sem
mkdir -p "$tmp/$tables"
verifier_table() {
    code=0
    (cd "$tmp" && ./uklean --vesum "$dico" < phrase > sortie 2> log) || code=$?
    test "$code" -eq "$1" && test ! -s "$tmp/sortie" || exit 1
    grep -q "$2" "$tmp/log"
    nombre=$((nombre + 1))
}
verifier_table 5 'Tables VESUM absentes'
echo 'число,1:quantity:2:quantity,' > "$tmp/$tables/noun.csv"
verifier_table 3 '2 candidats'
# Ces tables partielles contiennent la bonne catégorie. Leur empreinte diffère.
echo 'число,1:quantity,' > "$tmp/$tables/noun.csv"
verifier_table 5 'non conformes.*noun.csv'
cp "$tables/noun.csv" "$tmp/$tables/noun.csv"
echo 'більший,1:size,' > "$tmp/$tables/adj.csv"
verifier_table 5 'non conformes.*adj.csv'
printf 'a\tr\tb"\n' > "$tmp/f"
refus 2 miroir < "$tmp/f"
refus 2 miroir --developper absent 0 < exemples/cycle.tsv
for n in -1 129 1a +1 ""; do
    refus 2 miroir --developper прилад "$n" < exemples/cycle.tsv
done
PATH="$tmp" refus 4 < exemples/borne.txt
ln -s /bin/true "$tmp/lean"
PATH="$tmp" refus 4 < exemples/borne.txt
sed 's/$/\r/' exemples/borne.txt > "$tmp/f"
"$programme" --trace < "$tmp/f" > "$tmp/deux" 2> "$tmp/log"
cmp "$tmp/deux" "$tmp/borne.lean"
grep -q "Règle de référence en ukrainien$" "$tmp/log"
grep -q "Accord du français avec l'ukrainien$" "$tmp/log"
grep -q "Accord de l'anglais avec l'ukrainien$" "$tmp/log"
grep -q 'Publication$' "$tmp/log"
echo "$nombre refus vérifiés. Sortie stable avec CRLF."

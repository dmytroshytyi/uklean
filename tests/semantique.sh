#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
set -eu
programme=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM

poeme=exemples/recits/poeme.txt
livres=exemples/recits/livres.txt
lots=exemples/recits/lots.txt
regles=regles/recits.tsv
acceptes=0
refuses=0

accepter() {
    "$programme" semantique --trace "$@" > "$tmp/module" 2> "$tmp/log" || {
        cat "$tmp/log" >&2
        exit 1
    }
    grep -q '^theorem resultat ' "$tmp/module"
    grep -q '^theorem interpretation ' "$tmp/module"
    test "$(grep -c '^theorem accord_' "$tmp/module")" = 2
    if grep -Eq 'sorry|admit|axiom|unsafe|partial' "$tmp/module"; then exit 1; fi
    acceptes=$((acceptes + 1))
}

refuser() {
    attendu=$1
    shift
    code=0
    "$programme" semantique "$@" > "$tmp/module" 2> "$tmp/log" || code=$?
    if [ "$code" -ne "$attendu" ] || [ -s "$tmp/module" ] || [ ! -s "$tmp/log" ]; then
        cat "$tmp/log" >&2
        echo "Refus $refuses. Code attendu $attendu, code reçu $code." >&2
        exit 1
    fi
    refuses=$((refuses + 1))
}

# La dernière ligne discrimine les deux portées. Lean prouve l'unicité.
accepter < "$poeme"
grep -q '^theorem portee_unique ' "$tmp/module"
grep -q '^theorem carre ' "$tmp/module"
grep -q '^theorem dimensions : 10 \* 10 = 100' "$tmp/module"
grep -q '^  induction n ' "$tmp/module"
grep -q 'selection k .un).length$' "$tmp/module"

# Les nombres fournis à l'exécution diffèrent des deux exemples annotés.
accepter < "$livres"
grep -Fq 'Règle compte, кількість @ #.' "$tmp/log"
grep -q '^def quantite := cumul 5 3 6$' "$tmp/module"
grep -q '^theorem total : quantite = 75' "$tmp/module"
# Une modification limitée à la traduction française invalide sa preuve.
sed '/^def francais /,/^def anglais /s/"livre"/"fenetre"/' "$tmp/module" > "$tmp/Modifie.lean"
if lean "$tmp/Modifie.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'error:' "$tmp/log"
# Même une modification commune aux trois listes doit rompre le lien au calcul.
sed 's/("ajout", "-", 8)/("ajout", "-", 9)/g;s/("total", "-", 75)/("total", "-", 76)/g' "$tmp/module" > "$tmp/Modifie.lean"
if lean "$tmp/Modifie.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -q 'List.map expliciter ukrainien' "$tmp/log"
accepter < "$lots"
grep -Fxq 'def lots : List Nat := [5, 9, 7]' "$tmp/module"
grep -q '^theorem total : quantite = 21' "$tmp/module"

# Ajouter un troisième objet par le seul dictionnaire. Le même patron s'applique.
sed '/^# Une ligne/i\
objet	etoile	зірок	étoiles	star\
trait	зірок	зірка	noun:inanim:p:v_rod' "$regles" > "$tmp/etoiles.tsv"
sed 's/книг/зірок/g;s/livres/étoiles/g;s/Book/Star/g;s/ 5\./ 6./g;s/ 21\./ 22./g' "$lots" > "$tmp/etoiles"
accepter --regles "$tmp/etoiles.tsv" < "$tmp/etoiles"
grep -q 'Objet etoile' "$tmp/log"
grep -q '^theorem total : quantite = 22' "$tmp/module"
sed '/^trait	зірок/d' "$tmp/etoiles.tsv" > "$tmp/sans-trait"
refuser 2 --regles "$tmp/sans-trait" < "$tmp/etoiles"
grep -q 'Analyse ambiguë' "$tmp/log"

# En l'absence de réponse, une convention doit être choisie explicitement.
sed '/^Одне\.$/d;/^Une seule\.$/d;/^One\.$/d' "$poeme" > "$tmp/ouvert"
refuser 3 < "$tmp/ouvert"
grep -q 'Reprise ambiguë' "$tmp/log"
accepter --dernier < "$tmp/ouvert"
grep -q 'Convention explicite' "$tmp/log"
if grep -q '^theorem portee_unique ' "$tmp/module"; then exit 1; fi

# Le même contexte admet aussi une réponse portant sur l'ensemble.
sed 's/^Одне\.$/Я полічив 100./;s/^Une seule\.$/J’ai compté 100./;s/^One\.$/I counted 100./' "$poeme" > "$tmp/tout"
accepter --dernier < "$tmp/tout"
grep -q '^theorem portee_unique ' "$tmp/module"
grep -q 'selection k .tout).length$' "$tmp/module"
sed 's/^Я полічив знову\.$/Я полічив усі вікна./;s/^J’ai recompté\.$/J’ai compté toutes les fenêtres./;s/^I counted again\.$/I counted all the windows./' "$tmp/ouvert" > "$tmp/ensemble"
accepter < "$tmp/ensemble"
grep -q 'decompte k = 100' "$tmp/module"

sed 's/^Я полічив знову\.$/Я полічив лише це вікно./;s/^J’ai recompté\.$/J’ai compté seulement cette fenêtre./;s/^I counted again\.$/I counted only this window./' "$tmp/ouvert" > "$tmp/unique"
accepter < "$tmp/unique"
grep -q 'decompte k = 1 ' "$tmp/module"
sed '/^Ти підійшла/d;/^Tu t’es/d;/^You came/d' "$tmp/unique" > "$tmp/sans-cible"
refuser 3 < "$tmp/sans-cible"
grep -q 'Cible absente' "$tmp/log"

# Un total de un empêche de distinguer les deux lectures, même avec la réponse.
sed -n '2p;8,11p;17,20p;26,28p' "$poeme" > "$tmp/egalite"
refuser 3 --dernier < "$tmp/egalite"
grep -q 'Deux portées' "$tmp/log"
sed 's/100/2/g' "$tmp/tout" > "$tmp/aucune"
refuser 3 --dernier < "$tmp/aucune"
grep -q 'Aucune portée' "$tmp/log"

# Même une erreur commune aux trois langues doit échouer dans Lean.
sed 's/75/76/g' "$livres" > "$tmp/faux"
refuser 4 < "$tmp/faux"
grep -q 'Vérification Lean refusée' "$tmp/log"
sed 's/11/12/g' "$livres" > "$tmp/pas"
refuser 3 < "$tmp/pas"
grep -q 'Progression invalide' "$tmp/log"
sed 's/Book count/Window count/' "$lots" > "$tmp/objet"
refuser 3 < "$tmp/objet"
grep -q 'Désaccord' "$tmp/log"
sed 's/^Puis 9/Puis 8/' "$lots" > "$tmp/traduction"
refuser 3 < "$tmp/traduction"
grep -q 'Désaccord' "$tmp/log"
sed 's/Десять на десять/Десять на 9/' "$poeme" > "$tmp/rectangle"
refuser 2 < "$tmp/rectangle"
sed 's/Кількість книг 5/Кількість книг 05/' "$lots" > "$tmp/zero"
refuser 2 < "$tmp/zero"
sed 's/книг 5/книг одне/;s/livres 5/livres une/;s/count 5/count one/;s/21/17/g' "$lots" > "$tmp/accord"
refuser 2 < "$tmp/accord"
grep -q 'Lecture impossible en ukrainien' "$tmp/log"
printf 'abc.\0\n' > "$tmp/nul"
refuser 2 < "$tmp/nul"
grep -q "octet nul" "$tmp/log"
refuser 5 --vesum "$tmp/absent" < "$poeme"

# Les exemples mal alignés et les règles concurrentes sont refusés.
sed 's/Puis sept\./Encore sept./' "$regles" > "$tmp/decale"
refuser 5 --regles "$tmp/decale" < "$lots"
cp "$regles" "$tmp/concurrence"
sed -n 's/^ajout	/doublon	/p' "$regles" >> "$tmp/concurrence"
refuser 3 --regles "$tmp/concurrence" < "$lots"
grep -q 'Règles concurrentes' "$tmp/log"
printf 'Récits vérifiés, %s acceptations et %s refus attendus.\n' "$acceptes" "$refuses"

# Le mode automatique prépare deux lectures, puis reprend le circuit trilingue.
printf '%s\n' 'Скільки буде 1 + 1 .' |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -Fxq '#eval (1 + 1 : Nat)' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = 2
printf '%s\n' 'У мене було 2 яблука. Мені дали ще 3 яблука. Я з’їв одне яблуко. Скільки залишилося?' |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -Fq 'theorem retrait_3' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = 4
printf '%s\n' '1 + 1' | refuser 5 --auto --vesum "$tmp/absent"
printf '%s\n' '1 + 1' 'Combien font 2 * 1 ?' 'What is 1 + 1?' | refuser 3
printf '%s\n' 'Два плюс два дорівнює трьом.' | refuser 3 --auto
printf '%s\n' '1+1. #eval 4' | refuser 2 --auto
printf '%s\n' 'Calculs, retraits et refus vérifiés.'

# Le nom du propriétaire détermine le stock et la question détermine la projection.
partage=exemples/recits/partage.txt
"$programme" semantique < "$partage" > "$tmp/module" 2> "$tmp/log"
grep -Fxq '#eval (3 + 5 : Nat)' "$tmp/module"
printf '%s\n' 'У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього?' |
    "$programme" semantique --auto > "$tmp/auto" 2> "$tmp/log"
cmp "$tmp/module" "$tmp/auto"
sed 's/Masha has 3 apples, Vasyl has 5 apples/Vasyl has 3 apples, Masha has 5 apples/' "$partage" |
    refuser 3
printf '%s\n' 'У Маші 3 яблука, у Василя 5 груш. Скільки всього?' | refuser 3 --auto
printf '%s\n' 'У Маші 3 яблука, у Василя 5 яблук. Маша віддала 4 яблука. Скільки залишилося?' |
    refuser 3 --auto
# Même solde initial, mêmes objets, bénéficiaires différents.
don() {
    printf 'В Олени було 12 яблук. %s 5 яблук. Скільки яблук тепер має Олена?\n' "$1" |
        "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
    grep -Fxq "def ukrainien : Nat := $2" "$tmp/module"
    grep -Fq 'theorem lecture : Don.verifier original lexique certificat = some ukrainien' "$tmp/module"
    test "$(lean --stdin -DwarningAsError=true < "$tmp/module")" = "$3"
}
don 'Олена віддала Оксані' '12 - 5' 7
don 'Олені віддала Оксана' '12 + 5' 17
# La preuve du calcul seule reste vraie après insertion de la négation.
sed 's/"олені", "віддала"/"олені", "не", "віддала"/' "$tmp/module" > "$tmp/Modifie.lean"
if lean -DwarningAsError=true "$tmp/Modifie.lean" > "$tmp/log" 2>&1; then exit 1; fi
grep -Fq 'Don.verifier original lexique certificat = some ukrainien' "$tmp/log"
grep -Fxq 'Refus' "$tmp/log"
if grep -Fxq '17' "$tmp/log"; then exit 1; fi
printf '%s\n' 'В Олени було 12 яблук. Олені не віддала Оксана 5 яблук. Скільки яблук тепер має Олена?' |
    refuser 3 --auto
printf '%s\n' 'В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Оксана?' |
    refuser 3 --auto
printf 'Stocks et propriétaires vérifiés.\n'

# L’original peut comporter un complément de temps, un adjectif ou une incise.
"$programme" semantique --auto < exemples/recits/prose.txt > "$tmp/module" 2> "$tmp/log"
grep -Fxq '#eval (25 + 6 : Nat)' "$tmp/module"
printf '%s\n' 'На склад доставили шість ящиків, по вісім пляшок у кожному. Скільки всього пляшок доставили?' |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -Fxq 'def etapes : List (Bool × Nat) := [(false, 6 * 8)]' "$tmp/module"
test "$(lean --stdin -DwarningAsError=true < "$tmp/module")" = 48
printf '%s\n' 'У класі 17 учнів. Їх поділили порівну на 3 групи. Скільки учнів у кожній групі?' | refuser 3 --auto
printf '%s\n' 'У Марка було 6 олівців, а в Інни 2. Марко віддав Інні 3 олівці. Скільки олівців тепер у них обох разом?' |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -Fxq '#eval (6 + 2 - 3 + 3 : Int)' "$tmp/module"
# Reprendre un cas par famille dans le binaire natif, y compris sous les assainisseurs.
printf '%s\n' 'Знайди 3/4 від 60.' | refuser 5 --auto --vesum "$tmp/absent"
for serie in ages tarifs proportions parts ventes comparaisons achats durees groupes moyennes mesures ecole egalites dimensions divisibilite situations paraphrases reformuler reseau transferts repartition cadences commerce repetitions definitions conversions poids generalisation; do
    ligne=$(awk -F '\t' '$1 ~ /^[0-9]/ && NF == 2 {print; exit}' "tests/$serie.tsv")
    attendu=$(printf '%s' "$ligne" | cut -f1)
    printf '%s\n' "$ligne" | cut -f2 | "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
    test "$(lean --stdin < "$tmp/module")" = "$attendu"
done
printf 'Lecture automatique de la prose vérifiée.\n'

# Le texte original reste une chaîne même s'il ressemble à une commande.
printf '%s\n' 'Кіт спить. Я читаю книжку.' '" #eval 888' |
    "$programme" texte > "$tmp/module" 2> "$tmp/log"
grep -Fq 'theorem restitution ' "$tmp/module"
grep -Fq 'r "кіт" "спати" none' "$tmp/module"
grep -Fq '("читаю", "читати", "v")' "$tmp/module"
test "$(grep -c '^#eval' "$tmp/module")" = 1
printf 'Lecture du texte libre vérifiée.\n'

# Le même champ et la même commande acceptent aussi une demande de modèle.
"$programme" semantique --auto < exemples/recits/ipv4.txt > "$tmp/module" 2> "$tmp/log"
cmp lean/IPv4.lean "$tmp/module"
printf '%s\n' 'Побудуй модель IPv4 з TTL 10.' |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
test "$(lean --stdin < "$tmp/module")" = 9
printf '%s\n' 'Побудуй модель IPv6.' | refuser 3 --auto
printf '%s\n' 'Змоделюй IPv4 з TTL 256.' | refuser 3 --auto
printf 'Modèle IPv4 vérifié dans la saisie ordinaire.\n'
"$programme" semantique --auto < exemples/recits/automate.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem traceVerifiee' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = 2
"$programme" semantique --auto < exemples/recits/paquet.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem surete' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = 8
"$programme" semantique --auto < exemples/recits/synthese.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem exemple1_3' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = 13
"$programme" semantique --auto < exemples/recits/ambiguite.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem ambiguite' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = "$(printf '13\n14')"
"$programme" semantique --auto < exemples/recits/contraintes.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem nonUnicite' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = "$(printf '0\n1')"

# La lecture automatique conserve la portée et vérifie les règles du texte.
"$programme" semantique --auto < exemples/recits/trajet.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem conservation' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = "$(printf '0\n1\n1')"
"$programme" semantique --auto < exemples/recits/discours.txt > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem deductionsValides' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = "affirmé"
sed 's/Марія читає книжку. //' exemples/recits/discours.txt |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
test "$(lean --stdin < "$tmp/module")" = "ouvert"

# Le nom de l'entité change à chaque passage. Seul un fait introduit
# dans le texte autorise une réponse. Une question reste une demande.
identifiant="rx$$"
printf 'Робот %s працює. Робот tx27 не працює. Хто працює?\n' "$identifiant" |
    "$programme" semantique --auto > "$tmp/module" 2> "$tmp/log"
grep -q 'theorem candidatsAlignes' "$tmp/module"
test "$(lean --stdin < "$tmp/module")" = "робот $identifiant = affirmé / робот tx27 = nié"
sed '/^def statutPropose/s/affirmé/nié/' "$tmp/module" > "$tmp/modifie"
if lean --stdin < "$tmp/modifie" > "$tmp/log" 2>&1; then
    echo "Réponse modifiée acceptée." >&2
    exit 1
fi
grep -q 'Désaccord sur la déduction' "$tmp/log"

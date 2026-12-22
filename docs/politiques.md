<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Une règle de réception IPv4

uklean | Auteur — Dmytro Shytyi

Le filtre porte sur deux champs de l’en-tête. Le TTL va de 0 à 255 et la
longueur totale de 0 à 65 535 octets. Les intervalles incluent leurs bornes.
Une règle de filtrage ne décrit pas à elle seule un routeur.

Après `make vesum` et `make build/uklean`, essayer la règle suivante.

```sh
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів.' > build/v1.txt
build/uklean semantique --auto < build/v1.txt > build/Regle.lean
lean build/Regle.lean
build/uklean politique traduire < build/v1.txt
make test-politique
```

La commande de traduction accepte une ligne dans chacune des trois
langues ou une définition littérale de la forme
`def politique : Politique := ⟨2, 255, 20, 1500⟩`. Les quatre écritures
produisent le même arbre. Un terme Lean quelconque, du code ajouté ou un
intervalle vide provoque un refus. Le texte fourni ne s’exécute jamais.
L’entrée ukrainienne est la référence pour la vérification.

## Vérifier la lecture

Le certificat conserve la ligne ukrainienne octet par octet. Une fin de
ligne LF ou CRLF sert de séparateur. Lean relit les nombres et la grammaire,
puis vérifie l’unicité de l’arbre et les deux traductions. Le moteur consulte
les index VESUM pour le verbe, le complément, le sujet et l’unité. Lean
contrôle les formes, les lemmes et les rôles écrits dans le certificat
contre les quatre entrées de référence de cette grammaire.

Le lecteur doit encore contrôler que la ligne certifiée correspond à son
fichier et que le vérificateur est intact. La construction des index et
la source linguistique de ces quatre entrées restent de confiance.

## Comparer deux versions

Le premier fichier est la référence. Dans le second, on relève le TTL minimal
de 2 à 3.

```sh
sed 's/від 2 до/від 3 до/' build/v1.txt > build/v2.txt
build/uklean politique comparer build/v1.txt build/v2.txt > build/Delta.lean
lean build/Delta.lean
```

Lean établit que tout couple accepté par v2 l’est aussi par v1. Le couple
(2, 20) montre que la réciproque est fausse. Le calcul du témoin examine les
bornes des deux rectangles. Lean vérifie son appartenance à la différence
et sa minimalité pour tous les TTL, puis toutes les longueurs à TTL égal.

| Résultat | Ce que contient le module |
| --- | --- |
| Équivalence | Les deux implications |
| Raffinement strict de v1 par v2 | L’inclusion de v2 dans v1 et le premier couple perdu |
| Élargissement | L’inclusion inverse et le premier couple ajouté |
| Incomparabilité | Un minimum dans chaque sens et le premier écart global |

Sans chemin, `comparer` lit deux lignes ukrainiennes sur l’entrée standard.
Le domaine est celui des champs bruts. Une longueur inférieure à 20 ne
décrit aucun datagramme complet. Le filtre ci-dessous vérifie en plus
la structure de l’en-tête.

## Préciser une borne ambiguë

Dans la phrase contrôlée du début, les deux intervalles sont fermés par
définition. Dans la prose suivante, « до 1500 » permet deux lectures.

```sh
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL > 1 і довжина від 20 до 1500 байтів.' > build/demande.txt
build/uklean politique question < build/demande.txt > build/Question.lean
python3 scripts/clarifier.py build/demande.txt > build/question.html
```

> Чи прийняти пакет IPv4 з TTL = 2 і довжиною 1500 байт? (так/ні)

Ouvrir la page locale. Chaque réponse télécharge une décision que l’on
peut fournir à `rejouer`. La page contient la consigne et les deux
lectures. Elle fonctionne sans réseau. En ligne de commande, choisir
`oui` pour inclure 1 500, ou `non` pour limiter la longueur à 1 499.

```sh
build/uklean politique choisir non < build/demande.txt > build/decision.txt
build/uklean politique rejouer build/decision.txt < build/demande.txt > build/Choix.lean
lean build/Choix.lean
```

La décision est locale et modifiable. La relecture recalcule les deux
phrases, le témoin et son orientation. Un changement de consigne, de borne
ou de témoin invalide le fichier. Le dernier mot enregistre le choix humain.
Changer ce mot revient à changer de réponse. Le fichier ne prouve pas
l’identité du signataire.

Deux plafonds indépendants donnent quatre lectures possibles. Le lecteur
compare d’abord les longueurs au TTL minimal, puis les TTL à la longueur
minimale. Lean vérifie que chaque question sépare les quatre lectures en
deux paires, quelle que soit la réponse à l’autre question.

```sh
printf '%s\n' 'Прийми пакет IPv4 з TTL від 2 до 10 та довжиною від 20 до 1500 байтів.' > build/deux.txt
build/uklean politique question < build/deux.txt > build/Questions.lean
build/uklean politique choisir oui,non < build/deux.txt > build/deux.choix
build/uklean politique rejouer build/deux.choix < build/deux.txt > build/Reponse.lean
```

La première réponse inclut 1 500 octets. La seconde exclut le TTL 10.
La page locale propose les quatre combinaisons dans cet ordre. Une réponse
incomplète, une lecture vide ou un témoin modifié interrompt le traitement.
La syntaxe canonique du début conserve ses intervalles fermés.
En mode `semantique --auto`, une consigne commençant par
« Прийняти пакет IPv4, » à préciser donne les questions sur la sortie
d’erreur et le code 3. Aucun choix n’est publié.

## Soumettre une reformulation

```sh
sed 's/байтів\./байтів включно./' build/demande.txt > build/explicite.txt
build/uklean politique proposer < build/explicite.txt > build/proposition.txt
build/uklean politique verifier build/explicite.txt build/proposition.txt > build/Accord.lean
```

Le proposeur accepte certaines comparaisons, des intervalles et des
conjonctions. Les deux champs sont obligatoires. Les limites absentes
prennent les extrémités du domaine du champ. L’outil refuse un reste
inexpliqué, une disjonction ou une intersection vide. On peut remplacer
la proposition par celle d’un autre outil. Le vérificateur la compare
exactement à la lecture unique du lecteur de consignes.

La formalisation de la prose libre reste à relire. Le certificat démontre
le sens de la ligne contrôlée. Il ne garantit pas que le lecteur
heuristique a compris l’intention du rédacteur.

Le [proposeur du cahier](corpus.md#essayer-un-proposeur-externe) soumet deux
familles de problèmes d’âge à un contrôle indépendant dans Lean.

## Extraire et contrôler un filtre C17

```sh
build/uklean politique c < build/v1.txt > build/filtre.c
cc -std=c17 -Wall -Wextra -Werror -c build/filtre.c -o build/filtre.o
build/uklean politique preuve-c < build/v1.txt > build/Filtre.lean
lean --run build/Filtre.lean build/filtre.c
python3 scripts/controler_filtre.py build/v1.txt build/filtre.c
```

La dernière commande reprend directement la ligne ukrainienne et les
deux sources Lean du dépôt. Elle régénère une preuve à partir des octets,
sans appeler uklean ni exécuter un module livré avec le filtre. Elle compare
le fichier C complet au texte produit par Lean. Les fichiers de contrôle du
dépôt et la lecture des fichiers doivent être de confiance.

`bool uklean_accepte(const unsigned char *paquet, size_t taille)` prend
un datagramme sans en-tête de liaison. L’appelant garantit la taille de la
zone lisible. Le filtre rejette le pointeur nul et les tampons de moins de
20 octets, puis lit quatre octets sans allocation ni copie. Il contrôle la
version, l’IHL, la longueur totale en ordre réseau et la politique. Il
tolère le bourrage final. Il ne vérifie ni la somme de contrôle, ni le
contenu des options, ni la validité des fragments du [modèle IPv4](../lean/IPv4.lean).

Lean prouve les bornes des indices, la taille des calculs intermédiaires
et l’équivalence du modèle de lecture avec le prédicat de conformité.
Le contrat ACSL décrit les obligations du C. La preuve Lean porte sur le
modèle. La traduction de ce modèle en syntaxe C, la sémantique du C et
la compilation en code machine restent hors de la preuve. Les tests
compilent et exécutent le C. Ils vérifient également le rejet d’un fichier
altéré.

## Extraire un automate

```sh
build/uklean automate traduire < exemples/recits/automate.txt
build/uklean automate lean < exemples/recits/automate.txt > build/Automate.lean
build/uklean automate c < exemples/recits/automate.txt > build/automate.c
lean --run build/Automate.lean build/automate.c
cc -std=c17 -Wall -Wextra -Werror -c build/automate.c -o build/automate.o
```

Le lecteur ukrainien d’automates fournit les états et les événements.
La documentation indique les numéros et exprime chaque transition en
ukrainien, en français et en anglais. Conserver les noms des événements
évite de changer l’alphabet du protocole.

Appeler `unsigned uklean_transition(unsigned etat, unsigned evenement)`
à partir de l’état 1. Une paire inconnue renvoie 0. Le rejet est définitif.
Lean montre que chaque ligne de la table correspond à une transition et
réciproquement. Il prouve aussi l’accord du modèle numérique avec
l’automate typé pour toute séquence d’événements. La lecture des noms par
le frontal C et l’impression du C restent à contrôler séparément.

## Vérifier la notice de l’automate

```sh
f=exemples/recits/calculatrice.txt
build/uklean automate lean < "$f" > build/Notice.lean
build/uklean automate traduire < "$f" > build/notice.txt
lean --run build/Notice.lean --document build/notice.txt
```

La notice associe à chaque numéro de transition trois phrases et,
le cas échéant, trois indications d’affichage. En ukrainien, le signal
précède la destination. Le français et l’anglais placent la destination
avant le signal. La fonction `Protocole.relire` lit les noms entre
guillemets, contrôle la ponctuation et rétablit les rôles dans chaque
langue. Elle distingue une absence d’affichage d’un résultat nul.

Le théorème `relectureFidele` vérifie la liste complète des transitions
nommées et leurs affichages pour chaque langue. Le contrôle
`--document` compare ensuite les octets de la notice complète, y compris
le titre, les numéros et la règle de rejet, avec le rendu du module.
Les noms et les transitions proviennent du lecteur C17.

## Décrire un automate par ses rôles

![Du texte aux transitions](calculatrice.svg)

Le titre est facultatif. Il sert à reconnaître le nom de la machine, y
compris au génitif ou au datif quand VESUM fournit le lemme. Le lecteur
cherche le départ, puis trois rôles par règle. Il rassemble les mots
qui désignent la source, le signal et la destination. On peut déplacer
ces groupes et la déclaration initiale. Un groupe peut comporter plusieurs
mots. Mettre entre guillemets un nom qui contient une préposition ou
un autre mot de liaison.

Pour chaque signal arithmétique, le compilateur réutilise la grammaire de
calcul. Une opération avec des nombres écrits en lettres est également
possible. Le calcul est associé au signal, indépendamment du nom du protocole.
Lean vérifie la trace et le résultat de la dernière transition. Si plusieurs
règles existent, fournir une séquence pour les exécuter. Sans séquence, la
machine reste au départ. Seule une règle arithmétique unique depuis le départ
donne lieu à une exécution illustrative.

La machine admet 64 règles, 128 événements dans la séquence et moins de
4 096 octets en entrée. Une négation, un choix entre deux destinations ou un
doublon pour un même couple source et signal interrompt la lecture.

## Exécuter un protocole de calculatrice

```text
Змоделюй протокол калькулятор. Початковий стан калькулятору 0. У стані 0 після події 1+1 перейти в стан показу відповіді.
```

```sh
f=exemples/recits/calculatrice.txt
build/uklean semantique --auto < "$f" > build/Calcul.lean
lean build/Calcul.lean
build/uklean automate traduire < "$f"
build/uklean automate lean < "$f" > build/Ecran.lean
build/uklean automate c < "$f" > build/ecran.c
lean --run build/Ecran.lean build/ecran.c
```

Le nom initial « 0 » correspond au premier état interne. L'événement
« 1+1 » déclenche l'affichage. Le compilateur donne un exemple d'exécution
de l'unique règle. Lean vérifie la transition et la valeur 2. Avec « 7+5 »,
la valeur devient 12 et le numéro de l'état d'affichage reste 2.

La déclaration initiale accepte « калькулятора » et « калькулятору ». Une expression
peut employer des entiers, des parenthèses et les quatre opérations.
Une division doit être exacte. Un résultat intermédiaire hors de la plage
des entiers signés de 32 bits interrompt la compilation.

La fonction C17 `uklean_calcul(etat, evenement)` renvoie une structure
contenant l'état suivant et la valeur. Appeler `uklean_calcul(1, 1)`
pour exécuter l'exemple. Le champ `etat` vaut 0 en cas de rejet. Une
valeur affichée égale à zéro reste donc distincte d'un rejet. Une transition
sans expression change uniquement l’état et renvoie aussi 0 dans le champ
numérique. Le type du signal détermine si ce champ a un sens.
L’atelier autonome ouvre toujours un champ vide. Saisir le texte à vérifier.

## Documenter un théorème Lean

```sh
lean -o build/Documenter.olean lean/Documenter.lean
LEAN_PATH=build lean tests/Documenter.lean
```

Dans un module qui importe `Documenter`, appliquer `documenter%` à un
théorème déjà élaboré. La preuve `fidele` exige que l’interprétation de
l’arbre soit égale au type du théorème.

```lean
import Documenter

theorem croissance (x y : Nat) (h : x < y) : x + 1 ≤ y := h
def notice := documenter% croissance
example : notice.arbre.sens [] = (∀ x y : Nat, x < y → x + 1 ≤ y) := notice.fidele
#eval IO.println notice.textes
```

Le fragment couvre les naturels, les sommes, les produits, la soustraction
tronquée à zéro (∸), les comparaisons, les connecteurs logiques et les
quantificateurs sur les naturels. Les variables sont renommées selon
l’ordre de liaison. La profondeur de lecture est limitée à 128. Les
constructions non prises en charge sont refusées. Le champ `relu` contient
la preuve que chaque phrase produite redonne exactement le même arbre.
Le champ `fidele` relie cet arbre à l’énoncé du théorème. Le lecteur
`Documenter.relire` reçoit la langue et une phrase complète. Il refuse
une variable libre, une ponctuation incomplète ou du texte résiduel.
Les trois lectures portent sur la grammaire contrôlée de ce module.
La rédaction d’une traduction libre demande une validation linguistique.

## Comparer des langues différentes

Chaque version peut employer l’une des quatre syntaxes de `traduire`.
Les deux fichiers peuvent utiliser des langues différentes. Après avoir
créé `build/v1.txt` avec l’exemple du début, exécuter les commandes suivantes.

~~~sh
build/uklean politique traduire < build/v1.txt > build/langues.txt
sed -n '3p' build/langues.txt | sed 's/1500/1200/' > build/v2.en.txt
build/uklean politique comparer build/v1.txt build/v2.en.txt > build/Langues.lean
lean build/Langues.lean
~~~

La version anglaise abaisse le plafond à 1 200 octets. Le premier écart
a un TTL de 2 et une longueur de 1 201 octets. Le module conserve les deux
lignes originales, sans la fin de ligne du transport. Dans chaque espace
`Version1` et `Version2`, Lean relit les octets selon la langue indiquée.
La preuve `traduction` relie ce prédicat au texte ukrainien contrôlé avec
les lemmes VESUM. Les deux théorèmes de direction transportent les
inclusions vers les lignes d’origine. Le noyau vérifie aussi l’équivalence
ou la minimalité du premier désaccord sur ces deux lignes.

Le [diagramme UML](comparaison-langues.puml) montre les deux parcours.
La syntaxe Lean admise est le littéral à quatre bornes. Le lecteur
n’exécute aucune déclaration fournie dans une version.

Le [contrôle de la demande initiale](attestation.md#vérifier-aussi-la-demande-qui-précède-une-proposition)
permet de soumettre un candidat et, en cas d’ambiguïté, son reçu à un
second lecteur écrit en Lean. Le fragment accepté est volontairement
plus étroit que celui de `politique proposer`.

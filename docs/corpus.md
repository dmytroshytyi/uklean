<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Progresser en résolution de problèmes mathématiques en ukrainien

Le lecteur de texte libre, sans les [formules du cahier](cahier.md), a traité les 1 319 énoncés du lot `test` de
[GSM8K ukrainien publié par INSAIT](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr).
Il retrouve **933 réponses de référence sur 1 319** (70,74 %). Le proposeur facultatif porte ce nombre à **937** (71,04 %).
Il donne aussi huit valeurs différentes et deux formules à une inconnue.
L’atelier lit uniquement la saisie. Dans le terminal, l’option `--cahier`
permet de consulter les [annotations](cahier.md#vérifier-une-annotation)
pour un énoncé identique. Elle reste désactivée pendant la mesure.

Nous avons [examiné chaque échec](diagnostic.md) pour écrire les règles, puis rejoué le même lot.
Ce diagnostic sert à choisir les prochains travaux. Le [second jeu
de 6 301 exercices](kmit.md) mesure séparément les variantes générées
à partir de constructions scolaires.

## Essayer un proposeur externe

Après un refus, on peut soumettre une lecture structurée à un second
contrôle. Cette option est désactivée par défaut. Le proposeur d’exemple
lit uniquement la question. Il reconnaît deux familles de problèmes d’âge
et fournit un nom, deux entiers positifs, une règle et une phrase de calcul.
Le JSON ne contient ni preuve ni code à exécuter.

```sh
awk -F '\t' '$1 == 596 {print $2}' exemples/cahier.tsv > build/question.txt
python3 scripts/proposer.py < build/question.txt > build/candidat.json
python3 scripts/verifier_proposition.py build/question.txt build/candidat.json > build/Age.lean
lean build/Age.lean
```

Dans la question 596, l’âge actuel est le double de l’âge d’il y a cinq
ans. L’âge recherché est celui que la personne aura dans trois ans.
Un proposeur peut soumettre le fichier suivant.

```json
{"regle":"doublePasse","nom":"Джеррі","x":5,"y":3,"calcul":"Обчисли 2 * 5 + 3."}
```

La même vérification est disponible directement dans le binaire C17.

```sh
build/uklean proposition doublePasse Джеррі 5 3 'Обчисли 2 * 5 + 3.' < build/question.txt > build/Age.lean
```

L'adaptateur JSON contrôle les clés, les doublons et les types. Le binaire
contrôle lui-même la règle, le nom ukrainien de 2 à 40 lettres, les deux
entiers de 1 à 9 999 et la forme du calcul. La question contient au plus
512 octets, hors éventuelle fin de ligne LF ou CRLF. Le parseur C analyse
le calcul sans consulter le cahier. Le modèle de preuve est incorporé au
binaire à la compilation. [Lean](../lean/Proposition.lean) vérifie que
le modèle reconstruit les octets de la question et de la proposition, puis
prouve l’existence et l’unicité de la réponse. La phrase « Обчисли 10 + 3. »
donne bien 13, mais sa structure ne correspond pas à la règle. Le contrôle
la refuse. La deuxième famille, `tripleFutur`, calcule le délai avant que l’âge
actuel soit triplé, à partir de l’âge prévu dans un nombre d’années donné.

Pour répéter les deux mesures avec les dépendances de `make test-corpus`
et le compilateur natif construit, lancer les commandes suivantes.

```sh
make test-corpus
python3 -B scripts/evaluer.py --propositions build/corpus-uk/gsm8k.jsonl build/corpus-uk/propositions.jsonl
```

| Mode sur les 1 319 mêmes questions | Réponses exactes | Autre valeur | Variable | Refus | Texte seul |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lecteur autonome | 933 | 8 | 2 | 342 | 34 |
| Lecteur puis proposition après refus | 937 | 8 | 2 | 338 | 34 |

Quatre réponses proviennent du proposeur. Les lignes 596 et 882 portent
sur les âges et donnent 13 et 16. Les lignes 340 et 1318 portent sur les
[effectifs et les proportions](proposition-ferme.md) et donnent 160 et 5.
Le journal les indique par `"origine": "proposition"`. Ces énoncés ont
servi à choisir les familles. Ce gain mesure la couverture du jeu connu.

## Ce qui a changé

| Lecture sans le cahier | [Départ](https://github.com/dmytroshytyi/uklean/commit/193095dd7489b750579a5e0897fddaf3d1c00c94) | [Étape 38](https://github.com/dmytroshytyi/uklean/pull/38) | [Étape 40](https://github.com/dmytroshytyi/uklean/pull/40) | [Étape 42](https://github.com/dmytroshytyi/uklean/pull/42) | Maintenant |
| --- | ---: | ---: | ---: | ---: | ---: |
| Nombre égal à la référence | 2 | 22 | 82 | 421 | 933 |
| Autre nombre | 43 | 0 | 0 | 1 | 8 |
| Formule avec inconnue | 0 | 0 | 0 | 2 | 2 |
| Refus de calcul | 829 | 1 296 | 1 236 | 894 | 342 |
| Analyse du texte sans résultat numérique | 445 | 1 | 1 | 1 | 34 |
| Total | 1 319 | 1 319 | 1 319 | 1 319 | 1 319 |

Le [graphe de discours](semantique.md) conserve les déclarations, les questions et
les conditions reconnues. Les 34 modules de ce type ne comptent pas comme
solutions numériques. Avec les 342 refus, il reste 376 problèmes sans
solution numérique dans cette mesure. Les tests de permutation de phrases
mesurent séparément la stabilité du raisonnement.

Au 307, la boulangerie produit 60 pains et en vend les deux tiers le matin.
Le texte demande de [partager la moitié du reste](bilans.md#partager-un-reste)
entre l'après-midi et le soir. Cela donne 5 pains par période. Le corrigé
répartit les 20 pains restants et attend 10.

Les [comparaisons successives](bilans.md#repérer-la-valeur-comparée)
font apparaître trois désaccords supplémentaires. Le lecteur suit les
[lectures documentées](cahier.md) et conserve les réponses publiées
pour le calcul du score.

| Ligne | Calcul sur le texte | Résultat | Corrigé |
| ---: | --- | ---: | ---: |
| 369 | Trois fois 8 points, moins les 14 derniers points | 10 | 18 |
| 650 | 2 000 mentions multipliées par 70, puis 20 000 de plus | 160 000 | 162 000 |
| 824 | Le premier score de 14 et le second de 14 - 4 - 6 | 18 | 14 |

À la ligne 455, deux
personnes mangent **chacune** quatre pommes par jour pendant trente jours.
Le lecteur calcule `2 * 4 * 30 = 240`. Le corrigé attribue une pomme par
jour à la seconde personne et annonce 150. Cet écart reste visible.

À la ligne 655, le texte demande des dizaines d’œufs. Pour servir trois
demi-œufs à chacun des seize invités, il faut 24 œufs. Deux dizaines
sont insuffisantes. Le lecteur annonce trois dizaines et le corrigé en
attend deux. La mesure conserve la référence originale.

À la ligne 707, la collecte atteint 2 100 dollars en 3 heures. Au même
rythme, les 4 200 dollars manquants demandent **6 heures de plus**. Le
corrigé donne 9 heures, la durée totale. Le test distingue « ще »
(temps restant) de « загалом » (temps total).

À la ligne 1310, les dons sont de 750, 430, 700 et 300 dollars.
Leur somme vaut 2 180. Le corrigé remplace le dernier don par l'écart de
400 dollars et attend 2 280. Les huit écarts avec le corrigé figurent
dans les résultats bruts.

Les lignes 513 et 975 demandent respectivement la longueur du tour et
le salaire horaire. Lean vérifie deux valeurs possibles, même si les
nombres de l’énoncé changent. Le seul passage descriptif (ligne 61)
présente des quantités sans poser de question explicite.
Le comptage des mots reste exclu des réponses mathématiques.

L’égalité numérique peut être fortuite. À la ligne 934, la version initiale
retenait le nombre 15 isolé. Le corrigé combinait quatre opérations pour
aboutir à 15. Le [lecteur de capacité](bilans.md#choisir-un-nombre-entier-de-lots) compte
désormais les 60 boîtes, calcule les 30 tables nécessaires et retire les
15 tables présentes. Les essais modifient le nombre de boîtes initiales
pour distinguer les deux lectures.
Lean vérifie la formule produite. La fidélité de la formule au texte relève
encore de la vérification des règles et des exemples.

### Où les règles fonctionnent

Les numéros commencent à 1 dans le fichier Parquet. Les 22 calculs de
l’étape 38 se répartissent comme suit.

| Famille | Lignes avec résultat exact |
| --- | --- |
| Âge et date de référence | 286, 313, 537, 567, 624, 910, 950, 958, 1129 |
| Prix, remise, dépense ou monnaie | 348, 388, 415, 759, 777, 817, 870, 1035 |
| Proportion à cadence constante | 104, 603, 680 |
| Lots imbriqués | 1044 |
| Variation de stock | 1151 |

Les [lecteurs de parts et de cadences](atelier.md#relier-des-quantités-et-des-unités)
ajoutent 60 réponses à l’étape 40. À la ligne 1, le lecteur retrouve la recette des œufs
vendus. À la ligne 25, il retrouve le prix avant une remise. Les numéros
suivants permettent de contrôler chaque réponse dans le journal.

    1, 2, 4, 15, 25, 37, 51, 80, 97, 105
    135, 137, 143, 181, 191, 224, 234, 270, 277, 306
    371, 377, 382, 385, 389, 402, 464, 475, 489, 496
    502, 514, 556, 566, 583, 647, 656, 677, 699, 719
    762, 766, 774, 788, 835, 891, 899, 979, 1009, 1050
    1108, 1113, 1117, 1202, 1207, 1230, 1233, 1243, 1271, 1294

La question sur les coins d’un appartement relève de la
[géométrie](atelier.md#compter-les-coins-dun-appartement).
Le [jeu de tests géométriques](../tests/geometrie.tsv) la vérifie séparément.

### Composer les comparaisons

Le [lecteur de relations](composition.md) retrouve treize résultats
supplémentaires sur les lignes 122, 127, 209, 223, 383, 493, 509, 538, 633,
866, 1143, 1269 et 1272. Toutes les réponses exactes de la version précédente
sont conservées. La ligne 1310 donne le second écart détaillé ci-dessus.

Le rapport entre deux groupes donne six réponses supplémentaires, aux
lignes 31, 117, 320, 392, 705 et 1145. Le détail des calculs et les tests
figurent dans la [description du partage](composition.md#répartir-selon-un-rapport).

Le [calcul par lots](composition.md#convertir-les-lots-avant-de-compter)
résout onze autres questions, aux lignes 261, 287, 584, 599, 610, 754,
967, 1137, 1149, 1165 et 1299. Les coupures de valeur inconnue restent
sans réponse numérique.

Le [choix du terme de comparaison](composition.md#distinguer-une-période-et-un-total)
ajoute sept réussites, aux lignes 55, 72, 147, 421, 919, 1021 et 1059.
Le lecteur distingue une date déjà mentionnée, le rang d'un groupe
et la somme des apports d'une personne.

### Distinguer une cible et des apports

Le [bilan des quantités](bilans.md) résout treize autres énoncés.
Il s’agit des cas 166, 252, 353, 367, 483, 539, 664, 678, 838, 918, 1114,
1161 et 1238. Les mesures conservent les deux écarts avec le corrigé.

### Relier plusieurs faits

Les [exemples de l’atelier](atelier.md#relier-les-faits) illustrent
le calcul inverse, les transferts et les comparaisons. Les règles suivent
aussi des cadences, des parts et des dépenses sur plusieurs étapes.
À la ligne 966, elles distinguent les sens de déplacement. À la ligne 1148,
elles additionnent les durées de trois lots, chacune avec sa cadence.

## Pistes d’amélioration

Le lecteur relie déjà une production, des retraits et une vente à l’unité.
Pour progresser, on peut suivre chaque quantité au fil du récit. À qui
appartient-elle ? Dans quelle unité est-elle exprimée ? Quelle opération
vient de la modifier ?

| Indice dans le jeu de test | Énoncés | Réponses exactes | Autres cas | Prochaine étape |
| --- | ---: | ---: | ---: | --- |
| Au moins quatre calculs annotés | 493 | 277 | 216 | Conserver les résultats intermédiaires |
| Temps ou durée | 507 | 363 | 144 | Relier la cadence à la durée |
| Comparaison | 454 | 283 | 171 | Identifier le terme de référence |
| Prix ou monnaie | 423 | 310 | 113 | Suivre les achats et les ventes |
| Fraction | 233 | 142 | 91 | Distinguer le tout du reste |
| Pourcentage | 184 | 137 | 47 | Appliquer les taux dans l’ordre |
| Écriture décimale | 131 | 101 | 30 | Garder la valeur exacte et son unité |

Les lignes se recoupent. Le premier indice compte les annotations
`<<...>>` présentes dans le corrigé. Les autres utilisent les motifs
de [evaluer.py](../scripts/evaluer.py) sur la question seule. Ces indices
servent à retrouver les cas à relire. Ils ne déterminent ni la cause exacte
du refus ni le nombre minimal d’opérations nécessaires.

### Sept évolutions à tester

Ces pistes décrivent les prochains contrôles à développer. Chacune peut
être testée en changeant un seul élément du texte.

1. **Suivre les quantités.** Conserver un solde par personne et par objet.
   Un transfert diminue un solde et augmente l’autre de la même quantité.
   Inverser les rôles pour vérifier le sens du transfert.
2. **Relier les unités.** Conserver la quantité produite par unité de temps.
   Convertir la durée dans cette unité avant de multiplier. Exprimer
   la même durée en heures puis en minutes doit donner le même résultat.
3. **Comparer deux quantités.** Conserver la référence, la quantité comparée
   et leur écart. Vérifier le genre et le nombre des noms auxquels peut
   renvoyer un pronom. Si deux lectures subsistent, demander une précision.
4. **Calculer un bénéfice.** Relier chaque vente à son produit, à la quantité
   vendue et à son coût. Déduire les coûts de la recette. Un changement
   de vendeur doit modifier le compte de la bonne personne.
5. **Identifier le tout.** Associer chaque fraction à sa base. Une fraction
   du reste utilise le dernier solde. Une fraction du total initial
   conserve la première valeur.
6. **Composer les taux.** Chaque hausse ou remise s’applique au montant
   courant, sauf autre base explicite. Une hausse suivie d’une remise
   de même taux positif laisse un montant inférieur au montant initial
   lorsque celui-ci est positif et que le taux reste inférieur à 100 %.
7. **Conserver les décimales.** Lire une écriture décimale comme une
   fraction exacte associée à son unité. Une conversion suivie de son
   inverse doit restituer la quantité initiale sans arrondi.

### Vérifier une lecture proposée

Le [proposeur facultatif](#essayer-un-proposeur-externe) fournit des
données. Le lecteur C17 en contrôle les champs. Pour les deux règles
d’âge prises en charge, Lean vérifie la restitution de la question et
l’unicité de la solution du modèle. Pour étendre ce contrôle, modifier
un nom, une quantité ou une relation dans la proposition en conservant
le texte d’origine. Le vérificateur doit refuser ce désaccord.

## Reproduire le diagnostic

Le test est facultatif. Il utilise la page autonome, son moteur C compilé
en WebAssembly et ses index VESUM. Aucun modèle de langue ne participe
au calcul. Prévoir Lean 4.37.1 dans le PATH, curl et Python 3.12.

~~~sh
python3 -m venv build/venv
. build/venv/bin/activate
python3 -m pip install pyarrow==20.0.0 playwright==1.62.0
python3 -m playwright install chromium
make test-corpus
~~~

Si Chromium est déjà installé, définir `CHROMIUM` avec le chemin absolu
de son exécutable. Pour refaire la comparaison depuis un clone avec historique
complet, garder le même environnement.

~~~sh
git show 193095dd7489b750579a5e0897fddaf3d1c00c94:demo/Atelier.html > build/avant.html
python3 scripts/evaluer.py build/corpus-uk/gsm8k.jsonl build/corpus-uk/avant.jsonl --page build/avant.html
~~~

1. [gsm8k.py](../scripts/gsm8k.py) récupère la [révision figée](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr/tree/bb184cdb7b0d7abc91f544bd37a16cc193327a04). Il vérifie l’empreinte SHA-256, le nombre de questions distinctes et l’entier final de chaque corrigé. INSAIT indique la licence Apache 2.0. Les corrigés restent dans `build/`. La colonne des questions figure aussi dans le cahier.
2. Le script ouvre l’atelier vide dans Chromium. Pour une ancienne page, il retire au préalable le cahier intégré. Il bloque les requêtes HTTP et HTTPS, saisit uniquement les questions et lance la compilation. Les identifiants et les corrigés restent hors du navigateur.
3. Chaque module de calcul passe dans Lean. Les modules partagent l’import de Std et ont chacun leur espace de noms. Le script compare les valeurs rationnelles exactes. Il sépare les preuves de non-unicité et les incompatibilités. Une erreur de compilation interrompt le test.
4. Le journal `build/corpus-uk/resultats.jsonl` contient une ligne par question avec son numéro, le statut, le résultat, la cible, la commande Lean et les indices. Pour tester d’autres données, fournir à `scripts/evaluer.py` un fichier JSONL avec les champs `id`, `question` en ukrainien et `answer` entier, puis le chemin du journal.

Pour ajouter une règle, écrire un exemple inédit et un cas voisin qui doit
échouer. Changer les valeurs ou la question et vérifier comment la formule
évolue. Exécuter `make atelier-web`, `make test-atelier`, puis `make test-corpus`.
Conserver les tests synthétiques dans le dépôt et les corrigés externes dans
`build/`.

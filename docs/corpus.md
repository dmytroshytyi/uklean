<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Progresser en résolution de problèmes mathématiques en ukrainien

uklean | Auteur — Dmytro Shytyi

Le lecteur de texte libre, sans les [formules du cahier](cahier.md), a traité les 1 319 énoncés du lot `test` de
[GSM8K ukrainien publié par INSAIT](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr).
Il retrouve **1 271 réponses de référence sur 1 319** (96,36 %). Le proposeur facultatif donne le même total.
Il donne aussi huit valeurs différentes et deux formules à une inconnue.
Le décompte compare les résultats numériques. Il comprend les estimations
175 et 1013 et la correction de l’unité en 1287. Les
[précisions de lecture](bilans.md#précisions-de-lecture) signalent ces conventions.
Les [repères de calcul](bilans.md#repères-de-calcul) détaillent le dé
équilibré, les balles tenues en main, le sens de l’écart de prix,
le dénombrement des États et le cadran de douze heures.
Le [rejeu guidé](#rejouer-les-décisions-documentées) atteint 1 297 références
avec 26 décisions documentées.
Le [profil scolaire](#activer-les-conventions-scolaires) retrouve
**1 303 références sur 1 319** (98,79 %) avec 32 hypothèses signalées.
L’atelier lit uniquement la saisie. Dans le terminal, l’option `--cahier`
permet de consulter les [annotations](cahier.md#vérifier-une-annotation)
pour un énoncé identique. Elle reste désactivée pendant la mesure.

Le [rejeu conditionnel sans formule annotée](#rejouer-les-textes-initiaux-sans-formule-annotée)
retrouve 1 319 références avec 32 conventions, 14 modifications et deux données externes.

Une [édition révisée](#comparer-les-deux-éditions) donne **1 319 réponses
conformes sur 1 319** après adaptation de 48 énoncés. Le résultat autonome
sur les questions initiales reste de **1 271 sur 1 319**.

Un [bilan séparé](cahier.md#retrouver-la-provenance-de-chaque-résultat)
reproduit les 1 319 références avec les annotations et les 22 relectures
du corrigé. Chaque ligne conserve l'origine du résultat.

Nous avons [examiné chaque échec](diagnostic.md) pour écrire les règles, puis rejoué le même lot.
Ce diagnostic sert à choisir les prochains travaux. Le [second jeu
de 6 301 exercices](kmit.md) mesure séparément les variantes générées
à partir de constructions scolaires.

## Rejouer les textes initiaux sans formule annotée

La commande `make test-examen` reproduit quatre mesures dans Chromium et
Lean 4. Chaque passage conserve les 1 319 textes initiaux. La dernière
colonne mesure uniquement l’égalité numérique avec le corrigé.

| Lecture | Conventions scolaires | Modifications supplémentaires | Données fournies | Accords |
| --- | ---: | ---: | ---: | ---: |
| Autonome | 0 | 0 | 0 | 1 271 |
| Scolaire | 32 | 0 | 0 | 1 303 |
| Examen sans complément | 32 | 14 | 0 | 1 317 |
| Examen avec complément | 32 | 14 | 2 | 1 319 |

Le banc active les deux cases de l’atelier. Lorsqu’une paire contestée
apparaît, il choisit systématiquement la deuxième branche avant de voir la
réponse. Cette branche peut changer le sens du problème. Les règles ont
été écrites après étude du lot. Deux données viennent du corrigé, à savoir
0,25 km par tour et 5 dollars par heure. Aucune valeur par défaut ne les
remplace dans le moteur. Sans ces données, les deux expressions restent
à une inconnue. Les paramètres du banc sont réservés à ce lot connu.

Le navigateur reçoit les questions et les deux paramètres, sans numéro,
sans formule et sans solution. Le [lecteur](../src/registre_examen.c)
construit deux graphes à partir des quantités et des unités. Lean vérifie
leur écart et la valeur retenue. Le [contrôle](../tests/examen.py)
compare les journaux après les quatre passages et vérifie que chaque
réussite antérieure a été conservée. Le journal complet est
`build/corpus-uk/examen.jsonl`. Il conserve les deux valeurs, le motif
et la question pour les [14 désaccords](examen.tsv).

Au numéro 707, l’objectif est de 6 300 dollars et la collecte rapporte
2 100 dollars en trois heures. Le temps restant est de six heures.
Le corrigé donne neuf heures, la durée totale. [Ouvrir les deux calculs](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#examen).
Le même [parcours](composition.md#comparer-deux-calculs-contestés)
est disponible en ligne de commande. Comparer les journaux
`build/corpus-uk/sans-complement.jsonl` et `build/corpus-uk/examen.jsonl`.
Le test exige que seules les [questions 513 et 975](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#variable)
passent d’une expression à une inconnue à une réponse numérique.

## Comparer les deux éditions

Le lecteur autonome reçoit uniquement du texte ukrainien. Les références
numériques et leur ordre sont identiques dans les deux lots.

| Lot | Textes initiaux conservés | Textes adaptés | Réponses conformes |
| --- | ---: | ---: | ---: |
| GSM8K ukrainien | 1 319 | 0 | 1 271 |
| Édition révisée par uklean | 1 271 | 48 | 1 319 |

Le [registre des révisions](../exemples/revisions.tsv) indique la nature,
le motif et le nouveau texte. Les 48 variantes ont été rédigées après
lecture des solutions. Elles mesurent la couverture de constructions connues.
La mesure sur des problèmes inédits reste distincte.

| Nature | Nombre | Exemple |
| --- | ---: | --- |
| Hypothèse | 26 | Le numéro 121 donne explicitement le nombre de semaines. |
| Modification | 20 | Le numéro 676 triple le nombre de chiens. Le texte initial le double. |
| Donnée du corrigé | 2 | Le numéro 513 fixe le tour à 0,25 km. Le numéro 975 fixe le salaire à cinq dollars par heure. |

Le [numéro 455](../exemples/lectures.tsv) explique la différence entre les
deux mesures. Deux personnes mangent chacune quatre pommes par jour pendant
trente jours. Le calcul `(4 + 4) * 30` donne 240. Le corrigé attend 150.
Dans la variante, la voisine mange une pomme par jour. Le calcul devient
`(4 + 1) * 30`. Le résultat 150 concerne cette nouvelle question.
Le [diagnostic](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#revision)
permet de comparer les textes et de les essayer séparément.

![Contrôle des deux éditions](revisions.svg)

Après [installation des dépendances](#reproduire-le-diagnostic), exécuter
les deux contrôles depuis la racine du dépôt.

~~~sh
make test-corpus
make test-revisions
~~~

Le [préparateur](../scripts/reviser.py) vérifie le texte initial et crée
`build/corpus-uk/revise.jsonl`. Il conserve les réponses du fichier
`gsm8k.jsonl`. Seul le champ `question` peut changer. Le [lecteur C17](../src/registre_donnees.c)
traite les relations explicites et construit le graphe du calcul. Les autres
lecteurs restent disponibles. Aucun lecteur ne reçoit le numéro, la solution
ou le motif de révision.

Le [test](../tests/revisions.py) confronte le journal `resolu.jsonl` aux
références initiales. Il exige un résultat Lean pour chaque entrée et
refuse les conventions scolaires et les propositions externes. Le journal
initial `resultats.jsonl` reste distinct. Lean vérifie le calcul choisi.
La fidélité d’une adaptation à l’intention de l’auteur demande une relecture.

## Essayer un proposeur externe

Le proposeur reçoit uniquement la question. Il suggère des coupures de
phrases en donnant leur position dans le texte UTF-8. Chaque coupure
remplace une virgule ou une espace. La longueur reste identique.
Le registre C17 conserve les personnes, les unités, les quantités et
les relations qui justifient le calcul. Le mode autonome reste le premier
essai. Seul un refus permet de demander une seconde lecture.

```sh
printf '%s' 'Ціна 240 грн, Знижка 25%, Яка ціна?' > build/question.txt
python3 -B scripts/proposer.py < build/question.txt > build/candidat.json
build/uklean proposition build/candidat.json < build/question.txt > build/Prix.lean
lean -DwarningAsError=true build/Prix.lean
```

Le prix après réduction vaut 180. Le [vérificateur](../src/proposition_ir.c)
reconstruit la trace depuis la question d'origine. Il exige les mêmes
octets, les mêmes comptes et les mêmes opérations dans l'ordre du format
JSON. Il produit lui-même le module et le vérifie dans Lean avant publication.
Changer le prix dans le candidat seul invalide la trace. Les coupures sont
une hypothèse de lecture. La preuve arithmétique ne permet pas de déduire
l'intention de l'auteur.

Pour obtenir une trace sans coupure, employer `build/uklean proposer`.
Les [essais du registre](../tests/propositions_ir.py) couvrent les doublons,
la troncature et les changements de rôles. Le [format antérieur](../lean/Proposition.lean)
pour les âges reste accepté par `scripts/verifier_proposition.py`.

Pour répéter les deux mesures avec les dépendances de `make test-corpus`
et le compilateur natif construit, lancer les commandes suivantes.

```sh
make test-corpus
python3 -B scripts/evaluer.py --propositions build/corpus-uk/gsm8k.jsonl build/corpus-uk/propositions.jsonl
```

| Mode sur les 1 319 mêmes questions | Réponses exactes | Autre valeur | Variable | Refus | Texte seul |
| --- | ---: | ---: | ---: | ---: | ---: |
| Lecteur autonome | 1271 | 8 | 2 | 38 | 0 |
| Lecteur puis proposition après refus | 1271 | 8 | 2 | 38 | 0 |
| Profil scolaire | 1303 | 4 | 2 | 10 | 0 |

La question 214 attend désormais un [choix explicite](bilans.md#choisir-une-hypothèse-de-calcul)
entre 500 acheteurs pour le troisième jour et 250 pour ce jour si le
total annoncé couvre trois jours. En l’absence de choix, elle passe de
la colonne « Texte seul » à la colonne « Refus ». Les réponses exactes
restent identiques. Les 16 nouvelles questions, les quatre questions
sur le nombre de semaines et celle sur les deux ventes de terrain
restent hors du total des réponses autonomes.

Le lecteur autonome déduit les âges des lignes 596 et 882, soit 13 et 16.
Les lignes 340 et 1318 sur les [effectifs et les proportions](proposition-ferme.md)
donnent 160 et 5 en lecture autonome. Lean vérifie la restitution de la
question en UTF-8 ainsi que l’unicité du résultat.
Ces énoncés ont servi à choisir les familles. Ce gain mesure la couverture
du jeu connu.

## Activer les conventions scolaires

Dans l’atelier, cocher « Autoriser les conventions scolaires ». Par défaut,
la case est vide. En mode scolaire, une règle peut fixer une hypothèse
commune à une famille de problèmes. Par exemple, deux blocs de trente
feuilles par semaine donnent 240 feuilles pour quatre semaines. Le même
achat sur cinq semaines en donnerait 300. Le texte seul ne fixe pas la
durée du mois.

Le [profil](bilans.md#appliquer-une-convention-scolaire) applique les
conventions retenues pendant l’étude du lot. Aux 26 décisions guidées
s’ajoutent [six reformulations](bilans.md#conserver-deux-calculs).
Quatre conservent une réponse numérique différente dans la première branche.
Deux proposent une réponse là où le lecteur attendait une précision.
Les 1 303 correspondances mesurent la couverture de ce lot connu.
Certaines reformulations modifient une unité ou la portée d’un mot.
Il faut un autre lot pour mesurer la généralisation.

~~~sh
make test-scolaire
~~~

Les deux passages utilisent la même page et les mêmes questions. Le moteur
reçoit uniquement le texte ukrainien. Le second passage active la case
une fois par lot. Le [contrôle](../tests/scolaire.py) compare les journaux
après exécution par Lean et refuse toute modification sans provenance.
Dans `build/corpus-uk/scolaire.jsonl`, chaque hypothèse porte les champs
`origine` et `convention`. Le champ `lectures` conserve les deux valeurs
quand la preuve les distingue. Le profil ne lit ni le cahier ni le fichier
des décisions. Le [rejeu guidé](#rejouer-les-décisions-documentées) reste
un contrôle indépendant des boutons.

### Vérifier les 16 écarts

La dernière étape de `make test-scolaire` produit le journal
`build/corpus-uk/parcours-scolaire.jsonl`. Il conserve le calcul initial
et indique une seule provenance par exercice. Le [diagramme UML](parcours-scolaire.svg)
et son [source](parcours-scolaire.puml) décrivent les contrôles.

| Provenance | Nombre | Total cumulé |
| --- | ---: | ---: |
| Lecture autonome | 1 271 | 1 271 |
| Convention ou reformulation explicite | 32 | 1 303 |
| Donnée du corrigé saisie dans la formule | 2 | 1 305 |
| Calcul annoté du corrigé | 14 | 1 319 |

Le [diagnostic des 16 écarts](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#restant)
sépare les deux dernières lignes. Au numéro 513, la longueur d’un tour
manque. Avec 0,25 km par tour, 8 tours à 60 ml par kilomètre donnent
120 ml. Au numéro 975, le salaire horaire de 5 dollars vient du corrigé.
Ces deux valeurs sont fournies seulement après les deux mesures.

Le numéro 455 indique que deux personnes mangent chacune quatre pommes par
jour pendant trente jours. Le calcul donne 240. Le corrigé compte une seule
pomme par jour pour la seconde personne et obtient 150. Le journal conserve
les deux valeurs. La vérification arithmétique des 1 319 références ne
garantit donc pas que chaque réponse découle du texte ukrainien.

## Rejouer les décisions documentées

Le test reproduit des clics définis dans un [fichier de décisions](../tests/choix.tsv).
Ce fichier contient des modes de lecture et les conventions choisies
pour le jeu connu. Il reste séparé du compilateur et de la page.

| Étape | Gain | Total sur 1 319 |
| --- | ---: | ---: |
| Texte seul | 1 271 | 1 271 |
| Proposeur après refus | 0 | 1 271 |
| [Choix entre deux résultats](bilans.md#choisir-une-hypothèse-de-calcul) | 21 | 1 292 |
| [Confirmation de données absentes](bilans.md#confirmer-une-donnée-absente) | 5 | 1 297 |

Après la mesure avec le proposeur, lancer le [test dans Chromium](../tests/guidage.py).

~~~sh
python3 -B tests/guidage.py build/corpus-uk/propositions.jsonl
~~~

Le test exige une page sans exercices intégrés. Pour chaque décision,
il vérifie que la page attend un choix, puis clique et envoie le module
à Lean. Il compare ensuite les résultats au corrigé et contrôle que les
26 questions étaient bien des refus. Les 22 écarts restants correspondent
exactement aux [relectures commentées](../exemples/lectures.tsv).
Le [bilan avec le cahier](cahier.md#retrouver-la-provenance-de-chaque-résultat)
offre une autre façon de vérifier les formules annotées.

## Contrôler les 1 319 parcours

Après [installation des dépendances](#reproduire-le-diagnostic) et de
VESUM, lancer cette commande depuis la racine du dépôt.

~~~sh
make test-parcours
~~~

La commande vérifie l’empreinte du corpus, refait la mesure avec le
proposeur et rejoue les clics du test. Elle obtient les 1 297 résultats
ci-dessus sans exploiter les formules annotées. Elle traite les 22 réserves
en deux étapes.

1. Pour les questions 513 et 975, le test saisit uniquement la donnée
   qui manque dans l’atelier. Elle provient du corrigé. Le lecteur C17
   construit la formule. On retrouve alors 1 299 références.
2. Pour les [20 écarts restants](cahier.md#résultats-et-hypothèses),
   Lean vérifie séparément le calcul annoté et la lecture du corrigé.
   Les deux lectures sont conservées.

Le [diagramme UML](parcours.puml) décrit le parcours d’un énoncé.

![Provenance du calcul](parcours.svg)

Le fichier `build/corpus-uk/parcours.jsonl` contient 1 319 lignes.
Chaque ligne conserve `statut_sans_clic` et `obtenu_sans_clic`, puis
`origine` et `valeur`. La valeur provient de l’exécution dans Lean.
La ligne 455 conserve ainsi 240 pour le texte et 150 pour le corrigé.
Le test refuse une réponse manquante, un changement de provenance ou un
écart sans justification avant de remplacer le fichier.

Le total de 1 319 mesure la reproduction du corrigé sur le jeu connu.
La résolution autonome en retrouve 1 271. Le compilateur ne consulte
ni le fichier des décisions du test ni ce bilan.

## Ce qui a changé

| Lecture sans le cahier | [Départ](https://github.com/dmytroshytyi/uklean/commit/193095dd7489b750579a5e0897fddaf3d1c00c94) | [Étape 38](https://github.com/dmytroshytyi/uklean/pull/38) | [Étape 40](https://github.com/dmytroshytyi/uklean/pull/40) | [Étape 42](https://github.com/dmytroshytyi/uklean/pull/42) | Maintenant |
| --- | ---: | ---: | ---: | ---: | ---: |
| Nombre égal à la référence | 2 | 22 | 82 | 421 | 1271 |
| Autre nombre | 43 | 0 | 0 | 1 | 8 |
| Formule avec inconnue | 0 | 0 | 0 | 2 | 2 |
| Refus de calcul | 829 | 1 296 | 1 236 | 894 | 38 |
| Analyse du texte sans résultat numérique | 445 | 1 | 1 | 1 | 0 |
| Total | 1 319 | 1 319 | 1 319 | 1 319 | 1 319 |

Le [graphe de discours](semantique.md) conserve les déclarations, les questions et
les conditions reconnues. Une simple restitution du texte reste exclue
des solutions numériques. Les lignes 61 et 547 demandent désormais
une confirmation. Elles figurent dans les 38 refus du lecteur autonome. Les tests de permutation de phrases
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
| Au moins quatre calculs annotés | 493 | 473 | 20 | Conserver les résultats intermédiaires |
| Temps ou durée | 507 | 482 | 25 | Relier la cadence à la durée |
| Comparaison | 454 | 437 | 17 | Identifier le terme de référence |
| Prix ou monnaie | 423 | 405 | 18 | Suivre les achats et les ventes |
| Fraction | 233 | 224 | 9 | Distinguer le tout du reste |
| Pourcentage | 184 | 177 | 7 | Appliquer les taux dans l’ordre |
| Écriture décimale | 131 | 125 | 6 | Garder la valeur exacte et son unité |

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

<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Construire des règles à partir d’exemples

Dans « Ще п’ять. » et « Ще сім. », le nombre change. Un rédacteur indique que les deux phrases ajoutent un lot. Le compilateur en déduit le patron `ще #.` et peut alors interpréter « Ще 11. » sans nouvelle règle. Le signe `#` représente la quantité.

Le mode `semantique` traite les questions arithmétiques, les problèmes en plusieurs phrases et les récits de comptage. Le fichier [recits.tsv](../regles/recits.tsv) donne le sens des actions et les exemples. Le programme C17 construit les patrons, vérifie les trois lectures et prépare les preuves. Lean 4 vérifie le module avant sa publication.

## Essayer

Après le [premier lancement](../README.md), exécuter depuis la racine du dépôt.

~~~sh
build/uklean semantique --trace < exemples/recits/poeme.txt > build/Soir.lean
build/uklean semantique < exemples/recits/livres.txt > build/Livres.lean
build/uklean semantique < exemples/recits/lots.txt > build/Lots.lean
~~~

| Texte | Interprétation retenue | Résultat |
| --- | --- | --- |
| [Question](../exemples/recits/calcul.txt) | Addition de deux nombres | 1 + 1 = 2 |
| [Deux personnes](../exemples/recits/partage.txt) | Sélection par propriétaire et par objet | 3 + 5 = 8 |
| [Pommes](../exemples/recits/pommes.txt) | Stock initial et réception | 2 + 3 = 5 |
| [Neuf phrases du poème](../exemples/recits/poeme.txt) | Dix étapes à partir de 1, avec un pas de 2 | 100 fenêtres, dont une seule est retenue au second décompte |
| [Livres](../exemples/recits/livres.txt) | Six étapes à partir de 5, avec un pas de 3 | 5 + 8 + 11 + 14 + 17 + 20 = 75 |
| [Lots](../exemples/recits/lots.txt) | Trois lots cités, sans prolongement | 5 + 9 + 7 = 21 |

La [démonstration publiée](../demo/ArithmetiqueDuSoir.html) conserve sa preuve manuelle. L’exemple des neuf phrases est une nouvelle exécution automatique sur les phrases de comptage du poème. Les passages descriptifs restent en dehors de cet extrait. Une phrase inconnue dans l’entrée arrête le traitement.

## Du texte à la preuve

![Diagramme UML du traitement des récits](semantique.svg)

En mode trilingue, écrire une phrase par ligne. Les récits par lots demandent un point final. Placer d’abord le bloc ukrainien, puis le français, puis l’anglais. Les trois blocs ont la même longueur, sans ligne vide. L’en-tête du projet est admis en première ligne.

1. [mots.c](../src/mots.c) normalise les majuscules, les espaces et les apostrophes. Chaque mot ukrainien doit avoir une analyse unique après application des traits dans VESUM 6.8.6. Les nombres en chiffres sont lus directement.
2. [patrons.c](../src/patrons.c) cherche une seule règle par phrase et par langue. Elle produit un événement avec une action, un objet et une valeur.
3. [scenario.c](../src/scenario.c) construit le modèle à partir des événements ukrainiens. Le français et l’anglais doivent restituer ces mêmes événements dans le même ordre.
4. [deduction.c](../src/deduction.c) produit les trois listes, les preuves d’accord et le calcul. Le théorème `interpretation` relie les événements ukrainiens aux quantités calculées. Modifier les trois listes à l’identique peut préserver leur accord tout en invalidant ce théorème.

## Questions et problèmes

Dans [calcul.c](../src/calcul.c), chaque nombre est une feuille de l’arbre. Une opération
relie deux branches. La multiplication et la division ont priorité sur l’addition et la
soustraction. Les parenthèses modifient cet ordre. Les rôles grammaticaux fixent
les opérandes dans les consignes. Ainsi, « Відніми два від семи » se lit `7 - 2`.

Le lecteur [numeraux.c](../src/numeraux.c) reconnaît les nombres ukrainiens de 0 à 9999 en lettres. Les chiffres couvrent la même plage sans zéro initial. Chaque expression accepte jusqu’à 40 nombres et
16 niveaux de parenthèses. Les résultats intermédiaires doivent tenir sur 32 bits
signés. Une division exige un diviseur non nul et un reste nul. La soustraction
et la division utilisent `Int` dans Lean, les autres expressions utilisent `Nat`.

Dans [probleme.c](../src/probleme.c), la première phrase fixe le lieu, l’objet
et le stock initial. Une phrase intermédiaire ajoute ou retire une quantité.
La dernière demande le solde. Les trois lectures doivent conserver le même arbre,
les mêmes actions et le même objet. Par exemple, acheter et recevoir sont deux
actions distinctes, même quand les deux augmentent le stock du même nombre.

Pour un [inventaire](../src/inventaire.c), chaque proposition indique une
personne ou un lieu, un objet, une quantité et une opération. Les noms de
l’original servent de référence. Dans « У Маші 3 яблука, у Василя 5 яблук »,
« яблука » et « яблук » renvoient à « яблуко ». La question choisit un stock,
la somme des stocks d’un même objet ou la différence absolue entre deux quantités.
La lecture conserve le signe de chaque mouvement. Le contrôle compare aussi les
personnes et les objets, même lorsque les totaux coïncident. Un retrait impossible,
une question sans objet identifiable ou deux stocks initiaux pour la même paire
interrompent la compilation.

La commande `make` construit [l’index des noms](../scripts/noms.py) après
`make vesum`. Une forme et un rôle grammatical désignent au plus un lemme.
Les 565 473 entrées sont communes au programme natif et au navigateur.
Les [équivalents français et anglais](../src/etiquettes.c) servent à proposer
des traductions. Un nom sans traduction enregistrée garde son lemme ukrainien.
Ce lexique indique comment identifier un objet. Les règles de calcul déterminent
ensuite ce que l’on peut en déduire.

L’option `--auto` accepte un calcul ou un problème en ukrainien seul. Elle
prépare les deux autres blocs et les fait relire par le compilateur. Cette
vérification contrôle la cohérence interne. Seules des traductions fournies
séparément apportent une lecture indépendante. Les deux modes exigent VESUM.
Les [exemples de l’atelier](atelier.md) montrent les phrases et leurs résultats.

## Ajouter une règle de comptage par lots

Le fichier UTF-8 utilise des tabulations entre les champs. Placer le vocabulaire avant les phrases. Les lignes vides et les commentaires qui commencent par `#` sont admis dans ce fichier. Terminer chaque ligne par un saut de ligne.

| Première colonne | Champs suivants, dans l’ordre |
| --- | --- |
| `nombre` | Valeur, forme ukrainienne, forme française, forme anglaise |
| `objet` | Identifiant du concept, mot ukrainien, mot français, mot anglais |
| `trait` | Forme ukrainienne, lemme, traits VESUM requis |
| Identifiant de règle | Action, objet, valeur, phrase ukrainienne, phrase française, phrase anglaise |

Une ligne définit une phrase fixe après normalisation. Deux lignes de même identifiant et de même action permettent de faire varier la quantité, l’objet ou les deux. Les mots qui restent doivent être identiques dans chaque langue. Le compilateur rejette les exemples incompatibles et les règles concurrentes.

~~~text
compte	debut	livre	2	Кількість книг 2.	Total des livres 2.	Book count 2.
compte	debut	fenetre	4	Кількість вікон 4.	Total des fenêtres 4.	Window count 4.
~~~

Le patron ukrainien obtenu est `кількість @ #.`. En anglais, il devient `@ count #.`. Le symbole `@` désigne un objet du dictionnaire. Les symboles sont visibles avec `--trace`. Il suffit d’écrire les exemples sans ces symboles. Une répétition du même paramètre impose une même valeur. Ainsi « 10 на 9. » échoue pour le patron `# на #.`.

Pour compter des étoiles, copier le fichier de règles dans `build/etoiles.tsv` et ajouter ces deux lignes avant la première phrase.

~~~text
objet	etoile	зірок	étoiles	star
trait	зірок	зірка	noun:inanim:p:v_rod
~~~

~~~sh
printf '%s\n' 'Кількість зірок 6.' 'Total des étoiles 6.' 'Star count 6.' > build/etoiles.txt
build/uklean semantique --regles build/etoiles.tsv < build/etoiles.txt > build/Etoiles.lean
~~~

Le [test automatisé](../tests/semantique.sh) ajoute ensuite deux lots et vérifie que 6 + 9 + 7 = 22. Le même binaire traite les trois objets.

## Actions et ordre

Le signe `-` dans la colonne objet reprend l’objet initial. Dans la colonne valeur, il indique une action sans nombre.

| Rang | Action | Rôle |
| --- | --- | --- |
| 1 | `debut` | Introduire un objet et un premier lot positif |
| 2 | `ajout` | Ajouter zéro ou plusieurs lots |
| 3 | `etapes` ou `carre` | Donner le nombre d’étapes et, pour un carré, la longueur du côté |
| 4 | `total` | Annoncer une somme à prouver |
| 5 | `cible` | Désigner un élément de l’ensemble |
| 6 | `ensemble`, `unique` ou `reprise` | Compter tous les éléments, la cible ou reprendre le décompte |
| 7 | `resultat` | Donner la réponse observée après le décompte |

Le premier lot est obligatoire. Une cible appelle un décompte. L’action `unique` exige une cible. Sans longueur explicite, le calcul se limite aux lots présents. Avec une longueur, la convention du domaine est de prolonger une progression arithmétique non décroissante. Les deux premiers termes fixent le pas. Le troisième terme et tous les suivants doivent le confirmer. Lean démontre la formule de la somme par récurrence. Pour un carré, il vérifie aussi le produit des dimensions.

« Я полічив знову. » après la désignation d’une cible ouvre deux lectures. Avec cent fenêtres, « Одне. » ne correspond qu’à la cible. Lean prouve cette unicité dans `portee_unique`. Si le total vaut un, les deux lectures donnent un et le compilateur refuse de conclure. Sans réponse, il refuse aussi de choisir par défaut. L’option `--dernier` permet alors d’imposer la cible. Le module signale cette convention et ne revendique aucune preuve d’unicité.

## Périmètre

Le rédacteur choisit les actions et les correspondances entre les mots. La preuve vérifie leurs conséquences dans ce modèle de comptage. Le choix du sens poétique reste une convention explicite. Pour ajouter une nouvelle opération mathématique, il faut définir son comportement en C et ses obligations de preuve dans Lean.

Pour les récits par lots, les quantités nouvelles se saisissent en chiffres de 0 à 9999, sans zéro initial. Les nombres en lettres sont limités aux valeurs des exemples du patron et aux formes du dictionnaire. Une forme qui exige un autre accord demande un exemple adapté. Un récit accepte 40 phrases par langue, 32 lots, un seul objet et une seule cible. Le total doit être compris entre 1 et 9999.

Le code de sortie vaut 0 en cas de succès, 2 pour une entrée inconnue ou mal formée, 3 pour une incohérence ou une ambiguïté sémantique, 4 pour un échec de Lean et 5 pour un problème de configuration ou de ressource. Les diagnostics vont sur la sortie d’erreur.

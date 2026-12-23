<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Vérifier les formes ukrainiennes avec VESUM

uklean | Auteur — Dmytro Shytyi

Un lemme est la forme de référence du mot. Par exemple, « числу » a pour
lemme « число ». Dans une phrase où le verbe exige un datif, le compilateur
demande les traits « noun », « n » et « v_dav ». Ils désignent un nom
neutre au datif. Le dictionnaire indique les analyses possibles. La grammaire
fixe le rôle du mot dans la phrase.

## Obtenir le dictionnaire

Le projet [dict_uk](https://github.com/brown-uk/dict_uk#license) de
A. Rysin, V. Starko et l'équipe BrUK publie les données sous
[CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).
Cette licence réserve l'usage des données aux finalités non commerciales.
Vérifier les droits nécessaires avant tout déploiement commercial.
Les outils de génération ont leur propre licence, GPL 3 ou ultérieure.

Depuis la racine du dépôt, sous Linux avec curl, sha256sum et bzip2, lancer
la commande suivante.

```sh
sh scripts/vesum.sh
```

Le script télécharge [VESUM 6.8.6](https://github.com/brown-uk/dict_uk/releases/tag/v6.8.6),
vérifie l'empreinte SHA-256 de l'archive et écrit le résultat dans
`build/dict_corp_vis.txt`. Prévoir 340 Mo libres pour une première installation.
Le fichier obtenu contient 6 970 759 lignes, soit 318 760 984 octets. Vérifier
l'intégrité du fichier après un transfert avec la commande suivante.

```sh
printf '%s  %s\n' bff17035d8f088efc9f059acda38be639bc8462235e80a4d8edbc465e7a5ae11 build/dict_corp_vis.txt | sha256sum --check
```

## Tables de sens obligatoires

Le sous-module `tiers/dict_uk` fournit les tables dans `data/sem`. Lancer la commande suivante depuis la racine du dépôt si les fichiers manquent.

~~~sh
git submodule update --init --recursive --single-branch --depth=1 tiers/dict_uk
~~~

Le compilateur lit `noun.csv` pour le nom « число » et `adj.csv` pour les comparatifs. Il contrôle l'empreinte de chaque table utilisée. Une table tronquée est refusée même si elle contient le mot attendu. L'option `--vesum` change uniquement le chemin de l'export morphologique.

Le lemme « менший » a plusieurs sens. La catégorie `size` permet ici de sélectionner le comparatif de grandeur. La catégorie `quantity` permet de retenir l'emploi quantitatif de « число ». Une catégorie ne suffit pas pour produire une preuve. Les règles du domaine donnent à ces mots leur interprétation sur les entiers naturels.

## Fonctionnement

1. Appeler `vesum_load` avec le chemin du fichier et les formes utiles.
   La fonction trie ces formes et regroupe les doublons. Elle lit le fichier
   une fois et conserve chaque analyse des formes demandées.
2. Utiliser `morpho_candidat` pour parcourir les analyses. Appeler `morpho_count` pour filtrer les analyses par lemme et par traits.
   Zéro indique une absence. Une seule analyse satisfait les contraintes
   quand le résultat vaut un. Plusieurs résultats signalent une ambiguïté.
   Exemple utile, « замок » garde deux lectures au nominatif masculin. Une
   règle qui exige un sens unique doit refuser ce cas.
3. Appeler `morpho_free` pour libérer l'index.

Le lecteur prend en charge le format indenté `dict_corp_vis.txt`. La première
ligne de chaque groupe contient le lemme suivi de ses traits. Deux espaces
annoncent une flexion de ce lemme. Le lecteur ignore les commentaires après
le marqueur `#`. Chaque ligne se termine par LF ou CRLF. Les chaînes sont
comparées octet par octet. Fournir les mots déjà normalisés, dans la casse
attendue. Les traits sont des éléments séparés par des deux-points. Leur
ordre est libre. Les comparaisons portent sur des traits entiers.

L'index accepte entre 1 et 4 096 formes demandées, répétitions comprises,
65 536 analyses retenues au total et 511 octets par ligne, fin de ligne
comprise. Une erreur de structure ou de lecture invalide tout le chargement.
La fonction vesum_load calcule le SHA-256 des octets lus avant de découper
chaque ligne. Elle rejette tout fichier différent de la version publiée,
y compris une coupure entre deux lignes. Une modification légitime de
version exige donc de revoir les empreintes et de rejouer les essais.
La fonction morpho_load sert aux tests du format sur des exemples artificiels.
La grammaire ukrainienne refuse un index non vérifié.

## Index de la lecture libre

La construction de `build/uklean` génère aussi `build/noms.tsv` et
`build/lemmes.tsv` à partir de l’export vérifié. Le premier contient 2 806 533 entrées.
Le rôle `c` conserve le génitif pluriel ambigu sous sa forme originale.
Le rôle `w` associe un instrumental ambigu à ses lemmes possibles.
Le rôle `x` conserve aussi 1 476 candidats de 733 pluriels ambigus après
un nombre tel que deux, trois ou quatre. Ils servent à relier un prix à
un article dans [une commande](bilans.md#relier-deux-formes-du-même-article).
Une recherche par lemme vérifie si le nom de la question figure parmi
ces candidats. Leur ordre ne sert jamais à choisir un sens. Le nominatif, l’accusatif et le datif sont distingués.
Il inclut les adjectifs au nominatif et à l’accusatif, les noms de lieux aux cas utiles,
les adverbes et les formes verbales
impersonnelles en -но et -то. Un mot peut avoir plusieurs rôles.
Le second contient 934 971
formes verbales à lemme unique. Le script [lemmes.py](../scripts/lemmes.py)
conserve séparément 5 386 formes à plusieurs lemmes verbaux pour repérer
un verbe sans choisir de sens. Les marques du présent et du passé permettent
de comparer des sujets de nombre ou de genre différents dans une règle. Le terminal vérifie
la taille et l’empreinte des deux index. La page autonome contient une
copie compressée de ces données dérivées, soumises à la même licence.

Les marques W et 0 du premier index délimitent les prépositions et
conjonctions. Dans l'index des verbes, le même octet que le rôle verbal
encode les accords possibles. Les masques 1, 2 et 4 correspondent aux
trois genres au singulier et 8 au pluriel. La marque 7 réunit les trois
genres. Les marques A à D indiquent la première ou la deuxième personne,
au singulier ou au pluriel. La marque 9 indique un infinitif et 0 exclut
le sujet nominal. Un conflit de flexion conserve le lemme sans conclure.
Le lecteur et les deux index doivent être reconstruits ensemble.

## Tests

```sh
mkdir -p build
cc -std=c17 -Wall -Wextra -Wpedantic -Werror -Isrc tests/morpho.c src/morpho.c -lcrypto -o build/test-morpho
build/test-morpho
build/test-morpho build/dict_corp_vis.txt
```

Le premier lancement utilise des exemples artificiels, dont des entrées
mal formées. Le second contrôle aussi la lecture de l'export complet et les
cas grammaticaux réels.

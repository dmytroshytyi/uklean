<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Quels problèmes ukrainiens restent à résoudre ?

Le lecteur de texte libre, sans les [formules du cahier](cahier.md), a traité les 1 319 énoncés du lot `test` de
[GSM8K ukrainien publié par INSAIT](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr).
Sur ce lot, 22 calculs rendent le nombre de référence. Les 1 297 autres
énoncés restent sans solution numérique. La couverture atteint donc **1,67 %**.

Nous avons consulté les échecs pour écrire les règles, puis rejoué le même lot.
Ce diagnostic sert à choisir les prochains travaux. Une évaluation de la
généralisation demandera un autre lot tenu à l’écart du développement.

## Ce qui a changé

| Issue dans le champ « Texte libre » | [Avant](https://github.com/dmytroshytyi/uklean/commit/193095dd7489b750579a5e0897fddaf3d1c00c94) | Après |
| --- | ---: | ---: |
| Nombre égal à la référence | 2 | 22 |
| Autre nombre | 43 | 0 |
| Refus de calcul | 829 | 1 296 |
| Analyse des mots seule | 445 | 1 |
| Total | 1 319 | 1 319 |

Sur les 43 anciens calculs erronés, 5 donnent maintenant la bonne valeur et
38 sont refusés. Le seul texte encore analysé comme un passage descriptif
(ligne 61) présente des quantités sans poser de question explicite.
Le comptage des mots reste exclu des réponses mathématiques.

L’égalité numérique peut être fortuite. À la ligne 934, la version initiale
retenait le nombre 15 isolé. Le corrigé combinait quatre opérations pour
aboutir à 15. L’atelier refuse désormais cette lecture partielle.
Lean vérifie la formule produite. La fidélité de la formule au texte relève
encore de la vérification des règles et des exemples.

### Où les règles fonctionnent

Les numéros commencent à 1 dans le fichier Parquet. Chaque ligne figure dans
une seule famille de ce tableau, après relecture des 22 calculs.

| Famille | Lignes avec résultat exact |
| --- | --- |
| Âge et date de référence | 286, 313, 537, 567, 624, 910, 950, 958, 1129 |
| Prix, remise, dépense ou monnaie | 348, 388, 415, 759, 777, 817, 870, 1035 |
| Proportion à cadence constante | 104, 603, 680 |
| Lots imbriqués | 1044 |
| Variation de stock | 1151 |

La question sur les coins d’un appartement relève de la
[géométrie](atelier.md#compter-les-coins-dun-appartement).
Le [jeu de tests géométriques](../tests/geometrie.tsv) la vérifie séparément.

## Ce qui manque

La priorité est de relier plusieurs calculs. Un récit peut décrire une
production, des retraits, puis la vente du reste. Il faut donner un nom
et une unité à chaque résultat intermédiaire. Par exemple, avec 18 objets
fabriqués et 4 réservés, il en reste 14 à vendre. À 3 hryvnias par objet,
la recette est `(18 - 4) * 3 = 42` hryvnias. Additionner les trois nombres
ferait disparaître la distinction entre objets et monnaie.

| Indice recherché | Énoncés | Nombres exacts | Sans réponse | Travail restant |
| --- | ---: | ---: | ---: | --- |
| Au moins quatre calculs annotés dans le corrigé | 493 | 0 | 493 | Relier plusieurs états et réutiliser un résultat |
| Temps ou durée | 507 | 11 | 496 | Convertir les unités et répéter une action sur une période |
| Comparaison | 454 | 8 | 446 | Identifier la base de chaque comparaison et les pronoms |
| Prix ou monnaie | 423 | 8 | 415 | Relier achats, revente, coût et bénéfice |
| Fraction | 233 | 0 | 233 | Identifier le tout et calculer une fraction du reste |
| Pourcentage | 184 | 4 | 180 | Distinguer une remise, une hausse et une succession de taux |
| Écriture décimale | 131 | 0 | 131 | Conserver les quantités rationnelles et leurs unités |

Les lignes se recoupent. Le premier indice compte les annotations
`<<...>>` présentes dans le corrigé. Les autres utilisent les motifs
de [evaluer.py](../scripts/evaluer.py) sur la question seule. Ces indices
servent à retrouver les cas à relire. Ils ne déterminent ni la cause exacte
du refus ni le nombre minimal d’opérations nécessaires.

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
2. Chromium ouvre `demo/Atelier.html#libre` localement. Le script bloque les requêtes HTTP et HTTPS, saisit uniquement les questions et lance la compilation. Les identifiants et les corrigés restent hors du navigateur.
3. Chaque module de calcul passe dans Lean. Une erreur ou une sortie autre qu’un entier unique interrompt le test. Le script compare ensuite cet entier à la référence.
4. Le journal `build/corpus-uk/resultats.jsonl` contient une ligne par question avec son numéro, le statut, le résultat, la cible, la commande Lean et les indices. Pour tester d’autres données, fournir à `scripts/evaluer.py` un fichier JSONL avec les champs `id`, `question` en ukrainien et `answer` entier, puis le chemin du journal.

Pour ajouter une règle, écrire un exemple inédit et un cas voisin qui doit
échouer. Changer les valeurs ou la question et vérifier comment la formule
évolue. Exécuter `make atelier-web`, `make test-atelier`, puis `make test-corpus`.
Conserver les tests synthétiques dans le dépôt et les corrigés externes dans
`build/`.

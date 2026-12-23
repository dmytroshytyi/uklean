<!-- Author : Dmytro Shytyi , date 23:12:2026 -->
# Apprendre une procédure d'optimisation

uklean | Auteur — Dmytro Shytyi

Le moteur natif cherche un enchaînement d'opérations et le conserve dans
un dossier local choisi par l'utilisateur. Chaque nouvel emploi produit
sa propre preuve Lean 4. Le fonctionnement habituel sans mémoire et la page
autonome restent inchangés. Voir le [diagramme d'activité](apprentissage.puml).

## Reproduire un apprentissage

Avec Lean 4 du projet dans le chemin de recherche et le binaire construit,
choisir un dossier neuf ou privé. Le premier calcul prend la fonction de
Rosenbrock à deux variables de la [section III.2](https://arxiv.org/abs/1705.10822).
Les bornes de cet exemple sont choisies ici.

```sh
printf '%s\n' '\[f(x,y)=100(y-x^2)^2+(1-x)^2.\]' > build/exemple.tex
python3 scripts/apprendre_arxiv.py --fichier build/exemple.tex \
  --arxiv 1705.10822 --fonction f --sens min --borne x=-3:4 --borne y=-3:4 \
  --memoire build/methodes > build/premier.lean
printf '%s\n' 'Знайди глобальний мінімум 7*(b-a^2)^2+(2-a)^2 для a від -3 до 4 і b від -3 до 6?' |
  build/uklean semantique --auto --memoire build/methodes --rejouer > build/suivant.lean
lean build/suivant.lean
```

Le premier témoin vaut (1, 1). La procédure trouve le zéro de la sécante
du terme 1 − x, fixe x, puis fait de même avec y − x². Sur la nouvelle
question, elle recalcule (2, 4). La sortie de Lean est `2 4 | 0 0`.
Les deux derniers nombres encadrent la valeur optimale. Le flux d'erreur
donne les étapes et le nombre de propositions admissibles explorées.
Le test inverse l'ordre des variables pour mesurer les retours en arrière.
Il compare sur la même entrée le nombre d'essais et les preuves obtenues
avec un dossier neuf puis une procédure apprise sur un autre exemple.

## Sources et équations

Avec `--fichier`, la source est locale et l'identifiant éventuel est une
indication fournie par l'utilisateur. Sans fichier, `--arxiv` demande la
source à https://arxiv.org/e-print/ avec un identifiant moderne, de
préférence versionné. Le lecteur accepte du texte UTF-8, du TeX, du gzip
et des archives tar en mémoire, jusqu'à 8 Mio avant et après décompression
et 512 entrées. Il ne lance aucun programme du document.

Indiquer le sens et les bornes dans l'ordre des paramètres. Il faut une seule
définition de la signature choisie dans un bloc mathématique complet ou
un fichier contenant cette seule définition. Les variables sont des lettres
latines minuscules. Les opérations prises en charge sont les parenthèses,
la somme, la différence, le produit, le quotient et les puissances entières.
Écrire les produits explicitement, sauf les coefficients simples comme
`100(y-x^2)`. Les macros générales, les PDF et les hypothèses en prose
restent hors de cette lecture. Contrôler la question ukrainienne affichée.
La preuve concerne cette traduction. Elle n'établit ni la fidélité au
document entier, ni la provenance d'un extrait local.

Pour chercher un zéro commun, donner une définition par fonction et répéter
`--fonction`. Le lecteur minimise la somme des carrés. Le moteur exige
un résidu exactement nul avant de publier la réponse ou d'écrire en mémoire.
Une recherche infructueuse ne démontre pas l'absence de solution.

```sh
printf '%s\n' '\[f(x,y)=y-x^2\]' '\[g(x,y)=2-x\]' > build/systeme.tex
python3 scripts/apprendre_arxiv.py --fichier build/systeme.tex --sens zero \
  --fonction f --fonction g --borne x=-3:4 --borne y=-3:6 \
  --memoire build/methodes > build/systeme.lean
```

## Étapes enregistrées

`uklean apprendre --memoire dossier` lit un objectif continu sur l'entrée
standard. Ajouter `--exact` pour exiger le succès de la recherche exacte,
`--zero` pour exiger en plus une valeur nulle ou `--rejouer` pour essayer
uniquement les procédures connues sans écrire. L'option `--source`
identifie l'origine. Un dossier privé est créé après vérification si besoin.

1. La clé décrit le graphe des calculs, les liens, l'ordre des axes, le sens
   et les exposants. Les noms, bornes et constantes peuvent changer.
2. Chaque étape fixe un axe par le zéro d'une sécante (Z), le sommet d'une
   parabole interpolée (V), la borne basse (B), haute (H) ou le milieu (M).
   Les autres axes libres sont provisoirement placés au milieu.
   Après chaque choix, les intervalles éliminent les branches impossibles.
3. La recherche teste jusqu'à 4 096 propositions admissibles après les
   tentatives de réemploi. Seule l'atteinte de la borne de la boîte entière
   permet de retenir la procédure. Le théorème `optimumExact` compare le
   point obtenu à tous les points rationnels du domaine. Plusieurs points
   peuvent convenir. En cas d'échec, la subdivision habituelle reste disponible
   sans enregistrement d'une procédure approchée.
4. Après acceptation par Lean, le moteur conserve au plus douze procédures
   par clé, classées par nombre de succès. Chaque entrée garde l'origine,
   les empreintes SHA-256 de la première question et de sa preuve, les
   compteurs et les étapes. L'importeur ajoute l'empreinte du document
   à l'origine. Les fichiers sont privés et remplacés sous verrou.
   L'empreinte du fichier détecte une altération accidentelle. Les données
   relues restent des propositions à vérifier. Utiliser un exécutable Lean
   de confiance dans le chemin de recherche.

## Garantie de variation

Pour une expression reconnue, `uklean_variation_expression` déduit une
image et un majorant L sur la boîte. Pour deux points à distance au plus r
sur chaque axe, l'écart des valeurs est au plus L × r. La règle du produit
additionne les deux variations pondérées par les amplitudes des facteurs.
L'inverse exige un intervalle séparé de zéro. Dans le mode natif avec
mémoire, le théorème `variation` contrôle ce calcul sur les rationnels avec
la même formule que celle de l'optimum. L peut être très supérieur à la
constante minimale. Si ce calcul échoue, aucune constante n'est annoncée.

L'API C17 `uklean_optimiser_expression` cherche un témoin exact puis
utilise les intervalles avec le budget de feuilles indiqué. Elle renvoie
un état de calcul. La commande native ajoute la vérification Lean.
Les [limites de la subdivision](atelier.md) restent applicables.
Une précision sur la valeur ne suffit pas à localiser un optimum unique.

Une fonction opaque évaluée en un nombre fini de points peut toujours
cacher une pointe continue entre eux sur un intervalle de longueur positive.
Les mêmes observations sont compatibles avec une fonction constante et
une autre dont l'optimum est arbitrairement éloigné en valeur. Pour ce cas,
fournir une enveloppe ou un module de continuité valide à l'API C.
Le moteur n'extrapole aucune garantie depuis les seuls échantillons.

Les tests sont dans [variation.c](../tests/variation.c) et
[apprentissage.py](../tests/apprentissage.py). Ils fonctionnent hors ligne.

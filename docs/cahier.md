<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Les 1 319 exercices du cahier

Chaque [énoncé ukrainien](../exemples/cahier.tsv) est accompagné d’une formule
paramétrée et d’une explication en français. Le cahier est réservé au banc de mesure et au mode explicite du terminal.

Le cahier est une édition annotée du [jeu ukrainien publié par INSAIT](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr).
Les formules ont été rédigées pour ces énoncés, puis révisées après comparaison.
Le [test de lecture autonome](corpus.md) mesure séparément ce que le compilateur
sait déduire du texte seul. Aucun modèle génératif n’intervient à l’exécution.

## Vérifier une annotation

L’atelier traite uniquement les mots saisis. En ligne de commande, le recours aux annotations
demande `--cahier` et une correspondance exacte de toute la question.

~~~sh
awk -F '\t' '$1 == 513 {print $2}' exemples/cahier.tsv > build/question.txt
build/uklean semantique --auto --cahier < build/question.txt > build/Question.lean
lean build/Question.lean
~~~

Sur les 1 319 questions originales, le mode combiné produit 1 313 calculs
numériques, quatre démonstrations de non-unicité et deux tests de cohérence
négatifs. Les 1 313 résultats dépendent de la lecture indiquée. Ils incluent
les deux lectures explicites des problèmes 655 et 769. La mesure de lecture
autonome retire le cahier du navigateur avant de présenter les questions.

### Lorsqu’une donnée manque

Si la piste mesure `x` kilomètres par tour, 8 tours à 60 ml par kilomètre
demandent `480 * x` ml. Pour 0,4 km, le résultat est 192 ml. Le programme
ne présume plus la longueur de 0,25 km en saisie libre. La question 975
donne de même `25 / x` heures pour un salaire horaire positif `x`.

Le préfixe `?libre` de la formule réserve la lettre suivante à la valeur
inconnue. Avec les seules opérations élémentaires, Lean vérifie que les
essais 1 et 2 ont des diviseurs non nuls et des résultats distincts.
Ces deux exemples suffisent à montrer la dépendance au paramètre dans le
modèle choisi. Ils ne fixent aucune valeur réelle de ce paramètre.

| Énoncé | Question à préciser ou contrainte vérifiée |
| --- | --- |
| 120 | De combien le salaire de Laila a-t-il augmenté ? |
| 256 | Parmi les huit enclos, combien étaient occupés avant la livraison ? |
| 513 | Combien de kilomètres mesure un tour ? |
| 975 | Quel est le salaire horaire ? |
| 183 | `?nul` vérifie si deux calculs de l’âge donnent la même valeur. |
| 291 | `?entier` vérifie si le quotient est un entier naturel. |

Pour 183 et 291, Lean affiche `false`. Les [preuves de cohérence](../tests/Coherence.lean)
démontrent aussi l’impossibilité du système correspondant. Les exercices 655 et
769 admettent plusieurs lectures. Au 655, 24 œufs représentent 2,4 dizaines.
Le lecteur autonome et le cahier comptent désormais trois boîtes entières
de dix. Le corrigé compte deux douzaines. Au 769, on peut distinguer les
450 livres déjà lus de la réalisation du projet de lecture.

## Changer une donnée

Dans le premier exercice, les canards pondent 16 œufs. Sept sont utilisés
chaque jour, trois au petit déjeuner et quatre en pâtisserie. Chaque œuf
restant rapporte deux dollars.

| Donnée | Rôle |
| --- | --- |
| `a = 16` | Production quotidienne |
| `3` et `4` | Retraits exprimés en lettres dans le texte |
| `b = 2` | Prix de vente unitaire |
| `(a-3-4)*b` | Recette quotidienne |

Lean affiche `18`. Remplacer 16 par 21 dans l’énoncé donne `28`.
Le banc de mesure vérifie aussi les calculs du corrigé dans des modules distincts.
Le raisonnement de référence reste distinct de la lecture de la question.

Pour faire le même calcul dans le terminal avec Lean 4.37.1 installé,
compiler uklean puis lancer les commandes suivantes.

~~~sh
printf '%s\n' '(a-3-4)*b' 'За день 16 яєць. По 2 долари за яйце.' |
  build/uklean formule > build/Exercice.lean
lean build/Exercice.lean
~~~

La première ligne porte toute l’interprétation mathématique. Le compilateur
associe les nombres écrits en chiffres aux lettres `a` à `z`, dans leur ordre
d’apparition. Les indications contextuelles peuvent être inutilisées. Un
paramètre supplémentaire, lorsqu’il existe, vient après ceux de l’énoncé.
Une même quantité répétée dans le texte peut occuper plusieurs positions.
Garder les répétitions cohérentes. Le changement de valeurs peut rendre une
situation irréalisable, par exemple si les retraits dépassent la production.

## Ce que vérifie Lean

Le [lecteur C17](../src/formule.c) construit un graphe sans cycle. Un calcul
répété tel que `a+b` dans `(a+b)*(a+b)` n’occupe qu’un nœud. Les divisions
restent exactes. Lean recalcule chaque expression avec `Rat`, vérifie les
diviseurs non nuls, les racines demandées et le résultat avec
`by decide +kernel`. La dernière commande affiche l’entier ou la fraction.
Le sens des mots et les hypothèses restent à examiner par le lecteur.

Les opérateurs sont `+`, `-`, `*` et `/`. Les parenthèses fixent l’ordre.
Les fonctions disponibles sont `min`, `max`, `abs`, `ceil`, `floor`, `round`
(arrondi au plus proche, demi-unités à l’écart de zéro) et `sqrt` (racine
rationnelle exacte). Pour une progression géométrique de raison positive
différente de 1, `duree(seuil,raison)` donne le premier exposant naturel où
la puissance franchit strictement le seuil dans le sens de la progression.
Lean vérifie le franchissement et, si nécessaire, la puissance précédente.

Dans le texte, `1,5` et `1.5` valent trois demis. Une virgule suivie de trois
chiffres sépare les milliers selon la convention de ce corpus. `3/4` fournit
deux paramètres. Dans une formule, écrire les constantes décimales sous forme
de fractions. Le signe négatif s’exprime dans la formule. Le lecteur limite
le graphe à 191 nœuds, la profondeur des parenthèses et des signes à 31, et
la recherche d’un seuil à 64 étapes. Après réduction, les valeurs absolues
du numérateur et du dénominateur doivent tenir sur 31 bits. Un dépassement
interrompt le calcul.

## Résultats et hypothèses

Avec les formules du cahier, les 1 319 modules passent dans Lean. **1 299** valeurs coïncident avec la
référence, dont deux avec des données supplémentaires tirées des corrigés.
Pour le numéro 513, la piste mesure 0,25 km par tour. Pour le numéro 975,
le salaire vaut 5 dollars par heure. Dans les deux cas, la question seule
ne fixe aucune valeur unique. Les champs correspondants sont modifiables.
Les [preuves de cohérence](../tests/Coherence.lean) vérifient par exemple que
deux longueurs de piste conduisent à deux quantités d’eau différentes.

Voici les **20 écarts** pour les données initiales. Le tableau distingue le
calcul retenu de la réponse publiée. Certains énoncés ont plusieurs lectures
ou des prémisses incompatibles.

| N° | Calcul | Référence | Point à examiner |
| ---: | ---: | ---: | --- |
| 19 | 42/5 | 7 | Le texte demande des dizaines, la référence compte des douzaines. |
| 94 | 400/11 | 36 | Augmenter la vitesse de 10 % donne une durée divisée par 1,1. |
| 120 | 1288000/13 | 95200 | Le taux de hausse de Laila manque. Le cahier propose 40 %. Le salaire initial se retrouve en divisant par 1,3. |
| 183 | 30 | 23 | L’âge est donné. Les deux autres relations le contredisent. |
| 256 | 176 | 192 | Le récit passe de dix à vingt enclos. On suppose les huit enclos choisis déjà occupés. |
| 291 | 39/10 | 390 | Le sens du rapport donne une fraction de médaille. Il n’existe aucune solution entière. |
| 307 | 5 | 10 | La moitié du reste est répartie entre deux périodes. |
| 369 | 10 | 18 | Le score initial vaut `3 * 8 - 14`. |
| 404 | 135 | 81 | La question vise les kWh économisés. Le corrigé donne la consommation restante. |
| 455 | 240 | 150 | Deux personnes mangent chacune quatre pommes par jour. |
| 650 | 160000 | 162000 | Le nombre initial est multiplié par 70 avant le dernier ajout. |
| 655 | 3 | 2 | Acheter 24 œufs par dizaines entières exige trois paquets. |
| 676 | 21 | 33 | Douze chiens avant le doublement, puis trois départs. |
| 707 | 6 | 9 | Trois heures sont déjà écoulées sur les neuf nécessaires. |
| 750 | 6 | 3 | Six groupes sont prévus. La taille d’un groupe vaut neuf. |
| 769 | 600 | 675 | Le cahier suppose qu’Ezra réalise son projet de lecture seul. |
| 815 | 17 | 11 | Les deux joueurs plus lents consomment chacun 24 pièces. |
| 824 | 18 | 14 | Le second score vaut `14 - 4 - 6`. |
| 1043 | 7/2 | 3 | Le corrigé omet le dollar supplémentaire du deuxième gain lors du calcul de la troisième perte. |
| 1310 | 2180 | 2280 | Les dons valent 430, 750, 300 et 700 dollars. |

## Retrouver la provenance de chaque résultat

Le banc de résolution contrôle chaque référence une fois. Avant le calcul,
la [liste des cas commentés](../exemples/lectures.tsv) fixe les 22 énoncés
qui auront deux lectures. Le script ne choisit jamais la formule en fonction
de sa réponse. Les annotations et les relectures ont été préparées sur le
jeu connu. La [mesure autonome](corpus.md) les exclut toutes les deux.

| Origine du nombre comparé à la référence | Énoncés |
| --- | ---: |
| Règles appliquées au texte seul | 1 269 |
| Formule fournie par le cahier après une absence de calcul | 28 |
| Reconstitution explicite du corrigé | 22 |
| Total des références reproduites | 1 319 |

Le proposeur facultatif est désactivé pour ce contrôle. Le nombre de
réponses retrouvées sans annotation reste **1 269**.
Le [test guidé](corpus.md#rejouer-les-décisions-documentées) traite
aussi les 28 lignes de la deuxième catégorie. Deux passent par le
proposeur et 26 demandent une décision explicite dans l’atelier.
Pour distinguer chaque intervention et conserver la mesure avant le clic,
utiliser le [journal des parcours](corpus.md#contrôler-les-1-319-parcours).

![Contrôle de la provenance](couverture.svg)

Le [diagramme UML](couverture.puml) suit une question. Le [script](../scripts/resoudre.py)
conserve tous les modules vérifiés dans le décompte des lectures. Le journal
`build/corpus-uk/couverture.jsonl` contient une ligne par question.
Le champ `lecture` conserve le résultat initial. Le champ `rapprochement`
indique d'où vient le nombre comparé. Le champ `valeur_rapprochee`
donne ce nombre obtenu dans Lean.

Par exemple, la ligne 513 conserve deux témoins, 480 et 960, pour des
tours de 1 et 2 kilomètres. La lecture du corrigé suppose 0,25 km et donne
120. Ce dernier calcul ne détermine pas la longueur d'un tour à partir
du texte. Une ligne manquante, dupliquée ou déplacée interrompt la
[vérification](../tests/resolution.py).

## Reproduire les contrôles

Installer Chromium et Playwright selon les [instructions du corpus](corpus.md#reproduire-le-diagnostic).
Le premier test fonctionne hors ligne avec le cahier local. Le second
demande aussi PyArrow et la révision du corpus indiquée dans [NOTICE](../NOTICE).

~~~sh
make test-cahier
lean build/exercices/Exercice1310.lean
make comparer-cahier
make test-resolution
~~~

Le premier test ouvre chaque exercice dans Chromium et conserve ses sources
dans `build/exercices/`. Il regroupe les modules par lots de 32, isole les
espaces de noms et vérifie chaque preuve et chaque sortie. Le second refait
le test puis compare les valeurs avec les références. Il signale les nouveaux
écarts et les écarts disparus. Les numéros, valeurs attendues et notes
éditoriales ne participent pas au calcul en C.


Le dernier test colle chaque question dans le champ libre puis vérifie
séparément les 22 lectures du corrigé. Les 20 formules alternatives reproduisent
ses calculs. Pour les deux données absentes, on reprend explicitement la
valeur du corrigé. Les [preuves détaillées](../tests/Lectures.lean) expliquent
les différences. Le journal `build/corpus-uk/resolution.jsonl` distingue les
règles, le cahier et la lecture du corrigé.

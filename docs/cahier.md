<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Les 1 319 exercices du cahier

Chaque [énoncé ukrainien](../exemples/cahier.tsv) est accompagné d’une formule
paramétrée et d’une explication en français. Dans l’atelier, choisir
« Cahier de problèmes », saisir un numéro et valider. Le lien vers une page
se termine par `#cahier/1`, `#cahier/2` et ainsi de suite jusqu’à `#cahier/1319`.

Le cahier est une édition annotée du [jeu ukrainien publié par INSAIT](https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr).
Les formules ont été rédigées pour ces énoncés, puis révisées après comparaison.
Le [test de lecture autonome](corpus.md) mesure séparément ce que le compilateur
sait déduire du texte seul. Aucun modèle génératif n’intervient à l’exécution.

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
Modifier les mots rétablit la lecture libre. Lorsque celle-ci repère un
énoncé du cahier, un bouton propose de consulter son analyse. Il faut
sélectionner cette proposition pour utiliser la formule préparée.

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

Les 1 319 modules passent dans Lean. **1 299** valeurs coïncident avec la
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
| 769 | 600 | 675 | Seul Ezra continue explicitement la lecture. |
| 815 | 17 | 11 | Les deux joueurs plus lents consomment chacun 24 pièces. |
| 824 | 18 | 14 | Le second score vaut `14 - 4 - 6`. |
| 1043 | 7/2 | 3 | La perte moyenne est de 3,50 dollars sans troncature. |
| 1310 | 2180 | 2280 | Les dons valent 430, 750, 300 et 700 dollars. |

## Reproduire les deux contrôles

Installer Chromium et Playwright selon les [instructions du corpus](corpus.md#reproduire-le-diagnostic).
Le premier test fonctionne hors ligne avec le cahier embarqué. Le second
demande aussi PyArrow et la révision du corpus indiquée dans [NOTICE](../NOTICE).

~~~sh
make test-cahier
lean build/exercices/Exercice1310.lean
make comparer-cahier
~~~

Le premier test ouvre chaque exercice dans Chromium et conserve ses sources
dans `build/exercices/`. Il regroupe les modules par lots de 32, isole les
espaces de noms et vérifie chaque preuve et chaque sortie. Le second refait
le test puis compare les valeurs avec les références. Il signale les nouveaux
écarts et les écarts disparus. Les numéros, valeurs attendues et notes
éditoriales ne participent pas au calcul en C.

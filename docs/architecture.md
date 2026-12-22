<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Architecture

uklean | Auteur — Dmytro Shytyi

## Langue de référence et triangulation

**La phrase ukrainienne définit la proposition à prouver.** Le compilateur part de ses mots pour construire une règle sur le type `Nat` de Lean, celui des entiers naturels. Il utilise cette règle pour rechercher un témoin et produire le théorème. Il construit le graphe lexical à partir des lemmes ukrainiens.

[Українська мова](architecture.uk.svg) | [La langue française](architecture.svg) | [English language](architecture.en.svg)

![Diagramme UML de la traduction et de ses deux contrôles](architecture.svg)

Chaque flèche représente une dépendance. Le dessin commence après la lecture des trois lignes. Un arbre représente les termes d'une phrase et leurs relations. Les grammaires française et anglaise construisent chacune leur arbre indépendamment. Deux comparaisons sont obligatoires.

| Contrôle | Fonction du contrôle | Effet d'un désaccord |
| --- | --- | --- |
| Français avec ukrainien | Comparer les hypothèses puis la conclusion | Arrêt avant publication |
| Anglais avec ukrainien | Comparer les hypothèses puis la conclusion | Arrêt avant publication |

Les traductions ne choisissent jamais entre deux sens ukrainiens. Si deux lectures restent possibles, le traitement s'arrête. Si les deux traductions s'accordent entre elles mais divergent de l'ukrainien, le traitement s'arrête aussi.

La trace montre ces deux contrôles. Dans les noms du code et des preuves, `UK` désigne la langue ukrainienne, `FR` le français et `EN` l'anglais. Lean établit quatre équivalences, deux pour les hypothèses et deux pour les conclusions. Le théorème `Uklean.valide` porte sur `hypothesesUK` et `conclusionUK`.

## Exécution

Un graphe orienté sans cycle, ou DAG, décrit les dépendances entre traitements. Chaque nœud contient un nom, les numéros de ses prédécesseurs, une fonction C et un indice de langue. Le moteur calcule un ordre valide avant de lancer les fonctions. Il refuse un cycle et s'arrête au premier échec.

La commande [semantique](semantique.md) applique ce moteur à plusieurs phrases. Deux exemples annotés permettent de construire une règle paramétrée. Le [diagramme du récit](semantique.svg) montre le rôle de chaque langue et le passage des événements à la preuve.

La commande [miroir](miroir.md) est un outil séparé. Elle accepte directement des relations lexicales et vérifie leur graphe sans compiler de phrases.

Le [diagramme UML du mode automatique](semantique.md#du-texte-à-la-preuve)
distingue la traduction trilingue, la lecture directe des grandeurs et le
recours au cahier. En mode direct, l’ukrainien fournit les valeurs et
les relations. Lean vérifie les opérations et les obligations de preuve.

Pour [une suite de dons explicites](semantique.md#vérifier-le-sens-du-don),
deux chemins du [graphe UML](don.svg) se rejoignent dans Lean.
Le [journal C17](../src/transferts.c) conserve les limites de chaque phrase
et ses rôles. Le [générateur](../src/don.c) écrit les étapes dans cet ordre.
[Lean](../lean/Don.lean) repart du texte et du lexique VESUM, puis compare
les deux listes. Un seul nœud applique les transferts de gauche à droite.
Le nombre de dons ne change pas le graphe des dépendances.

## Parcours d'une phrase

| Fichier | Responsabilité | Exemple |
| --- | --- | --- |
| src/main.c | Assembler les nœuds et gérer les ressources | Un contexte par invocation |
| src/dag.c | Ordonner les traitements | Chaque comparaison attend la référence et sa traduction |
| src/lecture.c | Délimiter les mots et contrôler l'encodage | Conserver la distinction entre x et X |
| src/morpho.c | Vérifier l'export VESUM obligatoire et charger les analyses utiles | Le mot числу peut porter le datif |
| src/lexique.c | Sélectionner les lemmes et vérifier leurs catégories | число doit désigner une quantité |
| src/ukrainien.c | Déterminer le rôle des arguments et construire la règle de référence | дорівнює exige le datif |
| src/grammaire.c | Lire les valeurs et analyser les deux traductions | « is less than » donne une comparaison stricte |
| src/logique.c | Comparer les règles et chercher des valeurs admissibles | Pour x < y < z, essayer 0, 1, 2 |
| src/preuve.c | Traduire chaque arbre en définitions et théorèmes | x < y devient une proposition sur Nat |
| src/miroir.c | Condenser les liens entre lemmes ou un graphe fourni en TSV | Un groupe par composante fortement connexe |
| src/verification.c | Lancer Lean et contrôler son résultat | Publier uniquement après lecture complète et succès |

## Modèle de données

![Diagramme UML de classes](modele.svg)

Une règle contient de zéro à trois hypothèses et une conclusion. Un fait compare deux termes. Un terme est une variable, une constante ou une somme de deux valeurs. La grammaire connaît le domaine de chaque valeur. Elle ne peut construire ni un nom de fonction arbitraire ni une nouvelle déclaration Lean.

## Ajouter une construction

1. Créer une branche à partir de main. Écrire un exemple accepté et un exemple à refuser.
2. Associer la construction à un type et à une opération. Définir les formes des trois langues et les cas ukrainiens.
3. Étendre le comparateur, le calcul du témoin et le générateur Lean si l'opération est nouvelle. Examiner les définitions attendues dans tests/attendu.txt.
4. Si un traitement indépendant est nécessaire, ajouter son nœud dans src/main.c et déclarer ses prédécesseurs. Limite actuelle de 32 nœuds par parcours.
5. Exécuter les vérifications, ouvrir une demande de fusion en français et fusionner après contrôle.

Les étapes sont exécutées séquentiellement. Le modèle reprend l'organisation par nœuds de traitement. Il ne requiert aucun serveur, aucune machine virtuelle Java et aucun modèle statistique.

## Régénérer les dessins

Le diagramme de composants emploie une seule [source UML](architecture.puml). Seuls les libellés changent entre les trois langues. Le [diagramme de classes](modele.puml) conserve les noms des types du programme.

Utiliser PlantUML 1.2026.10 avec Graphviz et Java. Depuis la racine du dépôt, placer le fichier jar de PlantUML dans `build/uml.jar` puis lancer la commande suivante.

~~~sh
sh scripts/uml.sh
~~~

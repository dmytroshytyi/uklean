<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Architecture

Un graphe orienté sans cycle, ou DAG, décrit les dépendances entre traitements. Chaque nœud contient un nom, les numéros de ses prédécesseurs, une fonction C et un indice de langue. Le moteur calcule un ordre valide avant de lancer les fonctions. Il refuse un cycle et s'arrête au premier échec.

![Diagramme UML de composants](architecture.svg)

Chaque flèche représente une dépendance de données. Le dessin montre deux entrées possibles. La commande ordinaire utilise trois phrases. La commande miroir utilise un graphe lexical. Toutes deux terminent par la même validation Lean.

## Parcours d'une phrase

| Fichier | Responsabilité | Exemple |
| --- | --- | --- |
| src/main.c | Assembler les nœuds et gérer les ressources | Un contexte par invocation |
| src/dag.c | Ordonner les traitements | La comparaison attend les trois analyses |
| src/lecture.c | Délimiter les mots et contrôler l'encodage | Conserver la distinction entre x et X |
| src/morpho.c | Vérifier l'export VESUM obligatoire et charger les analyses utiles | Le mot числу peut porter le datif |
| src/grammaire.c | Vérifier les arguments et construire les faits | дорівнює exige le datif dans ce fragment |
| src/logique.c | Comparer les règles et chercher des valeurs admissibles | Pour x < y < z, essayer 0, 1, 2 |
| src/preuve.c | Traduire chaque arbre en définitions et théorèmes | x < y devient une proposition sur Nat |
| src/miroir.c | Condenser le graphe fourni en TSV | Un groupe par composante fortement connexe |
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

Les sources sont [architecture.puml](architecture.puml) et [modele.puml](modele.puml). Utiliser PlantUML 1.2026.10 avec Graphviz et Java. Depuis la racine, placer le fichier jar de PlantUML dans build/uml.jar puis lancer les commandes suivantes.

~~~sh
java -Djava.awt.headless=true -jar build/uml.jar -charset UTF-8 -tsvg -nometadata docs/*.puml
for f in docs/architecture.svg docs/modele.svg
do
    sed -i '1i<!-- Author : Dmytro Shytyi , date 20:12:2026 -->' "$f"
done
~~~

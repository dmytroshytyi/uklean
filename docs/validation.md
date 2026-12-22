<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Validation avant déploiement

uklean | Auteur — Dmytro Shytyi

## Périmètre

Le programme traite un seul triplet ou un seul graphe par processus. Il vise le traitement local de textes contrôlés sur Linux. L'interface attend une entrée standard fermée à la fin de l'enregistrement. Les diagnostics et la trace empruntent la sortie d'erreur.

La grammaire ukrainienne sert de référence. Les trois grammaires partagent un même modèle de données. Une erreur commune de traduction reste possible. Lean vérifie le module formel qu'il reçoit. La fidélité de la phrase source doit faire l'objet d'une revue humaine pour tout usage à fort enjeu. Aucune hypothèse de contexte ne provient du graphe lexical.

## Recette reproductible

Dans un espace de travail de confiance, avec Lean 4.37.1 sur le chemin de recherche, exécuter les contrôles suivants.

~~~sh
git submodule status --recursive
make vesum
make verification
make test-atelier
make sanitizers
make test-tagtext
make test-comparaisons
~~~

Le compilateur, les essais de formules et le diagnostic partagent les
objets C de `build/obj`. Les contrôles mémoire utilisent `build/san/obj`.
Les fichiers `.d` indiquent à Make quels objets reconstruire après
la modification d'un en-tête. Pour expérimenter avec d'autres options
de compilation, choisir un répertoire `OUT` distinct.

La commande `make test-atelier` vérifie la page puis lance deux lectures
indépendantes, les exemples et les variantes numériques. Chaque lecture
emploie son propre processus Lean. Le contrôle du serveur local commence
après leur réussite.

Les deux dernières commandes utilisent Python 3. Le [contrôle TagText](dependances.md) exige aussi Java 21. Les essais nécessitent les droits d'utilisation des données. Le script vérifie l'archive téléchargée. Chaque compilation de phrases vérifie aussi l'empreinte de l'export décompressé au cours de la lecture.

| Contrôle | Résultat attendu |
| --- | --- |
| Ordonnancement | Aucun traitement avant validation des dépendances |
| Grammaire et logique | Cas imposés, refus des variables mal formées et recherche de témoins |
| Morphologie | Rejet des fichiers mal formés, distinction des homonymes |
| Graphe | 512 configurations sur trois sommets avec 18 essais de lecture et 9 cas de graphe intégré |
| Dossier exemples | 5 triplets, 30 définitions comparées aux résultats relus dans tests/attendu.txt |
| Contrôles négatifs | 33 refus de bout en bout avec sortie vide, dont la proposition fausse x + 0 > x |
| Triangulation | Deux traductions qui changent la même constante entraînent un refus |
| Mutations Lean | Rejet d'une conclusion modifiée, d'un témoin incorrect, d'une hypothèse affaiblie ou supprimée, d'un arc inversé et d'un lemme absent |
| TagText | Sur les cinq exemples, 78 jetons et 49 lectures lexicales confirmées, dont 30 occurrences à plusieurs lectures |
| Comparaisons | Les six relations entre les valeurs 0, 1 et 2 donnent les 54 résultats attendus |
| Données VESUM | Refus en cas de fichier absent ou de contenu différent de la version fixée |

## Installation et exploitation

- Utiliser un exécutable Lean et un répertoire courant de confiance. Fixer PATH, vérifier la révision avec la cible test-lean et retirer toute valeur non maîtrisée de LEAN_PATH. Le compilateur ne lance aucun interpréteur de commandes pour traiter une phrase.
- Limiter les ressources du processus appelant. Le processus Lean utilise un fil, une limite mémoire demandée de 1024 Mo, une limite de calcul par tâche et une alarme de 30 secondes. Ces limites ne constituent pas une isolation système. Elles ne couvrent pas la lecture des entrées en C.
- Ne pas faire dépendre la publication d'un simple nom de fichier. Vérifier le code de sortie. Une redirection du shell peut tronquer un fichier existant avant l'exécution. Pour remplacer un module existant, créer un fichier temporaire dans le même répertoire et le renommer après succès.
- Conserver les versions du compilateur, les trois phrases, le module et les diagnostics selon les besoins d'audit. Le compilateur ne sauvegarde aucun historique.
- Mesurer la latence et la mémoire sur les machines de destination avant une mise en service. Le dictionnaire complet est parcouru à chaque compilation de phrases. Aucun service multi-utilisateur ni engagement de débit n'est inclus.

## Contrôle manuel

~~~sh
build/uklean < exemples/transitivite.txt > build/Transitivite.lean
lean -DwarningAsError=true build/Transitivite.lean
printf '\n#print axioms Uklean.valide\n' | cat build/Transitivite.lean - | lean --stdin
~~~

La dernière commande montre les axiomes utilisés par Lean. Le générateur n'insère aucune déclaration d'axiome métier ni preuve admise. Les fondements standard de Lean peuvent figurer dans cette liste.

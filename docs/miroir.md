<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Condenser un graphe lexical

Une définition peut renvoyer à un mot qui, directement ou par étapes,
renvoie au mot de départ. Le compilateur regroupe les mots entre lesquels
un aller et un retour sont possibles. Un tel groupe s'appelle une
composante fortement connexe.

## Essai

Depuis la racine du projet, après compilation, exécuter la commande
suivante. Conserver le fichier seulement si la commande réussit.

```sh
build/uklean miroir < exemples/cycle.tsv > build/Miroir.lean
```

L'exemple est construit pour le test. Il illustre une boucle et une sortie.

| Mot de départ | Relation | Mot d'arrivée |
| --- | --- | --- |
| прилад | hyperonyme | пристрій |
| пристрій | hyperonyme | обладнання |
| обладнання | méronyme | прилад |
| прилад | classe | об’єкт |

Les trois premiers mots partagent le groupe 0. Le dernier mot reçoit le
numéro 1. Le graphe condensé a un seul arc, du groupe 0 au groupe 1.
Le numéro d'un groupe peut changer si les lignes changent d'ordre.

## Format

Chaque ligne UTF-8 contient trois champs séparés par des tabulations.
Ne pas ajouter d'en-tête ni de ligne vide. Une fin de ligne LF ou CRLF
convient. Le dernier saut de ligne est facultatif.

- Un graphe contient de 1 à 256 relations et au plus 128 mots distincts.
- Chaque champ contient de 1 à 96 octets. Employer des lettres françaises
  ou ukrainiennes précomposées, des chiffres ASCII, des apostrophes,
  des tirets simples ou des traits de soulignement. Utiliser un trait
  de soulignement à la place d'une espace.
- Les comparaisons portent sur les octets. Majuscules et variantes
  d'apostrophe restent distinctes. Les guillemets doubles, barres
  obliques inverses et caractères de contrôle sont refusés.
- Chaque relation contribue à la connexité, quel que soit son type.
  Séparer les fichiers si deux familles de relations doivent rester
  indépendantes.

## Vérification

Le code C effectue deux parcours selon l'algorithme de Kosaraju.
Il note l'ordre de fin de visite des mots, puis remonte les liens
dans l'ordre inverse de cette liste. Chaque nouveau parcours inverse
rassemble une composante. Le code retire les boucles internes et les
doublons du graphe condensé. Les relations d'origine restent accessibles
dans `Miroir.relations`, les numéros dans `Miroir.sommets`.

Lean vérifie que chaque arc de `Miroir.arcs` va vers un numéro plus grand.
La preuve étend ce résultat aux chemins d'au moins un arc. Un retour
au départ imposerait qu'un nombre soit strictement inférieur à lui-même.
Le théorème `Miroir.acyclique` exclut ce cas.

La garantie porte sur le graphe condensé émis. Le calcul des composantes
en C est contrôlé séparément. Le test compare les groupes et les arcs
des 512 graphes sur trois mots possibles à une fermeture transitive
indépendante. Il attend un refus pour le graphe vide. Les 18 autres cas
couvrent les formats, les limites et les rejets.

L'appartenance au même groupe concerne les chemins du graphe. Les mots
gardent des identités distinctes. L'export ne déclare ni synonymie, ni
axiome sur leur sens. Les limites de taille réservent cet outil aux
sous-graphes sélectionnés.

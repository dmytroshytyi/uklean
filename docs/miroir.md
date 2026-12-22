<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Condenser un graphe lexical

uklean | Auteur — Dmytro Shytyi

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

## Développer une définition par étapes

```sh
build/uklean miroir --developper прилад 1 < exemples/cycle.tsv > build/Parcours.lean
```

Le dernier argument fixe le nombre maximal de liens à suivre, de 0 à 128.
À zéro, le résultat contient uniquement le mot de départ et son groupe.
À un, chaque voisin direct est ajouté. À deux, les voisins de ces voisins
sont également présents. Le parcours conserve l'ordre des sommets et
s'arrête dès qu'il ne découvre plus de mot.

Lean recalcule la liste `resultat` à partir des relations. La fonction
`developper` diminue son compteur à chaque appel et se termine sur une
liste de couples (mot, groupe). Lean contrôle aussi la projection des liens
entre groupes. Le regroupement est calculé par le code C. Le test exhaustif
des 512 graphes sur trois sommets compare ce calcul à une seconde méthode.
Les membres d'un même groupe peuvent avoir des sens distincts.

Un mot absent, une profondeur invalide ou un dépassement du budget de Lean
interrompt la commande avant publication.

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

## Graphe intégré à une traduction

La fonction C `miroir_lexical` reçoit le fichier de sortie et les lemmes
ukrainiens déjà choisis par la grammaire. Elle ajoute un espace de noms
`Miroir` après l'import de `Std`. Elle renvoie zéro si l'écriture réussit.
L'appelant vérifie ensuite le fichier complet avec Lean.

`Miroir.lemmes` énumère les mots demandés dans l'ordre de leur première
apparition. La fonction accepte de 1 à 128 occurrences et jusqu'à 16
lemmes distincts pour limiter le coût de la vérification. La grammaire
en utilise douze. Un mot sans règle reste un sommet isolé. Ce traitement
ne change pas les conditions d'admission du texte par la grammaire.

Chaque règle ajoute un lien nommé. Les étiquettes sont des chaînes de
caractères. Par exemple, `число` et `натуральний` pointent vers `Nat` dans
ce domaine. `менший` et `більший` sont des comparatifs inverses. Si la
phrase utilise seulement le premier, le second apparaît parmi les sommets
ajoutés. Ils partagent un groupe et conservent deux cibles différentes,
`Inférieur_strict` et `Supérieur_strict`.

Pour cette petite instance, Lean vérifie aussi `Miroir.certificat`.

1. Chaque nom de sommet est unique. Chaque lemme demandé figure dans le graphe.
2. Chaque relation relie deux sommets connus.
3. Lean remplace les noms par les numéros de groupe, retire les boucles et
   les doublons, puis vérifie que la liste obtenue est exactement `Miroir.arcs`.
4. Chaque paire de mots distincts du même groupe possède un lien
   `inverse` dans les deux sens.

Le dernier contrôle est propre au lexique intégré. Un graphe TSV général
peut comporter des cycles plus longs sans lien direct entre deux mots.
La sélection des lemmes et la rédaction des règles restent à contrôler
séparément. La preuve arithmétique demeure indépendante de ces étiquettes.

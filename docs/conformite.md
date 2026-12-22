<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Ce que le compilateur vérifie

uklean | Auteur — Dmytro Shytyi

L'ukrainien est la langue de référence. Les deux traductions servent à repérer une différence de sens dans les limites de la grammaire. Le compilateur s'arrête dès qu'il ne peut plus justifier un choix.

## Suivre une phrase

Dans [l'exemple d'égalité](../exemples/egalite.txt), l'hypothèse commence par « число x дорівнює числу y ».

1. Le découpage sépare les mots, les variables et la ponctuation.
2. VESUM rattache « числу » au lemme « число ». Un lemme est la forme sous laquelle on cherche un mot dans le dictionnaire.
3. La table des noms distingue plusieurs sens de « число ». Le domaine exige la catégorie `quantity`. Le projet associe explicitement ce sens au type `Nat` de Lean.
4. Le verbe « дорівнює » exige un complément au datif. La règle obtenue a pour sujet x, pour relation l'égalité et pour complément y. Dans « натуральному числу y дорівнює натуральне число x », le datif reste le complément malgré sa position initiale.
5. Les grammaires française et anglaise fournissent deux lectures indépendantes. Chacune doit conserver l'hypothèse et la conclusion ukrainiennes. La comparaison accepte, entre autres, « y supérieur ou égal à x » pour « x inférieur ou égal à y ».
6. Lean contrôle les quatre équivalences puis vérifie un cas concret et la règle générale. Il contrôle aussi le graphe des lemmes. La publication exige le succès de toutes les preuves.

## Où trouver chaque traitement

| Étape | Source | Règle de refus |
| --- | --- | --- |
| Alpha, lecture | [lecture.c](../src/lecture.c) | Encodage, alphabet, nombre de lignes ou taille incorrects |
| Bêta, morphologie | [morpho.c](../src/morpho.c) | Export VESUM absent ou différent de la version prévue |
| Gamma, lexique | [lexique.c](../src/lexique.c) | Lemme sans rôle déclaré ou sens indécis |
| Delta, syntaxe | [ukrainien.c](../src/ukrainien.c) | Cas, accord ou nombre d'analyses incompatibles |
| Lambda, interprétation | [langue.h](../src/langue.h) et [ukrainien.c](../src/ukrainien.c) | Terme ou prédicat sans interprétation sur les naturels |
| Triangulation | [grammaire.c](../src/grammaire.c) et [logique.c](../src/logique.c) | Une traduction diverge de l'ukrainien |
| Graphe lexical | [miroir.c](../src/miroir.c) | Projection invalide ou cycle entre groupes |
| Preuve | [preuve.c](../src/preuve.c) et [verification.c](../src/verification.c) | Témoin absent, obligation non démontrée ou échec de Lean |

Les lettres désignent des responsabilités. En C, la construction d'un fait et le choix de son interprétation ont lieu ensemble. Les liens du graphe décrivent le contexte lexical. Un lien entre deux mots ne permet pas de déduire une proposition arithmétique.

## Les cinq triplets

| Fichier | Hypothèses | Conclusion ukrainienne |
| --- | --- | --- |
| [borne](../exemples/borne.txt) | Aucune | x + 1 > x |
| [egalite](../exemples/egalite.txt) | x = y | x ≤ y |
| [negation](../exemples/negation.txt) | x ≥ 5 | x ≠ 0 |
| [somme](../exemples/somme.txt) | Aucune | x + y = y + x |
| [transitivite](../exemples/transitivite.txt) | x < y et y < z | x < z |

Chaque module contient un témoin qui satisfait les hypothèses et la conclusion. Il réfute ainsi la règle universelle obtenue en niant la conclusion. Un autre théorème démontre la règle initiale pour toutes les valeurs naturelles. Le test de transitivité retire aussi la prémisse y < z dans les trois langues. Même si les traductions concordent encore, Lean refuse la règle affaiblie du côté des hypothèses.

## Limites

Le projet a choisi la voie déterministe. Il couvre un fragment de l'arithmétique des naturels avec la bibliothèque standard de Lean 4. Les règles explicites d'accord et de valence suffisent à construire l'arbre de ce fragment. TagText apporte un contrôle linguistique externe pendant les tests.

Le projet ne traite ni la prose libre ni les idiomes. Il ne contient aucun modèle neuronal, aucun analyseur général de dérivation ukrainienne et aucun import complet de СУМ-20. Les cycles sont traités par condensation. La preuve porte sur la traduction formelle. Une erreur commune aux trois grammaires reste possible. Les définitions attendues dans [le fichier de référence](../tests/attendu.txt) permettent de relire ce choix indépendamment du compilateur.

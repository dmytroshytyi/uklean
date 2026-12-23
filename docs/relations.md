<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Définir des relations en ukrainien

uklean | Auteur — Dmytro Shytyi

Écrire `Відношення.` au début du texte pour donner un sens local à des mots,
des identifiants ou des verbes inventés. Le moteur rapproche des suites de
mots de même longueur. Chaque mot précédé de `$` représente une place libre.
Une même variable garde la même valeur dans toute la règle.

## Relier une vente à une livraison

Copier le bloc dans l’[atelier](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)
et choisir « Analyser le texte ukrainien ». Pour essayer le même texte dans
le terminal, enregistrer le bloc dans `magasin.txt` puis lancer
`build/uklean analyser < magasin.txt > Magasin.lean`.
La commande `build/uklean semantique --auto` reconnaît le même préambule.

```text
Відношення.
Оріон постачає молоко в магазин Супермаркет.
Лада купує молоко в магазині Супермаркет.
Олена купує хліб в магазині Супермаркет.
Іра купує молоко в магазині Крамниця.
Якщо $фірма постачає $товар в магазин $заклад і $хто купує $товар в магазині $заклад, то $фірма та $хто пов’язані.
Чи Оріон та $покупець пов’язані?
Чи Оріон та Олена пов’язані?
Чи Оріон та Іра пов’язані?
```

Lean affiche `$покупець→Лада = affirmé / ouvert / ouvert`.
Le produit et le magasin doivent coïncider. Le premier résultat cite les
phrases 1, 2 et 5. Olena achète un autre produit. Ira achète dans un autre
magasin. Les faits fournis ne permettent donc pas de conclure pour elles.
On peut ajouter `Не Оріон та Іра пов’язані.` pour nier explicitement la dernière
proposition. Seule sa réponse passe alors de `ouvert` à `nié`.

## Décrire les propriétés des relations elles-mêmes

La variable `$r` peut prendre la place du verbe. Une seule règle sert alors
à toutes les relations dont le texte déclare la propriété.

```text
Відношення.
Транзитивне досягає.
Симетричне сусідить.
Обернене містить належить.
Якщо Транзитивне $r і $x $r $y і $y $r $z, то $x $r $z.
Якщо Симетричне $r і $x $r $y, то $y $r $x.
Якщо Обернене $r $s і $x $r $y, то $y $s $x.
R1 досягає R2. R2 досягає R3. R3 досягає R4.
R1 сусідить R2. R2 містить P7.
Чи R1 досягає R4?
Чи R2 $зв’язок R1?
Чи P7 належить $кому?
Чи R4 досягає R1?
```

La transitivité donne un chemin de R1 à R4. La symétrie fournit
`$зв’язок→сусідить`. La relation inverse fournit `$кому→R2`. Le chemin
de retour reste indéterminé. Les trois propriétés ont été écrites dans
le texte. Aucune liste de verbes ne les active automatiquement.

Pour exprimer une hiérarchie, écrire par exemple
`Якщо $x тип $a і $a підтип $b, то $x тип $b.`.
Pour composer deux relations différentes, écrire
`Якщо $x володіє $y і $y містить $z, то $x контролює $z.`.
Pour identifier les boucles, demander `Чи $x досягає $x?`.
Plusieurs variables dans une même question donnent les combinaisons
attestées, dans l’ordre de leur première apparition.

## Construire une règle qui manque pour atteindre un but

Le [guide d’exploration](exploration.md) complète cet exemple binaire avec
les règles à plusieurs arguments, la recherche d’un fait manquant,
la comparaison des prédictions, les analogies et le partage des règles.

Dans ce bloc, personne n’a écrit la définition de `охоплює`. La dernière
question porte sur `доступний через`. Le moteur doit donc trouver une règle
intermédiaire utile au calcul.

```text
Відношення.
A містить B. B містить C. A охоплює C.
D містить E. E містить F. D охоплює F.
G містить H. H містить I.
Якщо $x охоплює $y, то $y доступний через $x.
Чи I доступний через G?
```

La réponse initiale reste `ouvert`. En rapprochant les observations sur
les couples (A, C) et (D, F), le moteur propose une règle réutilisable.

```text
Якщо $x містить $z і $z містить $y, то $x охоплює $y.
```

Avec cette hypothèse, il déduit `G охоплює I`, puis `I доступний через G`.
Dans l’atelier, le bouton « Ajouter comme hypothèse et vérifier » ajoute
la règle au champ ukrainien et relance l’analyse. On peut la modifier ou
la supprimer. La réutilisation entre textes demande un export et un import explicites. Dans le terminal,
repérer les lignes qui commencent par `-- Hypothèse` dans le module vérifié.
Elles indiquent le numéro de la question, le nombre de couples observés, le
résultat conditionnel et le texte de la règle. Ajouter au texte la seule règle
choisie pour la réutiliser.

### Conditions de la recherche

- La recherche démarre pour une question sans variable dont les deux
  signes restent inconnus. Le but peut comporter plusieurs mots.
- Pour le parcours binaire direct, le moteur prend les faits explicites de la forme
  `A verbe B`, avec deux arguments distincts et sans contradiction sur le fait.
  Il essaie une prémisse puis deux, dans les deux sens de parcours. Il peut
  proposer une conclusion positive ou négative. Deux couples ordonnés
  distincts doivent illustrer la même règle. Un doublon ou plusieurs
  chemins pour le même couple ne fournissent qu’un exemple.
- Chaque règle est d’abord essayée séparément sur le texte initial.
  Les [combinaisons](raisonnement.md) reçoivent leurs propres preuves. Le moteur
  conserve une règle si elle permet de résoudre une question ouverte, sans
  créer de contradiction, même indirecte. La présentation cite la première
  question résolue par cette règle. Plusieurs hypothèses peuvent expliquer
  les observations et donner des réponses opposées.
- Lean recalcule les exemples, la saturation et le statut conditionnel.
  Le théorème `siHypothese` sépare les prémisses fournies par le texte et
  la nouvelle règle. Deux exemples ne démontrent pas une loi universelle.
- Le lecteur essaie au plus 2 048 schémas avec un budget global de douze
  millions d’essais de jointure, et affiche au plus huit propositions individuelles.
  Il réserve une phrase pour tester la règle. Il signale les recherches
  interrompues. Les limites de la déduction ordinaire restent applicables.

## Règles de lecture

| Construction | Sens |
| --- | --- |
| `A r B.` | Un fait signé positivement |
| `Не A r B.` | Un fait signé négativement |
| `Якщо $x r $y і не $y s C, то $x t C.` | Il faut les deux faits, y compris la négation explicite |
| `Чи A r B?` | Vérification des deux signes |
| `Чи $x r $y?` | Recherche de couples pour lesquels au moins un signe est établi |
| `Чи не A r B?` | Le signe négatif devient celui demandé |

- Chaque place vaut exactement un mot. Une relation peut en avoir de 1 à 16.
  L’ordre, les majuscules et les formes fléchies sont significatifs.
  `Олена` et `Олені` sont distincts. Pour les rapprocher, on peut écrire
  `Якщо $x пише Олені, то Олена отримує_лист $x.`.
- Les mots acceptent les lettres ukrainiennes et latines ASCII, les chiffres
  ASCII et, après le premier caractère, le trait d’union, le soulignement
  et les apostrophes `'`, `’`, `ʼ`. Un mot tient dans 63 octets, signe `$` compris.
- `Якщо`, `і`, `то`, `Чи`, `Не` et `не` sont réservés. La négation précède
  le motif entier. Chaque variable de la conclusion doit déjà apparaître
  dans une condition. Les variables sont locales à la phrase.
- Les questions ne créent aucun fait. Si les deux signes sont établis, la
  réponse est `conflit`. Une contradiction ne se propage que par les règles
  écrites. Une recherche sans résultat donne `ouvert`.
- Chaque tour ajoute uniquement des faits nouveaux. Un cycle sans point de
  départ ne donne aucun fait. Un cycle avec un point de départ se stabilise.
  La première justification de chaque fait ne cite que des tours antérieurs.

## Ce que Lean contrôle

Le [lecteur C17](../src/relations.c) conserve le texte intégral, calcule les
liaisons et mémorise les témoins. Le [générateur](../src/relations_lean.c)
produit les théorèmes nécessaires aux réponses établies, y compris les deux
signes d’un conflit. Chaque théorème suppose explicitement que l’interprétation
respecte les faits et les règles du texte. Le noyau vérifie les substitutions.

Le [module Lean](../lean/Relations.lean) démontre que la jointure énumère
exactement les substitutions satisfaisant les conditions (`jointureExacte`).
Si un tour supplémentaire ne donne rien de nouveau, `clotureExacte` caractérise
les faits obtenus comme ceux qui sont vrais dans toute interprétation respectant
les phrases. Lors de l’exécution, `#eval` compare les mots et la ponctuation au
texte original, recalcule les conséquences depuis l’ensemble vide, contrôle la
saturation et compare les réponses aux propositions du C17.

Le terminal publie le module après vérification. La page autonome génère le
module localement et distingue cette génération de son exécution dans Lean.
Le sens des symboles vient des hypothèses écrites. Le lecteur ne garantit
ni leur vérité extérieure, ni une interprétation de toute prose possible.

Pour une règle à une seule condition, le moteur ne relit que les faits
du dernier tour. Les règles à plusieurs conditions gardent les faits
précédents pour les joindre aux nouveaux. Cette forme d’[évaluation
semi-naïve](https://pages.cs.wisc.edu/~paris/lecture-notes/lecture9.pdf)
est appliquée dans les deux moteurs. Lean vérifie à la fin que chaque
règle est satisfaite sur la totalité des faits. Pour les blocs de 64
phrases ou plus, il traite les preuves successivement afin de contenir
la mémoire. Le test de profondeur porte sur une chaîne de 254 règles,
une question et un fait à préciser.

Le bloc accepte au plus 16 000 unités UTF-16, 256 phrases, 16 conditions par
règle, 32 variables par phrase, 1 024 faits signés, 256 réponses et 2 000 000
d’essais de jointure. Un dépassement interrompt la production. Les limites
de temps et de mémoire de Lean et la taille de sortie de l’atelier s’appliquent
également. La construction du projet complet conserve ses dépendances VESUM.
Après compilation, les deux commandes ci-dessus lisent le bloc sans dictionnaire.

Voir le [diagramme UML](relations.puml). Lancer `make test-relations` pour
rejouer les exemples, les refus et les tentatives de falsification dans
un dossier sans index lexical.

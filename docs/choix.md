<!-- Author : Dmytro Shytyi , date 23:12:2026 -->
# Choisir des hypothèses pour plusieurs questions

uklean | Auteur — Dmytro Shytyi

Saisir chaque bloc dans l’atelier, ou l’enregistrer puis exécuter

    build/uklean analyser < entree.txt > Probleme.lean

Le moteur compare des changements possibles. La réponse initiale reste
celle du texte saisi. Ouvrir une solution pour voir les phrases concernées
et les conséquences avant de décider. L’ajout, la suppression et la réponse
à une demande de précision relancent l’analyse. On peut annuler le dernier
changement. Les modèles de réseau de ce guide sont fictifs.

## Choisir une seule condition pour deux questions

~~~text
Відношення.
Якщо $x готовий, то $x приймає пакети.
Якщо $x готовий, то $x надсилає пакети.
Якщо $x має дозвіл, то $x приймає пакети.
Якщо $x знає маршрут, то $x надсилає пакети.
Чи R1 приймає пакети?
Чи R1 надсилає пакети?
~~~

Les deux dernières règles suffisent avec deux observations distinctes.
Le fait « R1 готовий. » suffit à lui seul pour les deux premières règles.
L’atelier retient ce changement unique. Ce fait reste une hypothèse.

## Départager deux scénarios

~~~text
Відношення.
Якщо $x має живлення і $x активний, то $x доступний.
Якщо $x має живлення і не $x активний, то не $x доступний.
Якщо $x має живлення, то $x відповідає.
Чи R1 доступний?
Чи R1 відповідає?
~~~

Le moteur examine les huit sous-ensembles de trois ajouts. Deux d’entre
eux résolvent les deux questions au prix de deux observations. Les deux
supposent une alimentation et concluent que R1 répond. Ils divergent sur
la disponibilité. La question « Чи R1 активний? » les départage. Une
réponse « oui » ou « non » ajoute seulement cette observation. Le moteur
ne confirme pas l’alimentation à la place de l’utilisateur.

Le volet « Moins de modifications » permet aussi de vérifier un seul fait,
l’alimentation. La dernière question reçoit alors une réponse, la première
reste ouverte. Le moteur présente un exemple pour chaque coût inférieur
qui augmente strictement le nombre de réponses déterminées.

## Garder une option silencieuse dans les deux branches

~~~text
Відношення.
Якщо $x увімкнений, то $x відповідає.
Якщо не $x увімкнений, то не $x відповідає.
Якщо $x автономний, то $x відповідає.
Якщо $x налаштовано, то $x готовий.
Чи R1 відповідає?
Чи R1 готовий?
~~~

Trois solutions se valent. Une prévoit que R1 est allumé, une autre indique
le contraire. La troisième repose sur l’autonomie et ne dit rien sur
l’allumage. Chacune des deux réponses au sujet de l’allumage reste donc
compatible avec deux des trois solutions initiales. Une nouvelle analyse
peut découvrir d’autres solutions après la réponse.

## Réutiliser une règle apprise

~~~text
Відношення.
A запитує X. A очікує X.
B запитує Y. B очікує Y.
R1 запитує Пакет.
R2 запитує Звіт.
Чи R1 очікує Пакет?
Чи R2 очікує Звіт?
~~~

Les deux observations d’apprentissage suggèrent une règle. L’ajouter
une seule fois résout deux demandes distinctes. Les hypothèses issues
d’une induction, d’une analogie ou d’un transfert gardent les contrôles
d’origine décrits dans le [guide du raisonnement](raisonnement.md).

## Réparer des preuves redondantes

~~~text
Відношення.
R1 підключений. R1 має резерв. R1 вимкнений. R1 знеструмлений.
Якщо $x підключений, то $x працює.
Якщо $x має резерв, то $x працює.
Якщо $x вимкнений, то не $x працює.
Якщо $x знеструмлений, то не $x працює.
Чи R1 працює?
Чи R1 підключений?
~~~

Retirer une seule observation laisse subsister la contradiction. Supprimer
les phrases 3 et 4 donne deux réponses affirmatives. Retirer les phrases 1
et 2 donnerait une réponse négative à la première question mais ferait
perdre la seconde. La comparaison collective exclut cette correction.

~~~text
Відношення.
R1 підключений. R1 вимкнений.
Якщо $x підключений, то $x працює.
Якщо $x вимкнений, то не $x працює.
Чи R1 працює?
Чи R1 підключений?
Чи R1 вимкнений?
~~~

Dans ce dernier cas, chaque suppression qui dissiperait la contradiction
ferait perdre une réponse acquise. Aucune correction admissible ne figure
dans le domaine examiné. Le volet des retraits individuels montre encore
les effets des suppressions à titre de diagnostic.

## Critères et garanties

1. Le [moteur C17](../src/relations_choix.c) sépare les ajouts pour au moins
   deux questions ouvertes et les retraits pour au moins une question en
   conflit. Il considère les questions sans variable et compte une seule
   fois les répétitions d’un même motif, même avec le signe opposé.
2. Chaque comparaison porte sur les opérations indiquées dans la page.
   Pour les ajouts, la recherche utilise les règles proposées et les
   appuis des sous-buts. Pour les retraits, elle privilégie les faits des
   deux preuves opposées, puis examine d’autres faits du texte. Les
   occurrences identiques restent distinctes. Les règles, les questions
   et les correspondances entre domaines ne sont jamais retirées.
3. Chaque combinaison repart du texte initial. Un ajout ne doit créer
   aucun conflit, même indirect. Un retrait doit préserver les réponses
   déjà déterminées aux questions sans variable. Il ne peut pas faire
   disparaître les deux signes d’un conflit visé.
4. Le moteur maximise le nombre de cibles devenues déterminées, puis
   minimise le nombre de changements. Chaque changement coûte une unité.
   Il conserve tous les ex æquo au meilleur score. Un accord entre eux
   indique une conséquence commune sous ces hypothèses. Il ne transforme
   jamais cette conséquence en fait du texte initial.
5. Pour préciser une observation parmi les ajouts, le moteur choisit le
   fait qui minimise le plus grand nombre de scénarios encore compatibles
   après une réponse positive ou négative. Une réponse inconnue reste
   compatible avec les deux branches. Le premier maximum de l’élimination
   garantie départage les égalités. Sans élimination garantie, aucune
   question prioritaire n’est posée.
6. Le [module Lean](../lean/Choix.lean) vérifie les origines, les libellés,
   la séparation des groupes, les conséquences, les scores, les paliers,
   le nombre exact de solutions, les exemples et la précision choisie.
   Le théorème `choixOptimal` établit le critère de classement sur la liste
   évaluée. Le théorème `optimumProduit` établit que deux optimums restent
   optimaux lorsque leurs gains et coûts s’additionnent. Les vérifications
   sur les données du texte utilisent `#eval`. L’atelier autonome génère
   ce module. Le terminal le vérifie avec Lean.

## Examiner davantage de combinaisons

Considérons trois magasins indépendants. Chacun possède deux observations
incompatibles. Une correction peut conserver l’une ou l’autre.

```text
Відношення.
Північ працює. Не Північ працює. Чи Північ працює?
Центр працює. Не Центр працює. Чи Центр працює?
Захід працює. Не Захід працює. Чи Захід працює?
```

Six suppressions possibles donnent 64 combinaisons. Le moteur calcule
trois tables de quatre lignes, soit douze lignes locales. Il trouve
huit corrections de même rang. Chacune retire trois observations.
Aucune des trois réponses ne fait l’unanimité.

1. Le [compilateur de groupes](../src/relations_lots.c) calcule les
   faits possibles avec tous les ajouts ou avant tout retrait. Il recense
   les justifications de chaque fait, y compris les chemins redondants.
2. Chaque application d’une règle relie ses prémisses variables et sa
   conclusion. Les deux signes d’un même fait restent ensemble. Une
   règle proposée relie toutes ses applications. En mode ajout, un fait
   initial déjà établi reste disponible sans réunir les groupes.
3. Chaque groupe est calculé par blocs de 64 combinaisons. Un bit à 1
   signifie que le fait est présent. La conjonction utilise ET, les
   preuves alternatives utilisent OU. La propagation continue tant
   qu’un fait gagne au moins une combinaison.
4. Le moteur additionne les gains et les coûts indépendants. Il multiplie
   les effectifs et combine les paliers pour chaque coût. Les masques
   globaux suivent l’ordre des opérations du texte affiché.
5. Lean reconstruit les applications de règles, refuse une séparation
   injustifiée et recalcule les tables sur des entiers de précision
   arbitraire. Il contrôle aussi les réponses communes et les deux
   branches d’une clarification sur la totalité des meilleurs scénarios.

| Situation testée | Combinaisons couvertes | Lignes locales | Résultat |
| --- | ---: | ---: | --- |
| 52 conditions indépendantes | 4 503 599 627 370 496 | 104 | 52 réponses pour 52 ajouts |
| 22 conditions liées | 4 194 304 | 4 194 304 | 2 réponses pour un seul ajout |
| 10 conflits indépendants | 1 048 576 | 40 | 1 024 solutions de coût 10 |

La couverture indique la taille du produit cartésien. Le nombre de lignes
locales mesure la somme des tailles des tables. Pour 52 conditions
indépendantes, le moteur évalue 104 lignes. Il ne parcourt pas le produit
ligne par ligne.

## Limites et restitution

Le domaine contient jusqu’à 52 changements par mode. Les masques entiers
restent exacts dans JavaScript. Un groupe peut contenir 22 changements.
Les tables C17 disposent de 24 Mio, de 8 192 instances de règles et de
32 millions d’opérations sur blocs pour la propagation par tentative.
La mémoire requise dépend du nombre de faits dans chaque groupe.
Si un groupe dépasse la largeur admise, le moteur écarte l’opération
excédentaire, reconstruit les groupes et signale la réduction. Si la
mémoire ou le calcul manque, il réduit le domaine ou écarte la comparaison.
Seules les opérations de la liste affichée font partie du classement.
L’optimalité porte sur ce domaine fini. Le moteur conserve les
[autres limites](raisonnement.md).

Les 64 premiers exemples au plus sont affichés, par masque croissant.
Le calcul des accords, des effectifs, des ajouts communs et de la
question prioritaire tient compte de toutes les solutions optimales.
Les détails de chaque exemple sont créés à sa première ouverture.

Dans le fichier Lean, chaque bit d’un masque correspond à une opération
dans l’ordre des libellés, à partir du bit de poids faible. La liste
`couverture` donne la taille du produit, les lignes locales, l’effectif
optimal et les états communs. Un zéro signale une réponse ouverte ou
non unanime. La liste `bilan` contient le gain, le coût, le masque commun,
l’indice de la précision (0 si absente), puis les deux comptes de
compatibilité. La ligne suivante donne les numéros des questions.
Chaque autre ligne donne un masque et les états correspondants
(0 ouvert, 1 affirmé, 2 nié, 3 conflit).

Voir le [diagramme UML](relations.puml). Lancer `make test-relations`,
`node tests/wasm/test.js --page` et, avec Playwright et Chromium,
`python3 -B tests/relations_atelier.py`.

## Références

- M. Arenas, L. Bertossi et J. Chomicki, [Consistent Query Answers in Inconsistent Databases](https://marceloarenas.cl/publications/pods99.pdf), 1999. Le guide reprend l’idée de comparer les réponses entre réparations. Le critère de coût et les contraintes de conservation sont propres à uklean.
- P. Rodler et al., [RIO, Minimizing User Interaction in Ontology Debugging](https://isbi.aau.at/ontodebug/Rodler-etal_rr2013.pdf), 2013. Les prédictions positives, négatives et absentes inspirent la sélection d’une question. Le calcul local maximise l’élimination garantie en un pas.
- T. Sang et al., [Combining Component Caching and Clause Learning for Effective Model Counting](https://homes.cs.washington.edu/~beame/papers/cachet.pdf). La décomposition en composantes indépendantes motive le calcul du produit des effectifs.
- S. Ramprasath, [Exhaustive Bit-Parallel Simulation Using SIMD Extensions](https://arxiv.org/abs/2612.07223). Le moteur utilise des mots C17 portables de 64 bits.

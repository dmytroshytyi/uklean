<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Combiner plusieurs formes de raisonnement

uklean | Auteur — Dmytro Shytyi

Saisir chaque bloc dans l’[atelier](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)
ou exécuter la commande suivante avec un fichier contenant le bloc.

    build/uklean analyser < entree.txt > Probleme.lean

Le bouton sous « Définir ses propres relations » peut ajouter le préambule
au texte. Chaque ligne de la justification donne le fait, la phrase utilisée
et les numéros des étapes antérieures. Le numéro 0 dans les commentaires
« -- Déduction » du fichier Lean désigne les preuves du texte initial.
Un autre numéro désigne un scénario indépendant. Les règles suivent le
[format des relations](relations.md). Chaque variable représente un mot.

## De la logistique au réseau

~~~text
Відношення.
A запитує X. A очікує X.
B запитує Y. B очікує Y.
R1 запитує Пакет.
Якщо $x замовив $y і $x відкритий, то $x приймає $y.
Аналогія логістика замовив мережа очікує.
Аналогія логістика відкритий мережа активний.
Аналогія логістика приймає мережа отримує.
Якщо $x отримує $y, то $y доставлено $x.
Чи Пакет доставлено R1?
~~~

La question 11 reste ouverte. Deux observations suggèrent qu’une demande
entraîne une attente. La règle 6 appartient à la logistique. Les trois
correspondances permettent de la transposer au réseau. Dans le scénario 2,
le moteur combine les ajouts suivants.

| Origine | Ajout proposé |
| --- | --- |
| Analogie | Якщо $x очікує $y і $x активний, то $x отримує $y. |
| Induction | Якщо $x запитує $y, то $x очікує $y. |
| Abduction | R1 активний. |

La demande de R1 permet alors de déduire une attente, puis une réception
et enfin une livraison. Chaque ajout est nécessaire dans ce groupe. Le
retrait de l’un d’eux suffit à rouvrir la question. Il existe aussi une
explication plus directe si l’utilisateur peut confirmer la réception.

« Ajouter le groupe et vérifier » insère les trois lignes visibles dans
le texte. « Rétablir le texte précédent » permet de revenir en arrière.
Chaque ajout devient une hypothèse explicite. L’export des règles comprend
les règles inscrites dans le texte et exclut les faits. L’atelier autonome
génère le code Lean. Le terminal exécute Lean avant de publier le module.

## Trouver plusieurs faits manquants

~~~text
Відношення.
R1 бачить R2.
Якщо $x бачить $y і $y активний і не $y заблокований, то $x працює.
Чи R1 працює?
~~~

La variable $y reçoit la valeur R2 grâce à la première phrase. Il manque
deux observations, « R2 активний. » et « не R2 заблокований. ». Le second
fait exige une négation explicite. À lui seul, chacun laisse la question
ouverte. Le moteur écarte un groupe qui crée une contradiction, y compris
dans une conséquence indirecte.

## Transposer une règle apprise

~~~text
Відношення.
Київ обслуговує Центр. Київ постачає Центр.
Львів обслуговує Захід. Львів постачає Захід.
Аналогія логістика обслуговує мережа бачить.
Аналогія логістика постачає мережа досягає.
R1 бачить R2.
Чи R1 досягає R2?
~~~

Aucune règle de départ n’est donnée. Le moteur généralise deux exemples
logistiques, contrôle la règle dans le domaine source, puis en transpose
les prédicats. Le texte proposé pour le réseau est
« Якщо $x бачить $y, то $x досягає $y. ». Seule cette dernière règle
figure dans les hypothèses du résultat conditionnel. Une correspondance
manquante ou ambiguë interdit le transfert concerné.

## Distinguer une disjonction d’un fait établi

~~~text
Відношення.
Якщо $x онлайн, то $x зберігає.
Якщо не $x онлайн, то $x зберігає.
Чи R1 зберігає?
~~~

Si R1 est en ligne, il sauvegarde. S’il est explicitement hors ligne,
il sauvegarde aussi. Le théorème parCas1_2 porte sur l’alternative
« R1 онлайн » ou « не R1 онлайн ». Il conserve cette hypothèse de
couverture. Les deux signes sont des propositions indépendantes dans
ce modèle. Quand le texte n’établit aucun signe, la réponse initiale
reste ouverte.

## Examiner une contradiction et ses dépendances

~~~text
Відношення.
R1 активний. R1 заблокований.
Якщо $x активний, то $x працює.
Якщо $x заблокований, то не $x працює.
Чи R1 працює?
~~~

Le texte établit les deux signes de la réponse. Retirer la première
phrase laisse une réponse négative. Retirer la deuxième laisse une
réponse positive. Pour chaque retrait, le moteur recalcule les conséquences
à partir de zéro. Un autre chemin peut maintenir la réponse. Dans ce cas,
aucun changement n’est annoncé. Une suppression n’est appliquée que sur
décision de l’utilisateur. Cette analyse mesure une dépendance logique
dans le texte et ne démontre aucune causalité physique.

## Remonter jusqu’aux observations

~~~text
Відношення.
Якщо $x має живлення і $x налаштовано, то $x готовий.
Якщо $x готовий і $x бачить R2 і не $x заблокований, то $x пересилає пакети.
Якщо $x готовий і $x має маршрут, то $x досягає мети.
Якщо $x пересилає пакети і $x досягає мети, то $x доставляє пакет.
Чи R1 доставляє пакет?
~~~

Les deux branches utilisent la même condition « R1 готовий ». Le moteur
la traite une seule fois. La première proposition demande de confirmer les
deux conclusions intermédiaires. Le groupe de cinq faits permet de repartir
des observations. Il suffit de confirmer une seule fois que R1 a une
alimentation et qu’il est configuré. Ces deux faits servent aux deux branches.

Dans l’atelier, ouvrir « Préciser cette hypothèse » sous une condition.
Ajouter cette condition seule, ou lire puis ajouter le fait contraire. Le
moteur reprend le texte et recalcule les possibilités. Pour une règle,
seul l’ajout est proposé. Une règle rejetée ne donne aucune règle inverse.
« Rétablir le texte précédent » permet d’annuler le dernier changement.

Le [graphe de recherche](../src/relations_buts.c) part des deux signes
de chaque question ouverte sans variable. Chaque sous-but signé occupe
une seule entrée. Une règle relie le but à toutes les conditions qui
lui manquent. Deux règles différentes offrent des chemins alternatifs.
Une variable doit prendre sa valeur dans le but ou dans une liaison trouvée.
Les conséquences possibles des règles candidates peuvent suggérer une
liaison. Le moteur vérifie chaque groupe depuis le texte original, sans
ajouter les conséquences de règles absentes de ce groupe.

Les ensembles d’hypothèses remontent dans le graphe jusqu’à stabilisation.
L’union élimine les doublons. Lorsqu’un ensemble suffit déjà pour le même
but, ses extensions sont écartées. Un cycle retrouve une entrée existante.
Il ne peut pas justifier une réponse à lui seul. Les observations proposées
restent des hypothèses, y compris dans un cycle.

## Comparer plusieurs solutions

Le [guide des choix](choix.md) explique comment résoudre plusieurs questions
à la fois, identifier les hypothèses communes, départager les variantes et
examiner les corrections qui préservent les autres réponses.

## Garanties et limites

- La profondeur dépend du graphe. Le texte et les ajouts doivent tenir
  ensemble dans les 128 phrases du lecteur. Chaque règle accepte jusqu’à
  huit prémisses. Les [budgets communs](exploration.md) restent applicables.
- Le graphe accepte 1 024 sous-buts signés et 2 048 arcs. Il conserve
  jusqu’à 24 règles candidates et huit ensembles incomparables par table,
  y compris lors des unions partielles. Les ensembles sans confirmation
  intermédiaire ont priorité, puis les plus petits. Le moteur propose
  jusqu’à quatre scénarios et les présente par taille croissante.
  Une limite de ressources peut laisser des scénarios inexplorés. L’absence
  de scénario ne démontre pas l’impossibilité.
- Un groupe est minimal par inclusion pour la question citée. Cela ne
  garantit pas le minimum absolu du nombre de conditions. Le retrait d’une
  hypothèse ne crée aucune déduction nouvelle dans ce langage monotone.
  Il suffit donc d’examiner les retraits individuels.
- Le [module Lean](../lean/Relations.lean) vérifie séparément les origines,
  la saturation, les réponses et les retraits. Le noyau vérifie les
  dérivations conditionnelles, la preuve par cas et le lemme sousEnsemble.
  Les contrôles de calcul sur chaque entrée sont exécutés par #eval.
- Pour les réponses établies sans variable, le moteur examine jusqu’à
  64 retraits de phrases justificatives et signale jusqu’à huit changements.
  Il commence par les contradictions et dispose d’un budget séparé de
  deux millions de tentatives de jointure.
- Le moteur ne prête aucun sens extérieur aux identifiants. Les liens
  entre domaines viennent des correspondances saisies. Les hypothèses
  issues d’un scénario ne constituent jamais des exemples pour un autre.

Voir le [diagramme UML](relations.puml). Lancer la cible make test-relations
pour rejouer les six exemples, leurs variantes et les tentatives de falsification.

Le test `node tests/wasm/test.js --page` parcourt les 2 048 sous-ensembles
des onze observations d’une chaîne de dix règles. Seul l’ensemble complet
permet d’affirmer la conclusion. Pour tester les actions dans la page à
deux largeurs avec Playwright et Chromium installés, exécuter

    python3 -B tests/relations_atelier.py

La variable d’environnement `CHROMIUM` peut indiquer le chemin du navigateur.

## Références

- [Exécution tabulée](https://www.swi-prolog.org/pldoc/man?section=tabling).
  Le moteur réutilise le principe de mémorisation des sous-buts.
  Le calcul est local en C17 et les tables sont recréées à chaque analyse.
- O. Ray, [HAIL, Hybrid Abductive-Inductive Learning](https://www.doc.ic.ac.uk/research/technicalreports/2003/DTR03-6.pdf),
  2003. Le moteur reprend l’idée de combiner l’induction et l’abduction.
- J. de Kleer, [An Assumption-Based TMS](https://dekleer.org/Publications/An%20Assumption-Based%20TMS.pdf),
  1986. Les scénarios reprennent l’idée d’ensembles minimaux d’hypothèses.
- A. Meliou et al., [The Complexity of Causality and Responsibility for Query Answers and non-Answers](https://www.vldb.org/pvldb/vol4/p34-meliou.pdf),
  2010. Le retrait d’une prémisse permet de tester une dépendance de réponse.

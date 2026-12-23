<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Atelier interactif

uklean | Auteur — Dmytro Shytyi

## Saisir un texte quelconque

[Ouvrir l’atelier](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html) et saisir un texte en ukrainien.
Sur la page autonome, le code apparaît après une courte pause. Le bouton
« Produire le code Lean 4 » lance aussi la lecture. Chaque modification
invalide le résultat précédent.

La page ne contient ni catalogue d’énoncés, ni corrigés, ni sorties de Lean.
Les formulations de ce guide servent à tester les règles. Les jeux de mesure
restent séparés de l’atelier. La commande facultative `--cahier` concerne
uniquement le terminal.

Depuis une [fiche de diagnostic](diagnostic.md#examiner-une-décision),
l’atelier propose d’insérer l’énoncé après un clic. Le champ s’ouvre vide
et une saisie en cours est préservée. Le lien transporte le texte ukrainien
seul. Vérifier le texte inséré, puis lancer la compilation. Sur un écran
étroit, la page fait défiler la question de clarification si le lecteur
doit choisir une hypothèse.

Le bouton « Analyser le texte ukrainien » lit uniquement le champ ukrainien.
Il conserve les mots inconnus et examine les faits, même si une demande de
calcul ou de modélisation a échoué. Les traductions manuelles restent hors de
cette analyse. Une formule citée dans le texte reste une donnée.
Le bouton « Produire le code Lean 4 » permet de revenir à la compilation.

![Activités de l’analyse libre](lecture.svg)

## Déterminer ce qui tient dans une durée ou un budget

Saisir « Скільки можна разів стрибнути за хвилину якщо 1 стрибок займає 15 секунд? ».
Une minute vaut 60 secondes. Quatre sauts prennent 60 secondes. Cinq en
prendraient 75. Pour la durée disponible T et la durée unitaire d, le
registre vérifie les deux bornes `n × d ≤ T < (n + 1) × d` dans Lean 4.

Le même calcul s'applique à un coût, une longueur, une masse, un volume
ou une quantité d'objets. Les liens peuvent se suivre dans les deux sens.
La formulation détermine la grandeur inconnue et la règle d'arrondi.

| Question | Exemple | Réponse |
| --- | --- | --- |
| Maximum entier | Скільки разів можна стрибнути за хвилину, якщо один стрибок триває 17 секунд? | 3 |
| Minimum entier | Одна коробка вміщує 6 яблук. Скільки коробок потрібно для 25 яблук? | 5 |
| Durée totale | Якщо один стрибок займає 15 секунд, скільки секунд потрібно на 5 стрибків? | 75 |
| Durée unitaire | Скільки секунд триває один стрибок, якщо 4 стрибки займають 1 хвилину? | 15 |
| Production à cadence constante | За 2 хвилини виготовляють 4 деталі. Скільки деталей можна виготовити за 5 хвилин? | 10 |
| Reste après le maximum | Скільки секунд залишиться з хвилини, якщо один стрибок триває 17 секунд? | 9 |
| Solde après une quantité imposée | Скільки секунд залишиться після 3 стрибків за хвилину, якщо один стрибок триває 15 секунд? | 15 |
| Manque pour un objectif | Скільки секунд бракує для 5 стрибків за хвилину, якщо один стрибок триває 15 секунд? | 15 |
| Faisabilité | Чи вистачить хвилини на 4 стрибки, якщо один стрибок триває 15 секунд? | true |
| Chaîne de rapports | На одну іграшку потрібно 3 деталі. Одна деталь коштує 5 грн. Скільки іграшок можна виготовити за 100 грн? | 6 |

Les actions se succèdent à cadence constante, sans pause ni chevauchement.
Un tarif par groupe est proportionnel. Le modèle ne déduit pas de remise,
de coût fixe ou d'obligation de commander un groupe entier. Un mois civil
ne donne pas une durée fixe en secondes. Si le texte demande « скільки
часу », la réponse garde l'unité de l'unique durée déclarée.

La question peut précéder, séparer ou suivre les conditions. Elle peut
former une phrase distincte. « За хвилину скільки разів можна стрибнути, якщо
стрибок триває 15 секунд? » et « Якщо один стрибок триває 15 секунд,
то скільки разів ти зможеш стрибнути за хвилину? » donnent le même
résultat. La durée peut aussi être exprimée en millisecondes.

Le [lecteur](../src/registre_repetitions.c) rapproche les formes d'un nom
avec VESUM. Il accepte aussi le même verbe dans les deux propositions,
comme « Щоб свиснути, потрібно 10 секунд. Скільки разів можна свиснути за хвилину? ».
Le passage d'un verbe à un nom différent, par exemple de « стрибнути »
à « стрибок », nécessite un lien linguistique connu. Le lecteur rapproche
aussi les formes régulières « сканувати » et « сканування » quand le
dictionnaire atteste les deux lemmes. Deux activités
différentes, une durée nulle, des devises incompatibles ou une condition
incomplète empêchent cette lecture. La preuve vérifie le calcul issu
de la lecture retenue.

Pour reproduire les essais, consulter le [diagramme UML](repetitions.puml)
et les [questions de contrôle](../tests/registre.tsv). Après la construction,
lancer `make test-atelier`. Dans le terminal, une question seule suffit.

~~~sh
printf '%s\n' 'Скільки можна разів стрибнути за хвилину якщо 1 стрибок займає 15 секунд?' |
    build/uklean semantique --auto > build/Sauts.lean && lean build/Sauts.lean
~~~

## Combiner plusieurs ressources

> На один набір потрібно 2 олівці та 3 зошити. Є 9 олівців і 17 зошитів. Скільки наборів можна зібрати?

Quatre ensembles utilisent huit crayons et douze cahiers. Le cinquième
exigerait dix crayons. En gardant les deux premières phrases, on peut
changer la question sans changer les données.

| Question | Réponse |
| --- | --- |
| Скільки олівців залишиться? | 1 |
| Скільки зошитів залишиться? | 5 |
| Чи можна зібрати 5 наборів? | Ні |
| Скільки олівців бракує для 6 наборів? | 3 |

Le [lecteur](../src/registre_repetitions.c) crée une demande à partir du
texte. Le [solveur](../src/registre_ressources.c) reçoit les mesures et leurs
dimensions. Il propage les rapports une fois dans les deux sens. Pour chaque
ressource, il divise la quantité disponible par la consommation unitaire.
La plus petite limite détermine le maximum réalisable. À l'inverse, pour
acheter assez de kits afin de couvrir plusieurs besoins, la plus grande
limite détermine le minimum nécessaire. Seuls les objets comptés imposent
un arrondi entier. Lean vérifie toutes les inégalités pour l'entier retenu
et l'impossibilité de l'entier voisin dans le sens demandé.

Une action peut être définie dans le texte, puis reprise par son lemme.
« За 5 хвилин сканують 3 сторінки. Скільки сторінок можна сканувати за
20 хвилин? » donne 12. Remplacer « сканувати » par « друкувати » empêche
le calcul. La construction « Щоб надрукувати один плакат, потрібно
3 аркуші та 2 хвилини » relie de même une action à son produit.

Dans une cadence simple, « За 5 хвилин редагують 5 статей. Скільки статей
можна редагувати за 12 хвилин? » donne 12. Même si « статей » a plusieurs
lectures, le calcul reste identique. Pour un génitif pluriel ambigu ou
absent de VESUM, le lecteur garde un terme local si la forme est répétée
à l'identique et le prédicat est confirmé. La trace indique
`cadenceLocale`. Cette lecture n'ajoute aucune entrée au dictionnaire.
Une variante verbale en « ое » peut reprendre la graphie « оє » si le
dictionnaire confirme la fonction grammaticale attendue.

Les limites portent sur un seul produit à la fois, avec des rapports
constants entre dimensions distinctes. Pour un maximum, chaque ressource
terminale doit avoir une borne. Une conversion intermédiaire peut relier
des pièces à leur coût. Deux stocks de même dimension, une alternative
avec « або » ou un cycle contradictoire provoquent un refus. Le modèle
ne planifie pas les tâches parallèles et ne répartit pas un stock partagé
entre plusieurs produits concurrents.

## Encadrer un minimum ou un maximum global sur un domaine continu

Pour chercher entre les points d'une grille, écrire une demande comme
celle-ci dans le champ ukrainien ou la transmettre à `uklean semantique --auto`.

```text
Знайди глобальний мінімум функції (x^2-2)^2 на відрізку [0; 2] з точністю 0,000001.
```

Le résultat est `181/128 | 0 49/268435456`. La partie gauche donne un
point du domaine. Les deux valeurs de droite encadrent le minimum global.
La valeur au point proposé vaut 49/268435456, à moins de 0,000001 du
minimum. Le minimum exact est atteint en √2. Le témoin rationnel est
donc une approximation. La tolérance porte sur **la valeur de la
fonction**. Elle ne donne aucune distance au point optimal.

```text
Знайди глобальний максимум x*(1-x) для x від 0 до 1 з точністю 0,01?
```

Pour un maximum, la valeur au point proposé est la borne inférieure.
Pour un minimum, c'est la borne supérieure. Quand elles coïncident,
la valeur optimale est exacte. Plusieurs variables sont possibles.

```text
Неперервна оптимізація.
Нехай x від 0 до 1.
Нехай y від 0 до 1.
Мінімізуй (x-0,25)^2 + (y-0,75)^2.
```

La réponse `1/4 3/4 | 0 0` indique un minimum exact de zéro. Les
fonctions nommées, les opérations et les puissances du lecteur
d'expressions sont utilisables ici. Sans précision explicite, le mode
continu utilise 0,001. Les bornes sont finies, incluses et données par
des entiers ou des décimaux. Le raccourci `на [a; b]` emploie la
variable x. L'intervalle peut aussi être réduit à un point.

Le mode continu accepte un objectif et jusqu'à huit axes indépendants.
Les conditions supplémentaires, les tables de valeurs isolées et le
pas de grille sont refusés. Une fonction inconnue entre deux mesures
peut y avoir un minimum très étroit. Sans information supplémentaire,
ces mesures ne permettent donc pas de certifier la réponse.
Le mode discret ci-dessous reste disponible pour plusieurs objectifs.

### Déroulement du calcul et portée de la preuve

1. Évaluer une enveloppe de la fonction sur toute la boîte et essayer
   ses deux sommets opposés et son centre.
2. Retenir la meilleure valeur atteinte et la comparer à la meilleure
   borne encore possible sur toutes les boîtes.
3. Si l'écart est trop grand, couper la boîte la plus prometteuse sur
   son axe le plus large. Les deux moitiés partagent la frontière.
4. Publier le point, les deux bornes et le certificat seulement si la
   largeur de l'encadrement respecte la tolérance.

Lean 4 rejoue les coupes, vérifie que le témoin appartient au domaine,
recalcule sa valeur et contrôle l'écart. Le théorème `optimalite`
porte sur **tous** les points rationnels de la boîte. Le théorème
`extensionContinue` établit la même inégalité à la limite pour les
suites qui approchent l'image rationnelle au sens de `Approche`.
La densité des rationnels et la continuité donnent ce passage pour
les valeurs réelles. Le module emploie `Std` et les fractions. Il
ne construit pas les nombres réels de Mathlib. La page autonome génère
le certificat. Le serveur local le soumet au noyau avant publication.

Chaque dénominateur doit être séparé de zéro sur chaque boîte finale.
Une évaluation indéfinie, un dépassement arithmétique ou un budget
épuisé interrompt le calcul. Les fractions réduites ont des composantes
signées de 64 bits. Le lecteur limite la profondeur à 60 et le nombre
de boîtes finales au minimum de 256 et du quotient entier de 4 096 par
le nombre de nœuds de calcul. Il ne rend aucun optimum partiel.

### Calculer la variation et apprendre une procédure

Pour une formule explicite, le moteur natif peut déduire une borne de
Lipschitz, chercher un optimum exact et conserver les étapes vérifiées.
Voir [l’apprentissage, les exemples TeX et les limites](apprentissage.md).

### Fournir une autre fonction en C17

L'[interface de calcul](../src/optimisation_continue.h) accepte deux
représentations. Elles permettent d'utiliser une fonction absente de
la grammaire sans ajouter un mot au lecteur.

- `uklean_optimiser` reçoit une fonction qui encadre toutes les valeurs
  sur chaque boîte fermée. Les encadrements doivent se resserrer quand
  la boîte rétrécit. Une réponse négative demande une subdivision,
  sauf pour une évaluation ponctuelle où le calcul échoue.
- `uklean_optimiser_module` reçoit une évaluation ponctuelle avec
  erreur bornée et un majorant de variation ω. Si chaque coordonnée
  varie d'au plus r, alors la variation de la fonction doit être au
  plus ω(r). Une valeur comprise entre a et b au centre fournit
  l'enveloppe [a − ω(r), b + ω(r)].

Le [test C17](../tests/continu.c) traite √|x − 1/3| avec ω(r) = √r.
Il fournit lui-même les bornes par dichotomie. Lancer
`make build/test-continu && build/test-continu` pour reproduire le test.
L'API C admet jusqu'à 4 096 boîtes finales. Elle suppose les bornes
fournies par l'appelant correctes. Lean ne certifie pas du code C
externe. Vérifier `CONTINU_OK` avant de lire la sortie.

Voir le [diagramme d'activité](continu.puml).

## Calculer une dépendance non linéaire et comparer plusieurs objectifs

Une variable de décision parcourt une grille finie. Les deux bornes sont
incluses. Sans pas explicite, les bornes sont entières et le pas vaut 1.
Un pas positif doit atteindre exactement la dernière borne.

```text
Знайди максимум x^2+y та мінімум x для x від 0 до 4 і y від 0 до 4 за умови x+y <= 4?
```

Le même modèle peut se lire dans l'ordre des calculs.

```text
Нехай x від 0 до 4.
Нехай y від 0 до 4.
Умова x + y ≤ 4.
Максимізувати x^2 + y.
Мінімізувати x.
```

La grille contient 25 décisions. On en conserve 15 après la contrainte.
Le front de Pareto contient les quatre lignes suivantes.

| x | y | Maximiser x² + y | Minimiser x |
|---:|---:|---:|---:|
| 0 | 4 | 4 | 0 |
| 2 | 2 | 6 | 2 |
| 3 | 1 | 10 | 3 |
| 4 | 0 | 16 | 4 |

Par exemple, (1, 3) donne 4 au premier critère. La décision (0, 4)
donne aussi 4 et coûte moins sur le second critère. Elle domine donc
(1, 3). Une décision domine une autre quand elle est au moins aussi
bonne sur chaque critère et strictement meilleure sur au moins un.
Les ex æquo restent visibles. Le moteur ne choisit aucun poids.

Pour évaluer des fonctions composées, donner un seul paramètre à chaque
fonction et définir les noms avant de les utiliser. Les identifiants
sont des mots et la casse est ignorée. Les appels récursifs sont refusés.

```text
Нехай f(t) = t^2 + 1. Нехай g(t) = f(t)*2.
Нехай x від -2 до 2 з кроком 0,5.
Мінімізуй g(f(x)).
```

Le minimum vaut 4 en x = 0. Pour obtenir toutes les valeurs admissibles,
remplacer la dernière phrase par `Обчисли g(f(x)).` On peut aussi écrire
`Обчисли (3-5)^3 + 2.` pour obtenir −6 sans construire de grille.
Les expressions acceptent les parenthèses, les quatre opérations,
`^` suivi d'un entier de −32 à 32, `модуль(x)`, `мін(x;y)` et `макс(x;y)`.
Une puissance précède le signe unaire. Écrire `(-x)^2` pour élever
l'opposé au carré. La virgule et le point servent de séparateur décimal.

Une table représente une dépendance quelconque connue aux points
de la grille, même si on ne dispose d'aucune formule.

```text
Змінна ціна від 0 до 3.
Таблиця ризик = [3; 7; 2; 4].
Максимізувати ціна і мінімізувати ризик.
```

On obtient les couples (prix, risque) égaux à (2, 2) et (3, 4).
Déclarer tous les axes avant la table. Fournir une valeur entière ou
décimale par combinaison avant filtrage, en faisant varier le dernier
axe le plus vite. Une table peut aussi intervenir dans un calcul.

Les contraintes `Умова` et `Обмеження` précèdent les objectifs et
s'appliquent dans l'ordre du texte. Comparer avec `<`, `≤`, `=`, `≠`,
`≥`, `>`, `<=`, `!=` ou `>=`. Placer `Умова x != 0.` avant `1/x`
pour écarter zéro. Si une division par zéro reste possible ou si un
calcul dépasse la capacité des fractions signées sur 64 bits, la demande
échoue entièrement. Un modèle valide sans décision admissible donne `[]`.

Le mode automatique du terminal (`uklean semantique --auto`) et la page
produisent le même module. Lean 4 vérifie le domaine des divisions et
recalcule les valeurs du modèle traduit. Pour une optimisation, il prouve
que chaque décision éliminée est dominée et qu'aucune décision retenue ne
l'est. La page autonome présente le calcul avant l'exécution de Lean.
Le serveur local exécute Lean avant de publier le module.

Cette garantie porte sur la grille déclarée. Elle ne s'étend ni aux
valeurs entre deux pas ni à l'interprétation linguistique du texte.
Le lecteur accepte au plus 256 jetons, 8 axes, 8 tables, 16 fonctions,
32 contraintes, 8 objectifs et 256 points avant filtrage. Le produit du
nombre de points par le nombre de nœuds de calcul est limité à 8 192.
Pour l'optimisation, le produit des nombres de points admissibles, de
décisions retenues et de critères est limité à 4 096. En cas de
dépassement, aucun front partiel n'est publié.

Voir le [diagramme d'activité](pareto.puml).

## Interroger les faits du texte

Pour relier plusieurs sujets et compléments ou raisonner sur des mots
inventés, ouvrir un bloc [de relations libres](relations.md) avec
`Відношення.`. La lecture ordinaire ci-dessous reste inchangée sans ce préambule.

Les déclarations alimentent un graphe. Le statut `description` indique
l’absence de question. Pour une interrogation fermée, le moteur recherche
une justification et la justification contraire. Lean recalcule les
déductions à partir des propositions reconnues.

Le mot interrogatif « Хто » en début de question ouvre la place du sujet.
Le moteur essaie les sujets cités hors des questions, dans l’ordre du texte.
Il réutilise le même prédicat pour chacun. Les conditions écrites dans le
texte peuvent donner des réponses supplémentaires. Une personne mentionnée
uniquement dans une autre question ne devient pas candidate.

Une question peut aussi porter sur un complément du verbe.

| Mot initial | Place recherchée | Contrôle |
| --- | --- | --- |
| Що | Objet direct | Nom inanimé |
| Де | Lieu | Cas locatif |
| Кому | Destinataire | Cas datif |
| Чим | Instrument | Nom inanimé à l’instrumental sans préposition |

Le moteur compare les rôles après les avoir triés. Il conserve le sujet, la
forme du verbe et les autres compléments. Un changement d’ordre est donc
possible. Un changement de personne, de temps ou d’objet peut rendre la
réponse indéterminée. Chaque réponse garde la forme rencontrée dans le texte.
Le statut à côté du mot indique ce que le modèle permet de déduire.

| Statut | Interprétation dans le modèle |
| --- | --- |
| `affirmé` | Le texte permet d’établir le prédicat demandé. |
| `nié` | Le texte établit son contraire. |
| `ouvert` | La lecture ou la justification manque. |
| `conflit` | Les deux affirmations ont un appui. |

Un identifiant alphanumérique commençant par une lettre ou un nom entre
guillemets peut désigner une entité absente de VESUM. Quand un nom commun
le précède, sa flexion indique le rôle et l’étiquette conserve l’identité.
Les noms sont comparés en minuscules. Le lecteur ne tire aucune propriété
du choix d’un nom. Deux lectures grammaticales concurrentes ne permettent
pas de remplacer le sujet par une variable.

Le domaine comprend au plus 128 propositions et 128 réponses individuelles.
Les noms tiennent dans 63 octets UTF-8. Les limites de spécialisation
interrompent la déduction et rendent le statut `ouvert`. Une réponse décrit
les sujets du texte, sans établir une liste exhaustive des objets du monde.
Le [guide sémantique](semantique.md) détaille les autres hypothèses.

## Examiner le vocabulaire

Le bouton « Mots et lemmes seuls » demande explicitement le décompte des
mots, même si un calcul a été refusé. Voici les lectures pour ce bouton.

| Entrée | Lecture possible dans Lean |
| --- | --- |
| Кіт спить. | `r "кіт" "спати" none` |
| Я читаю книжку. | `r "я" "читати" (some "книжка")` |
| Les deux phrases ensemble | `#eval` affiche 5 |

Le tableau des relations suggère un sujet, un verbe et parfois un complément.
La rubrique « Lectures lexicales » donne les couples distincts de lemme et
de catégorie disponibles dans les index compacts. Une forme peut apparaître
sur plusieurs lignes. Un tiret indique un lemme indéterminé ou une forme
absente des index. La colonne de droite précise le cas rencontré.
Lean vérifie que la recomposition des segments restitue le texte du champ.
La vérité des deux phrases reste une question distincte.

## Compter les coins d’un appartement

Saisir la question dans le champ ukrainien.

> Скільки кутів в прямокутній квартирі?

Le modèle est le contour rectangulaire du logement vu en plan. Un coin
associe une extrémité de l’axe horizontal à une extrémité de l’axe vertical.
Lean énumère ces paires, vérifie que chacune apparaît exactement une fois
et affiche `4`. Les cloisons ne font pas partie du contour.

Le programme conserve la question ukrainienne et produit les deux lectures
du modèle, « Combien de coins dans un rectangle ? » et « How many corners
in a rectangle? ». Décocher « Afficher les traductions proposées » masque
ces suggestions. Le programme continue de contrôler les trois lectures.
Une traduction saisie à la main doit correspondre à la forme, à la mesure
et au nombre de figures. Remplacer le rectangle par un carré provoque un
refus, même si les deux contours ont quatre coins.

| Question | Résultat dans Lean |
| --- | --- |
| Скільки вершин має куб? | 8 |
| Скільки кутів у двох прямокутних кімнатах? | 8 en comptant les pièces séparément |
| Скільки діагоналей у багатокутника з 17 сторонами? | 119 |
| Яка сума внутрішніх кутів п’ятикутника? | 540 degrés |
| Скільки кутів у квартирі? | Aucune valeur sans indication de forme |

Une question sans solution reconnue reste sans résultat numérique.
Pour étudier uniquement ses mots, choisir « Mots et lemmes seuls ».

~~~sh
build/uklean semantique --auto < exemples/recits/geometrie.txt > build/Plan.lean
lean build/Plan.lean
~~~

## Poser une question

Saisir une seule des questions du tableau. Cliquer sur « Produire le code Lean 4 ».
Les nombres et les opérations peuvent changer.

| Texte ukrainien | Commande générée | Résultat dans Lean |
| --- | --- | --- |
| Скільки буде 1 + 1 . | `#eval (1 + 1 : Nat)` | 2 |
| Скільки буде один плюс один? | `#eval (1 + 1 : Nat)` | 2 |
| До двох додай три. | `#eval (2 + 3 : Nat)` | 5 |
| Відніми два від семи. | `#eval (7 - 2 : Int)` | 5 |
| Чому дорівнює сума двох і трьох? | `#eval (2 + 3 : Nat)` | 5 |
| Обчисли (12 − 5) × 3. | `#eval ((12 - 5) * 3 : Int)` | 21 |
| Два плюс два дорівнює чотирьом. | `#eval (2 + 2 : Nat)` | 4 |

La première ligne de calcul au-dessus du code reprend la valeur proposée par
uklean. Cliquer sur « Exécuter dans Lean Playground » pour vérifier la preuve
et retrouver la valeur dans « All Messages ». Le bouton local affiche la sortie
de Lean directement dans la page. Pour essayer un refus, remplacer le résultat
de la dernière phrase par « трьом ». Le compilateur signale que l’égalité est fausse.

## Essayer les exercices scolaires

Saisir une question à la fois et vérifier la formule obtenue.

| Saisie | Calcul | Sortie Lean |
| --- | --- | ---: |
| Розв’яжи рівняння: 3(x + 4) = 42 | `42 / 3 - 4` | 10 |
| Обчисли: 1,25 + 3/4 | `5/4 + 3/4` | 2 |
| Знижка 20% становить 16 грн. Скільки гривень заплатили після знижки? | `16 * 100 / 20 - 16` | 64 |

Dans l’équation, remplacer 42 par 54. On trouve 14. La preuve
`substitution` contrôle les deux membres avec cette nouvelle valeur.
Dans une équation, une seule occurrence de x est admise. Une division
par zéro interrompt le calcul. Voir les [règles de lecture](semantique.md#vérifier-un-exercice)
et [les 6 301 exercices évalués](kmit.md).

~~~sh
build/uklean semantique --auto < exemples/recits/algebre.txt > build/Algebre.lean
lean build/Algebre.lean
~~~

## Résoudre un problème en plusieurs phrases

Saisir le paragraphe suivant en une fois. Les retours à la ligne sont facultatifs.

> У мене було 2 яблука. Мені дали ще 3 яблука. Я з’їв одне яблуко. Скільки яблук у мене тепер?

| Phrase | Définition ou commande produite |
| --- | --- |
| У мене було 2 яблука. | `def phrase_1 : Int := 2` |
| Мені дали ще 3 яблука. | `def phrase_2 := phrase_1 + 3` |
| Я з’їв одне яблуко. | `def phrase_3 := phrase_2 - 1` |
| Скільки яблук у мене тепер? | `#eval (2 + 3 - 1 : Int)` |

Lean vérifie que le retrait est possible à la troisième phrase et donne 4.
Pour faire varier la situation, essayer également « На столі лежало 12 книжок.
Зі столу взяли 1 книжку. Скільки залишилося? ». Le résultat est 11.

## Déduire une règle et vérifier les limites de la réponse

Le lecteur distingue les observations, la demande et les valeurs libres.
Les noms viennent de la saisie. Les exemples ne sont pas ajoutés au cahier.

> Зоря(2, 3) = 7. Зоря(4,5)=21. Зоря(3,4) = ?

Avec ces seules observations, les programmes `y + x*x` et `7*(x-1)`
conviennent. Le premier prédit 13, le second 14. Lean vérifie les deux
programmes sur les exemples, puis prouve que les prédictions diffèrent.
Ajoutez `Зоря(5,6)=31.` avant la question pour éliminer le second.

Le moteur essaie les expressions par nombre croissant d’opérations.
Il compare leurs valeurs sur toutes les entrées, y compris celle de la
question. Deux expressions de même comportement sur ces entrées partagent
une seule ligne de calcul. Il suffit de deux prédictions différentes au
coût minimal pour signaler une ambiguïté. Une prédiction seule reste une
hypothèse. Les preuves portent sur les exemples fournis.

Le domaine de recherche comporte de 2 à 16 observations, de 1 à 4 entrées,
les constantes 0 à 10 et au plus trois opérations parmi l’addition, la
soustraction, le produit, le minimum et le maximum. Les entrées et sorties
observées sont des entiers de 0 à 10 000. Les valeurs intermédiaires sont
bornées en valeur absolue à 100 000 000, la table à 24 000 programmes.

Pour un dénombrement, les contraintes associent chaque quantité à un lieu,
un objet et un attribut éventuel. Une information manquante laisse une
variable libre. La sortie 0 puis 1 illustre deux situations possibles.
`лише` ou `тільки` ferme explicitement la liste. Une catégorie est une
étiquette dans ce modèle. Les classes grammaticales de VESUM guident la
lecture sans imposer de lois sur le monde.

## Relier les données du texte

Le lecteur ukrainien traite les noms et les relations dans le texte courant.
Une nouvelle saisie repart à zéro. Les exemples ci-dessous ne nécessitent
aucune entrée dans le cahier.

| Texte | Relation | Résultat |
| --- | --- | --- |
| Маса = об’єм * густина. Густина дорівнює 3. Об’єм = 8. Знайди масу. | 8 × 3 | 24 |
| 1 флар = 5 лювітів. 1 лювіт = 7 зонів. Скільки зонів у 4 фларах? | 4 × 5 × 7 | 140 |
| Кожна синя фішка дає 4 очки, а біла 2. Маю 5 синіх і 3 білих. Скільки очок я набрав? | 5 × 4 + 3 × 2 | 26 |

Dans la première ligne, la masse dépend de deux grandeurs. Le compilateur
enregistre leurs noms, résout les dépendances puis émet les opérations dans
le bon ordre. Les noms inconnus, les cycles et les définitions doubles
bloquent le calcul. Un nom peut comporter jusqu’à quatre mots.

Dans la deuxième ligne, chaque égalité relie deux unités. Pour revenir en
arrière, on inverse le rapport. Deux chemins doivent donner la même valeur.
Un cycle de conversions cohérent est donc valide. Les unités ont un seul mot.

Dans la troisième ligne, le nom ou l’adjectif relie chaque effectif à sa
valeur. Une question peut viser une personne, une catégorie ou un total.
Les formes disponibles dans VESUM aident à reconnaître un mot décliné.
Les terminaisons régulières donnent aussi des candidats pour une unité
inventée. Une ressemblance peut induire une mauvaise association. Il faut
donc lire l’expression affichée avant d’interpréter son résultat.

La même commande produit le programme pour les trois familles. Par exemple,
`build/uklean semantique --auto < exemples/recits/dependances.txt`.
Le calcul rationnel est exact dans les bornes du compilateur. Les lecteurs
limitent le nombre de symboles, la longueur et la profondeur des expressions.
Lean contrôle la formule produite. La fidélité de la lecture du texte relève
des tests linguistiques.

## Définir un format de paquet

La question, les données et le schéma peuvent arriver dans un ordre
quelconque. Les déclarations des champs fixent leur ordre sur le fil.

> Який буде запас після обробки? Запас зменшується на крок.
> Пакет: крок 2 і запас 5. Заголовок має поля запас 1 байт і крок 1 байт.

Le résultat vaut 3. Modifiez le pas à 6. Le résultat devient un rejet.
Chaque règle lit le paquet reçu. Les affectations sont simultanées.
Les opérations admises sont la copie, l’addition, la soustraction et la
multiplication par une constante ou un autre champ. Les tests comparent
deux champs ou un champ et une constante. Une valeur qui déborde entraîne
un rejet. Les 1 à 24 champs ont chacun 1 à 32 bits. Le total est un
multiple de 8, au plus 512 bits.

Lean vérifie les bornes pour toute sortie acceptée. Avec un exemple,
il contrôle aussi les octets, la relecture et la transmission. La sortie
`none` indique un rejet, `some 0` une valeur nulle. Dans les deux cas
`#eval` affiche 0. Sans champ demandé, une acceptation donne 1. Sans paquet
d’essai, le programme fournit la taille de l’en-tête en octets.

Essai local avec `build/uklean semantique --auto < exemples/recits/paquet.txt`.

## Décrire des transitions

Dans le champ de saisie habituel, on peut décrire les règles sans donner
de nom au protocole. Les états et les événements viennent du texte.
Le [lecteur de transitions](politiques.md#décrire-un-automate-par-ses-rôles)
sépare les groupes de mots par leur rôle. La page affiche la trace et les
règles, y compris quand aucune séquence ne les exécute.

> Спочатку сон. Дзвінок переводить сон у рух. Події Дзвінок.

Le départ est l’état 1. La sonnerie mène à l’état 2. Ajoutez une seconde
sonnerie à la liste. En l’absence de règle pour repartir de l’état 2,
le résultat devient 0. Une règle en double ou un événement jamais déclaré
interrompt la génération. Le programme construit une fonction de transition,
prouve la composition des parcours et vérifie chaque étape du scénario.
Les noms restent en commentaire dans Lean.

Pour essayer un cycle, ouvrir [le récit du vent](../exemples/recits/automate.txt).
La commande locale est `build/uklean semantique --auto < exemples/recits/automate.txt`.

## Construire un modèle de protocole

Dans le même champ « Texte libre », saisir
« побудувати математичну модель інтернет протоколу версії чотири ».
Le texte sélectionne le [modèle IPv4](../lean/IPv4.lean) enregistré dans
le compilateur. La page affiche le programme entier. Le nombre 63 correspond
au TTL après un saut dans le scénario de démonstration.

Le modèle transforme une liste d’octets en un datagramme typé. La fonction
`decoder` vérifie la version, la longueur, les indicateurs, la position du
fragment, le TTL et la somme de contrôle. La fonction `saut` enlève une
unité au TTL ou rejette un datagramme qui expire. La fonction `encoder`
recalcule la longueur et la somme de contrôle. La fonction `transmettre`
enchaîne les trois étapes et renvoie `none` dès qu’une étape échoue.

| Texte à saisir | TTL initial | Résultat de `#eval` |
| --- | ---: | --- |
| Змоделюй IPv4. | 64 | 63 |
| Побудуй модель IPv4 з TTL 10. | 10 | 9 |
| Створи математичну модель IPv4 з TTL=1. | 1 | 0, le paquet a expiré |

Le TTL initial peut varier de 1 à 255. La valeur 0 affichée code une
absence de paquet en sortie. Le compilateur vérifie le paramètre avant
d’émettre le scénario. Le texte de la demande ne devient jamais du code.

Pour étudier la fragmentation, saisir « Змоделюй IPv4 з MTU 68. ».
La MTU indique la taille maximale d’un paquet sur le lien. Le scénario
autorise la fragmentation d’un paquet de 115 octets. L’en-tête occupe
20 octets, il reste donc 48 octets par fragment pour les données.
Les 95 octets sont répartis en 48 et 47. Lean vérifie la reconstruction
après le saut. Avec une MTU de 115, un seul paquet suffit.

Le compilateur accepte une MTU de 68 à 65 535 octets. Un TTL de 1
interrompt le transfert. Le modèle lit les options, vérifie leur
longueur et applique le bit de copie. Il traite la fin de liste et
le remplissage. Les données propres aux autres options restent opaques.
Le choix de route, les messages ICMP et la couche transport restent
hors du modèle.

### Exécuter le programme

Après la [préparation du projet](../README.md), utiliser le même compilateur
que pour les problèmes de calcul.

~~~sh
build/uklean semantique --auto < exemples/recits/ipv4.txt > build/Paquet.lean
lean -DwarningAsError=true build/Paquet.lean
make test-lean
~~~

Les théorèmes de Lean contrôlent notamment l’expiration, la décrémentation
du TTL, les adresses et la conservation des données. Les [tests
exécutables](../tests/IPv4.lean) couvrent aussi les 255 TTL initiaux,
les limites de longueur et 160 modifications d’un bit dans l’en-tête
de référence. La somme de contrôle passe de `0xb861` à `0xb961` après
le saut de l’exemple.

Les définitions suivent le format de la [RFC 791, section 3.1](https://www.rfc-editor.org/rfc/rfc791#section-3.1),
la somme de contrôle de la [RFC 1071](https://www.rfc-editor.org/rfc/rfc1071)
et la règle du TTL de la [RFC 1812, section 5.3.1](https://www.rfc-editor.org/rfc/rfc1812#section-5.3.1).

## Compter les actions répétées

Dans « Texte libre », saisir « Двадцять три каченя крякнули  2 рази. Скільки звуків було? ».
Le lecteur conserve la saisie. Il associe `двадцять три` au groupe et `2 рази`
au cri de chaque membre. Le calcul affiché est `23 * 2`. Lean vérifie 46.
La page précise l’hypothèse de répartition.

| Ce qui change | Réponse |
| --- | ---: |
| `Кожне з 23 каченят крякнуло двічі.` | 46 sons |
| `23 каченяти крякнули загалом 2 рази.` | 2 sons en tout |
| `Скільки разів крякнуло кожне каченя?` après une fréquence individuelle de 2 | 2 fois |

Les [tests](../tests/repetitions.tsv) couvrent aussi les applaudissements,
les sauts, les signaux et les questions placées avant les faits. Chaque
action possède des unités admises. Une question portant sur la durée
d’un cri exige une donnée supplémentaire.

## Relier les faits

Le texte de contrôle décrit
trois personnes. La dernière phrase fournit la quantité de départ.

| Fait | Relation | Valeur |
| --- | --- | ---: |
| У Юрія 7 горіхів. | Youri | 7 |
| У Оксани вдвічі більше горіхів, ніж у Юрія. | Oksana = 2 × Youri | 14 |
| У Марти на 5 горіхів більше, ніж у Оксани. | Marta = Oksana + 5 | 19 |

Le lecteur associe une inconnue à chaque personne. Il résout les relations
ensemble, puis écrit le calcul dans Lean. Il accepte jusqu’à dix personnes
et dix-huit contraintes. Si deux relations se contredisent, aucune
quantité unique ne peut en être déduite.

Dans « Яке число слід додати до 17, щоб одержати 31? », la question
porte sur le terme inconnu. Le lecteur construit `x + 17 = 31`. Lean
vérifie que `14 + 17 = 31`. Pour un transfert, chaque compte est identifié
par une personne et un objet. Donner quatre crayons réduit le solde de
l’un et augmente celui de l’autre. Le nombre total reste le même.

## Reconnaître la personne qui reçoit le don

Saisir « В Олени було 12 яблук. Олена віддала Оксані 5 яблук. Скільки яблук тепер має Олена? ».
Remplacer ensuite la deuxième phrase. Les mêmes nombres donnent deux soldes.

| Phrase | Donneur | Destinataire | Stock final d’Олена |
| --- | --- | --- | --- |
| Олена віддала Оксані 5 яблук. | Олена | Оксана | 12 - 5 = 7 |
| Олені віддала Оксана 5 яблук. | Оксана | Олена | 12 + 5 = 17 |
| Оксана віддала 5 яблук Олені. | Оксана | Олена | 12 + 5 = 17 |

Pour ajouter un don, insérer « Олена віддала Ірині 3 яблука. » juste
avant la question du deuxième exemple. La page affiche les deux transferts
dans l’ordre, puis `12 + 5 - 3 = 14`. Dans le code Lean, `mots1` et `mots2`
contiennent les deux phrases découpées. Le théorème `etapes` vérifie aussi
le solde de 17 après le premier don.
[Essayer de changer le signe du second don](semantique.md#essai-avec-deux-dons).

La page affiche les deux rôles et la forme au datif. Dans « Олені віддала
Оксана », « Олені » répond à la question « à qui ? ». Dans « 3 олені »,
le même mot en minuscule désigne les animaux comptés. Le dictionnaire
fournit les deux sens. La construction de la phrase permet de choisir.

Pour contrôler la lecture, ajouter « не » avant « віддала ». L’atelier
refuse le don nié. Dans le module positif, ajouter seulement `"не",` avant
`"віддала"` dans `mots` fait aussi échouer Lean. La liste ne correspond
plus à la phrase originale. Voir [l’essai reproductible](semantique.md#essai-avec-une-négation).

Quand plusieurs prénoms restent possibles pour un tiers, l’atelier les
affiche séparés par une barre oblique. Lean vérifie que chacun donne le
même solde à la personne interrogée.

Dans le tableau, le stock initial d’Оксана reste inconnu. Demander son solde ou le total
des deux personnes suspend le calcul. Voir le [contrôle dans Lean](semantique.md#vérifier-le-sens-du-don).

Les [32 reformulations](../tests/paraphrases.tsv) ont été rédigées
séparément des règles. Au premier passage, 13 réponses sur 28 étaient
exactes, une était fausse et 14 manquaient. Après examen et correction,
les 28 résultats sont exacts. Les quatre questions incomplètes restent
sans réponse numérique. Ce lot est désormais un test de régression.

## Changer la question en gardant les mêmes nombres

Dans « Texte libre », saisir « Було 4 книги. Додали ще 3 книги. Скільки книг
додали? ». Le verbe de la question désigne l’ajout. Lean affiche `3`. Remplacer
la dernière phrase par « Скільки книг стало? ». La question porte maintenant
sur le stock final. Lean évalue `4 + 3` et affiche `7`.

Voici quatre autres exemples à essayer séparément.

| Texte à saisir | Formule | Résultat |
| --- | --- | ---: |
| Мені 13 років. Скільки мені буде через 5 років? | `13 + 5` | 18 |
| Я купив 2 яблука по 7 грн і 5 груш по 6 грн. Скільки заплатив? | `2 * 7 + 5 * 6` | 44 |
| Телефон коштує 300 гривень. Знижка 30%. Скільки заплачу? | `300 - 300 * 30 / 100` | 210 |
| З 4 яблук виходить 6 порцій. Скільки порцій вийде з 12 яблук? | `6 * 12 / 4` | 18 |

Les [résultats sur 1 319 problèmes](corpus.md) indiquent les constructions
qui restent à traiter. Les instructions telles que « Розрахуйте » peuvent
se terminer par un point. Une instruction reconnue sans calcul déterminé
laisse le bouton d’exécution désactivé.

## Choisir une relation

Chaque lecteur en C recherche les rôles des nombres. Les lecteurs
de même priorité doivent proposer la même formule. Si deux lectures
diffèrent, la compilation s’arrête. Le calcul se fait sur des fractions
exactes et les divisions exigent une preuve de diviseur non nul.

| Quantité demandée | Exemple de raisonnement | Essais |
| --- | --- | --- |
| Prix du panier | Additionner les produits des quantités et des prix | [Achats](../tests/achats.tsv) |
| Durée payée | Retirer les pauses puis appliquer le taux horaire | [Temps](../tests/durees.tsv) |
| Écart entre deux quantités | Retrouver la quantité de départ et le sens de la comparaison | [Comparaisons](../tests/comparaisons.tsv) |
| Total du groupe | Vérifier le nombre de groupes et les unités par groupe | [Groupes](../tests/groupes.tsv) |
| Moyenne | Diviser la somme pondérée par l’effectif total | [Moyennes](../tests/moyennes.tsv) |
| Mesure | Convertir dans la même unité avant de compter | [Mesures](../tests/mesures.tsv) |

Si le prix dépasse l’épargne et que le salaire horaire manque, le lecteur
garde le taux comme inconnue. Le même mécanisme sert pour le nombre de
tours sans distance par tour. [Deux exemples](cahier.md#lorsquune-donnée-manque)
montrent comment compléter le calcul.

## Suivre plusieurs personnes ou plusieurs objets

Modifier la dernière question du texte de contrôle.

> У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього?

| Question | Ce que le compilateur retient | Résultat |
| --- | --- | --- |
| Скільки яблук всього? | Les deux stocks, `3 + 5` | 8 |
| Скільки яблук у Василя? | Les pommes de Vassyl | 5 |
| Яка різниця? | L’écart entre les deux quantités, `5 - 3` | 2 |

On peut aussi écrire « Скільки яблук разом, якщо у Маші 3 яблука, а у Василя
5 яблук? » ou « У Маші три яблука, а у Василя п’ять. Скільки в них разом яблук? ».
Les nombres en ukrainien peuvent être écrits en lettres jusqu’à 9999.
Le compilateur vérifie les retraits séparément pour chaque personne et chaque
objet. Si une personne a des pommes et des poires, préciser lesquelles compter.
Pour un contrôle indépendant, remplacer les traductions proposées par ses propres
phrases. Une suggestion peut reproduire une erreur de lecture de l’original.

## Lire un récit libre sans modèle de langue

La page conserve le texte ukrainien.

> Третя зірка зберегла двадцять п’ять мрій, а ранковий вітер приніс ще шість. Скільки мрій?

1. « Третя » désigne la position de l’étoile. La quantité de rêves est 25.
2. « приніс ще шість » ajoute 6 rêves. Le nom sous-entendu vient de la première proposition.
3. L’atelier produit `#eval (25 + 6 : Nat)`. Lean renvoie `31`.

Remplacer « приніс ще » par « забрав » et relancer la génération. Le résultat
devient 19. Le programme C17 utilise les formes du dictionnaire VESUM et les
rôles des mots. Le navigateur travaille localement jusqu’au clic sur le bouton
d’exécution dans Lean Playground.

| Texte à essayer | Calcul retenu | Résultat |
| --- | --- | --- |
| Зранку продавчиня виклала 25 булочок. До обіду продала 12, потім додала ще 8 і продала 5. Скільки булочок залишилося на прилавку? | `25 - 12 + 8 - 5` | 16 |
| На склад доставили шість ящиків, по вісім пляшок у кожному. Скільки всього пляшок доставили? | `6 * 8` | 48 |
| Двадцять чотири листівки поділили порівну між шістьма учнями. Скільки листівок отримав кожен учень? | `24 / 6` | 4 |
| У Марка було 6 олівців, а в Інни 2. Марко віддав Інні 3 олівці. Скільки олівців тепер у них обох разом? | `6 + 2 - 3 + 3` | 8 |

L’étiquette de lecture automatique indique que les versions française et anglaise
expriment le calcul déduit. Comparer la formule avec l’énoncé. Lean vérifie son
résultat. La fidélité de la lecture du récit reste à apprécier séparément.

Si une donnée manque, préciser le récit. Si le texte reste difficile à analyser,
la rubrique « Formulation libre et choix de l’opération » permet aussi de définir
une expression à la main. Cette option est distincte de la lecture automatique.

## Relier des quantités et des unités

Dans « Texte libre », saisir les phrases ci-dessous. Le moteur construit une
formule à partir des nombres et de leurs rôles. Ces calculs passent directement
par les rationnels de Lean. Ils ne demandent ni traduction ni formule du cahier.

| Texte à essayer | Calcul | Résultat exact |
| --- | --- | --- |
| Знайди 3/4 від 60. | `60 * (3 / 4)` | 45 |
| Зошит коштує 9 грн. Знижка 30%. Скільки заплачу? | `9 * (1 - 30 / 100)` | 63/10 |
| Ціна 100 грн. Її підвищили на 20%, потім знизили на 20%. Яка тепер ціна? | `100 * 1,2 * 0,8` | 96 |
| Майстриня бере 5 євро за годину. Вона працює 3 години на день протягом 4 днів. Скільки євро вона заробить? | `5 * 3 * 4` | 60 |

Le [lecteur des parts](../src/parts.c) distingue le tout de ce qui reste.
Une hausse de 20 % porte 100 à 120. La baisse suivante retire 20 % de 120,
soit 24. Les deux opérations donnent donc 96.

Le [lecteur des cadences](../src/ventes.c) relie les unités. Dans le dernier
exemple, des euros par heure multipliés par des heures par jour donnent des
euros par jour. Multiplier par le nombre de jours fournit le revenu demandé.
Si les deux lecteurs proposent des formules différentes, le calcul s’arrête.
Les [tests de fractions](../tests/parts.tsv) et de [ventes](../tests/ventes.tsv)
donnent aussi des exemples de refus.

## Utiliser le terminal

Après la préparation de Lean et de VESUM, exécuter les commandes suivantes.

~~~sh
make
printf '%s\n' 'Скільки буде, якщо до двох додати три?' | build/uklean semantique --auto > build/Question.lean
lean build/Question.lean
build/uklean semantique < exemples/recits/pommes.txt > build/Pommes.lean
lean build/Pommes.lean
printf '%s\n' 'У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього?' | build/uklean semantique --auto > build/Partage.lean
lean build/Partage.lean
build/uklean semantique --auto < exemples/recits/prose.txt > build/Prose.lean
lean build/Prose.lean
~~~

La première commande de compilation prépare les deux traductions à partir
de l’ukrainien. La seconde lit les trois blocs fournis. Les deux dernières traitent un problème à deux personnes et un récit libre. Le compilateur local
lance Lean avant de publier le module sur la sortie standard. La valeur de
`#eval` apparaît déjà sur la sortie d’erreur lors de cette vérification.

## Décrire une progression

1. Saisir les cinq phrases suivantes.
2. Ouvrir « Vérifier le français et l’anglais ». Les traductions proposées sont modifiables. Une correction manuelle désactive les suggestions.
3. Choisir « Produire le code Lean 4 ». Lire la source ou la télécharger. Le bouton `#eval` affiche les deux dernières commandes du module.
4. Choisir « Exécuter dans Lean Playground ». Attendre la fin de la vérification, puis ouvrir « All Messages » dans le volet de droite. Si le navigateur limite les cadres intégrés, utiliser le lien qui ouvre l’éditeur dans un nouvel onglet.

~~~text
Кількість книг 6.
Ще 8.
Ще 10.
Кількість кроків 5.
Разом 50.
~~~

Les trois premiers lots donnent un pas de deux. Les deux derniers lots valent
12 et 14. Lean retrouve 50 livres au total et 50 au dernier décompte. Remplacer
50 par 51 dans le récit fait échouer la preuve du total. Corriger la valeur puis
générer un nouveau module avant de lire les résultats.

## Où les étapes sont-elles exécutées ?

| Étape | Page publique | Serveur local |
| --- | --- | --- |
| Analyse | Compilateur C17 traduit en WebAssembly. Les formes du lexique embarqué sont vérifiées avec VESUM avant la construction. | Compilateur C17 et données contrôlées de VESUM 6.8.6 |
| Génération | Le navigateur produit une source à vérifier. | uklean vérifie les théorèmes avant de rendre le code. |
| Exécution | Le bouton envoie le code généré à [Lean Playground](https://live.lean-lang.org/) pour Lean 4.37.1. Le service affiche ses propres diagnostics. | Le serveur reconstruit le module et exécute Lean 4.37.1 sur la machine. |

La page publique prépare le code sans connexion à Lean Playground. Le bouton
d’exécution demande l’ouverture du service externe avec le code dans l’URL.
Un calcul transmet notamment les nombres et les identifiants des concepts.
**En mode texte, le code envoyé contient tout le texte saisi.** Le bouton
porte alors la mention « Envoyer le texte à Lean Playground ». Pour un travail confidentiel,
utiliser la version locale. Une génération réussie dans le navigateur ne
garantit pas le succès de la preuve. Toujours lire les diagnostics de Lean.

Les [règles de calcul et de comptage](semantique.md) définissent la grammaire admise.
Les traductions automatiques aident à saisir un exemple. Pour tester
l’indépendance des contrôles, saisir ses propres traductions. Une différence
d’objet, d’action ou de quantité bloque la production du module.

## Lancer le serveur local

Suivre la [préparation sous Ubuntu 24.04](demonstration.md) jusqu’à
`make vesum` inclus. Depuis le dépôt, lancer la commande suivante.

~~~sh
make atelier
~~~

Ouvrir [l’atelier local](http://127.0.0.1:8765/) puis choisir « Exécuter en local ».
Le serveur écoute sur la boucle locale et traite une requête à la fois.
Il accepte du texte et reconstruit le code avant chaque exécution. Aucun
éditeur de code arbitraire n’est exposé. Arrêter le serveur avec Ctrl+C.

## Tester ou reconstruire la version web

Avec Node.js 20 ou plus récent et Python 3, exécuter `make test-atelier`
depuis la racine, une fois le serveur arrêté. Le test vérifie les deux
moteurs et confronte les réponses du serveur à une nouvelle exécution du
code affiché. Il contrôle aussi le rejet d’un désaccord ou d’un total faux.

Pour publier une nouvelle version après modification des règles ou du code C,
lancer `make atelier-web`. Cette cible télécharge WASI SDK 35.0 pour Linux
x86_64 dans le dossier de construction si nécessaire, vérifie l’archive,
contrôle les analyses dans VESUM, puis compile le module WebAssembly. Elle
compare les sources produites pour les exemples au résultat natif,
réexécute les évaluations et met à jour [Atelier.html](../demo/Atelier.html).

Le module embarque les contraintes du projet et deux index extraits de VESUM.
Le navigateur décompresse les noms au premier appel et les verbes dès la première
lecture qui peut en avoir besoin. Il utilise `DecompressionStream`. Les conditions
de [VESUM](vesum.md) et les [mentions des bibliothèques liées](../demo/wasm/LICENCES.txt)
sont fournies avec les sources.

Pour vérifier le champ de saisie avec un navigateur tactile simulé, lancer
`python3 tests/saisie.py` avec Playwright pour Python et Chromium installés.
La variable facultative `CHROMIUM` indique le chemin du navigateur. Le test
saisit plusieurs textes, change de langue, vérifie les résultats
dans Lean et contrôle l’absence de requête externe pendant l’analyse.

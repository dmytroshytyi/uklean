<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Construire des règles à partir d’exemples

uklean | Auteur — Dmytro Shytyi

Dans « Ще п’ять. » et « Ще сім. », le nombre change. Un rédacteur indique que les deux phrases ajoutent un lot. Le compilateur en déduit le patron `ще #.` et peut alors interpréter « Ще 11. » sans nouvelle règle. Le signe `#` représente la quantité.

Le mode `semantique` traite les questions arithmétiques, les problèmes en plusieurs phrases et les récits de comptage. Le fichier [recits.tsv](../regles/recits.tsv) donne le sens des actions et les exemples. Le programme C17 construit les patrons, vérifie les trois lectures et prépare les preuves. Lean 4 vérifie le module avant sa publication.

## Interroger le texte avec ses propres règles

Pour relier plusieurs sujets et compléments ou raisonner sur des mots
inventés, ouvrir un bloc [de relations libres](relations.md) avec
`Відношення.`. La lecture ordinaire ci-dessous reste inchangée sans ce préambule.

Le lecteur de discours reconnaît les déclarations, les questions et les règles
ukrainiennes de la forme « Якщо A, то B ». Une règle peut relier plusieurs conditions
à une conséquence. Chaque proposition peut contenir une négation.

```text
Якщо Олена читає, то Петро спить.
Якщо Петро спить, то Марія не працює.
Олена читає.
Чи працює Марія?
```

La troisième phrase satisfait la première condition. Le lecteur en déduit
que Petro dort, puis que Maria ne travaille pas. Lean répond `nié`. Si l’on
retire « Олена читає. », la réponse devient `ouvert`. Les règles seules
ne permettent plus de conclure.

### Rechercher un argument du verbe

Les [questions sur un rôle](atelier.md#interroger-les-faits-du-texte)
utilisent le même graphe que les questions fermées. Pour le sujet, le moteur
essaie chaque entité citée hors des questions. Pour les autres rôles, il
compare les propositions après avoir retiré le seul argument demandé.

Une déclaration ou la conclusion d’une règle donne un candidat. La simple
présence du mot dans une question ou une condition ne suffit pas. Le moteur
instancie la proposition complète, puis Lean recalcule les deux polarités
à partir des faits et des règles. Une règle dont les conditions manquent
peut donc donner un candidat de statut `ouvert`.

La recherche d’un complément porte sur une question simple. Deux arguments
possibles pour le même rôle dans une seule proposition empêchent cette
lecture. Deux propositions distinctes peuvent fournir deux réponses.
La borne globale est de 128 réponses par texte. Au-delà, le moteur signale
une réponse indéterminée.

### Du texte au graphe

Avec VESUM, le lecteur propose un rôle pour chaque argument du verbe, par
exemple sujet, objet ou lieu. Il conserve les formes des mots et les
prépositions. Ainsi « Книгу читає Іван. Чи Іван читає книгу? » donne `affirmé`
malgré le changement d’ordre. Un changement de temps peut donner `ouvert`.

Dans `Discours`, chaque proposition est un sommet. `extrait` retrouve le passage
dans `Texte.original`, y compris les mots inconnus. Un lien relie deux mentions
successives d’un même lemme, la forme de dictionnaire du mot. Lean vérifie avec
`grapheOrdonne` que chaque lien avance vers un sommet existant. Ce graphe est
donc sans cycle. Un lien lexical seul ne justifie aucune déduction.

### Distinguer les arguments et les propriétés

Dans « Тарас передав лист Олені », le datif identifie la destinataire.
Déplacer « Олені » en début de proposition conserve son rôle. Si deux noms
peuvent tous deux être sujet ou objet, le lecteur garde leur ordre relatif.
Il signale cette lecture littérale même si seul le verbe change de place.

« Браму зачинено » décrit un résultat. « Брама зачинена » attribue une
propriété. Les deux expressions ont des représentations différentes.
« Брама не зачинена » nie la seconde. La présence d’un infinitif reste
visible pour distinguer la possibilité d’une action de sa réalisation.

La coordination « Олег читає і працює » reprend le même sujet. L’expression
« Олег має мапу і компас » donne deux possessions dans ce fragment.
Cette décomposition est limitée aux possessions affirmatives. Les verbes
collectifs et la portée de la négation demandent une autre analyse.

### Un même sujet dans plusieurs conditions

```text
Олег — учень. Усі учні навчаються.
Якщо хтось навчається і він читає, то він працює.
Олег читає. Чи працює Олег? Чи працює Марія?
```

La première phrase classe Oleh parmi les élèves. La seconde associe
à chaque élève l’activité d’étudier. Le sujet de « хтось » et celui de
« він » désignent la même variable dans cette règle. Oleh remplit les
deux conditions. Rien ne permet de conclure pour Maria. Remplacer
« Олег читає. » par « Марія читає. » ne suffit pour aucun des deux.

Le lecteur spécialise les règles pour les sujets cités. Il conserve les
conditions dans un tableau, la conclusion et les numéros des propositions.
La page présente un premier ensemble de justifications pour chaque réponse.
Un conflit montre les deux justifications. La présence d’un sujet dans
une question ne le classe dans aucune catégorie.

Une expression inconnue peut servir de symbole littéral. Par exemple,
« Флакса мерумить. » satisfait la condition « Якщо флакса мерумить ».
Cette lecture demande les mêmes mots dans le même ordre après normalisation.
Elle ne confère pas de sens externe à ces mots. La page la signale.

Le [protocole de mesure](mesurer.md) décrit les jeux locaux et deux corpus
externes. Une réponse ouverte peut venir de faits insuffisants ou d’une
lecture grammaticale incomplète.

### Ce que Lean vérifie

Le [moteur](../lean/Inference.lean) reçoit les faits signés et les
règles instanciées. Les identifiants figurent dans le dictionnaire du code
généré. Le C calcule un aperçu. Lean indexe les règles par prémisse et
propage les faits nouveaux. Il vérifie que tous les faits initiaux sont
présents et que toute règle applicable a produit sa conclusion.

Le théorème `deductionsValides` établit la validité des conclusions sous
les hypothèses fournies. `clotureExacte` montre, sous le contrôle de
saturation, que les faits calculés sont exactement ceux de la plus petite
clôture par ces règles. Cette propriété concerne le modèle construit.
La fidélité de la lecture du texte doit faire l’objet de tests distincts.
Le module échoue si le calcul de Lean diffère de l’aperçu en C.

| Statut | Lecture |
| --- | --- |
| `affirmé` | La proposition demandée est établie. |
| `nié` | Sa négation est établie. |
| `conflit` | Les deux sont établies. |
| `ouvert` | Les informations manquent ou la question est ambiguë. |
| `description` | Le texte ne pose aucune question. |

Une question fermée reçoit un statut. Une question portant sur le sujet
reçoit un statut par candidat, dans l’ordre des premières mentions hors
question. Le [guide de lecture](atelier.md#interroger-les-faits-du-texte)
précise comment nommer une entité. Le compilateur construit les candidats
et les atomes. Lean contrôle la longueur des deux listes et recalcule les
réponses à partir des faits, des règles et des noms transmis.
La lecture est bornée à 128 propositions et 48 mots par groupe lu.
Une règle accepte au plus 16 prémisses et une variable de sujet.
Le calcul se limite à 2 048 atomes et 2 048 règles instanciées.
Une saturation des capacités suspend la conclusion. Le texte reste intact.

```sh
build/uklean semantique --auto < exemples/recits/inference.txt > build/Inference.lean
lean build/Inference.lean
```

### Reproduire les deux lectures

```sh
build/uklean semantique --auto < exemples/recits/discours.txt > build/Regles.lean
lean build/Regles.lean
build/uklean semantique --auto < exemples/recits/trajet.txt > build/Trajet.lean
lean build/Trajet.lean
```

Le premier exemple déduit `affirmé` par deux règles écrites dans le texte.
Retirer la première phrase laisse la question ouverte. Les exemples sont
modifiables dans le même champ que les calculs, sans modèle de langue externe.

## Trouver ce que demande la question

Le [lecteur de scènes](../src/scene.c) conserve la quantité, le nom,
le lieu, la propriété et l’activité de chaque groupe. Il utilise VESUM
pour rapprocher les formes fléchies. La question peut précéder les faits.
Elle choisit les groupes à compter. Les nombres de la question ne sont
pas des observations supplémentaires.

| Extrait ukrainien | Lecture retenue | Opération |
| --- | --- | --- |
| Один кіт їсть, один кіт спить, один кіт грається. | Trois groupes supposés distincts | `1 + 1 + 1` |
| Три коти? | Comparaison avec la proposition du lecteur | `solution = 3` |
| Ялинка прикрашена двома іграшками. | Deux objets sur un support | `[2].sum` |
| В пусте літрове відро налили літр води. | État initial vide, capacité de 1 000 ml | `(0 + 1000) / 1000` litres |

Pour les chats, le texte décrit trois activités dans une pièce. La lecture
usuelle suppose trois chats distincts. Elle ne démontre ni la propriété
des animaux ni leur résidence permanente. Remplacer la suggestion par
« Чотири коти? » conserve le total et produit `solution ≠ 4`. Une reprise
comme « той самий кіт » peut rattacher deux activités au même individu.

Le [lecteur de lots](../src/distribution.c) associe chaque quantité à son
unité. Dans trois lots de quatre cahiers, trois multiplie quatre. Si chaque
lot perd un cahier, le retrait porte aussi le facteur trois. Pour des objets
indivisibles, Lean vérifie que le produit du nombre de parts par la part
obtenue reconstitue le total. Un sous-ensemble décrit par « з них » ne
s'ajoute pas à l'ensemble dont il provient.

Le [lecteur de volumes](../src/volume.c) travaille en millilitres entiers.
Le sens d’un transfert dépend de la source et de la destination. La capacité
borne chaque étape. Un dépassement ou un retrait impossible annule le calcul,
même si le solde final semble valable. La réponse en litres peut être une
fraction exacte. Une suite de versements sans état initial ni capacité peut
être lue en supposant le récipient vide au départ. La page et le code Lean
signalent cette hypothèse. Une mesure isolée sans état initial ne suffit pas
pour déterminer le stock restant.

La liste des inclusions lexicales est déclarée dans `sous_classes`.
Une propriété absente, une reprise équivoque ou une catégorie nouvelle
peut empêcher la résolution. Un calcul validé par Lean garantit le résultat
du modèle produit. Le choix du sens reste à contrôler dans le texte.

Pour reproduire les trois lectures avec le compilateur installé et VESUM,
partir de la racine du dépôt.

```sh
for nom in groupes support volume
do
    sed '1d' "exemples/recits/$nom.txt" | build/uklean semantique --auto > "build/$nom.lean"
    lean -DwarningAsError=true "build/$nom.lean"
done
```

La page autonome propose les mêmes textes dans le champ libre. Les
[mesures](mesurer.md) distinguent les corrections des essais sur des
questions encore inédites.

## Suivre un groupe entre deux lieux

« Кіт стрибнув з даху багатоповерхівки на підлогу. Скільки котів залишилось? »
ne précise pas où compter. Le lecteur rattache « багатоповерхівки » au toit.
Il suit un seul animal, sans affirmer que le toit était vide par ailleurs.

| Portée du calcul | Expression | Valeur |
| --- | --- | ---: |
| Membres du groupe encore au départ | `depart` | 0 |
| Membres du groupe arrivés | `arrivee` | 1 |
| Ensemble du groupe | `total` | 1 |

La question « Скільки котів залишилося на даху? » sélectionne la première
ligne. Le verbe, le sujet et les deux lieux sont reconnus par leurs formes
et leurs rôles. La liste des verbes de mouvement admis figure dans
[trajets.c](../src/trajets.c). Un effectif initial explicite doit couvrir
le transfert. Le théorème `conservation` prouve que le déplacement conserve
l’effectif suivi. Il ne donne aucun renseignement sur la santé des participants.

`make test-discours` permute les groupes de mots, les lieux et les négations
dans 544 entrées. Il exécute les modules issus du champ libre dans Lean
et compare leurs résultats aux valeurs calculées par le générateur du test.

## Vérifier un texte libre

```sh
printf '%s' 'Кіт спить. Я читаю книжку.' | build/uklean texte > build/Texte.lean
lean build/Texte.lean
```

Le mode `texte` reçoit le texte seul en UTF-8. Il conserve aussi les mots inconnus.
Dans Lean, `Texte.original` contient la saisie échappée. La fonction `ajouter`
regroupe les caractères par nature. Le théorème `intact` démontre par induction
que la séparation est réversible. Le théorème `restitution` applique ce résultat
à l’original. La commande `#eval` recompte les mots et compare ce nombre à celui
du lecteur C. Elle affiche ici 5. Les chiffres restent dans le texte sans entrer
dans ce décompte. Un trait d’union ou une apostrophe peut relier deux lettres.

La commande `build/uklean analyser < entree.txt` conserve également
l’original. Elle construit le graphe du discours et examine les questions.
Elle peut donc lire une demande qui sort des domaines de calcul. Le statut
`ouvert` signale une réponse indéterminée. La limite du graphe est de 128
propositions. Le module signale une analyse incomplète par `partiel`.

Les deux commandes relèvent les 128 premières formes ukrainiennes distinctes
de 63 octets au plus. Les index compacts de VESUM peuvent donner plusieurs
couples de lemme et de catégorie pour une forme. Le lecteur en conserve
jusqu’à 32. Un lemme vide indique une lecture indéterminée. Le code `?`
signale une forme sans lecture disponible. Le lexique laisse le choix
du sens au lecteur.

Les propositions simples suivent le patron sujet, négation facultative,
verbe et complément facultatif. Une question reste sans assertion. Chaque lecture
de phrase est une proposition paramétrée par une relation `r`. Aucun axiome ne
l’affirme. Une phrase complexe conserve son texte et ses entrées lexicales.

Le champ accepte 16 000 unités UTF-16. Au-delà, le programme demande un texte
plus court. Le plafond de 64 propositions concerne les annotations seules.
La segmentation par lettres est une convention de comptage. Les langues sans
espaces peuvent demander un découpage linguistique différent.

## Associer une forme à une mesure

Le [lexique géométrique](../scripts/geometrie.py) associe des lemmes à
des rôles. À la construction, VESUM fournit les flexions. Dans « Скільки
кутів в прямокутній квартирі? », le nom « квартирі » désigne le support,
l’adjectif « прямокутній » fournit la forme et « кутів » la mesure.
Le même lecteur accepte un nom de figure, une quantité de figures
identiques et un polygone dont l’ordre est donné par son nombre de côtés.

Le [lecteur ukrainien](../src/geometrie.c) et les [contrôles français et
anglais](../src/traduire_figure.c) produisent chacun une question typée.
Le [générateur Lean](../src/figure.c) compare ces trois questions avant
le calcul. Les conventions géométriques portent sur les polygones simples
et sur les solides répertoriés. Les formules de dénombrement et de somme
des angles font partie du modèle. La preuve vérifie le calcul dans ce cadre.
Le [jeu de vérification](../tests/geometrie.tsv) couvre aussi les refus.

## Essayer

Après le [premier lancement](../README.md), exécuter depuis la racine du dépôt.

~~~sh
build/uklean semantique --trace < exemples/recits/poeme.txt > build/Soir.lean
build/uklean semantique < exemples/recits/livres.txt > build/Livres.lean
build/uklean semantique < exemples/recits/lots.txt > build/Lots.lean
~~~

| Texte | Interprétation retenue | Résultat |
| --- | --- | --- |
| [Question](../exemples/recits/calcul.txt) | Addition de deux nombres | 1 + 1 = 2 |
| [Le vent des étoiles](../exemples/recits/prose.txt) | Lecture automatique du récit ukrainien avec `--auto` | 25 + 6 = 31 |
| [Deux personnes](../exemples/recits/partage.txt) | Sélection par propriétaire et par objet | 3 + 5 = 8 |
| [Pommes](../exemples/recits/pommes.txt) | Stock initial et réception | 2 + 3 = 5 |
| [Neuf phrases du poème](../exemples/recits/poeme.txt) | Dix étapes à partir de 1, avec un pas de 2 | 100 fenêtres, dont une seule est retenue au second décompte |
| [Livres](../exemples/recits/livres.txt) | Six étapes à partir de 5, avec un pas de 3 | 5 + 8 + 11 + 14 + 17 + 20 = 75 |
| [Lots](../exemples/recits/lots.txt) | Trois lots cités, sans prolongement | 5 + 9 + 7 = 21 |

La [démonstration du poème](../demo/ArithmetiqueDuSoir.html) conserve sa preuve manuelle. L’exemple des neuf phrases est une nouvelle exécution automatique sur les phrases de comptage du poème. Les passages descriptifs restent en dehors de cet extrait. Une phrase inconnue interrompt la lecture stricte de ce récit.

## Du texte à la preuve

![Diagramme UML du traitement des récits](semantique.svg)

En mode trilingue, écrire une phrase par ligne. Les récits par lots demandent un point final. Placer d’abord le bloc ukrainien, puis le français, puis l’anglais. Les trois blocs ont la même longueur, sans ligne vide. L’en-tête du projet est admis en première ligne.

1. [mots.c](../src/mots.c) normalise les majuscules, les espaces et les apostrophes. Chaque mot ukrainien doit avoir une analyse unique après application des traits dans VESUM 6.8.6. Les nombres en chiffres sont lus directement.
2. [patrons.c](../src/patrons.c) cherche une seule règle par phrase et par langue. Elle produit un événement avec une action, un objet et une valeur.
3. [scenario.c](../src/scenario.c) construit le modèle à partir des événements ukrainiens. Le français et l’anglais doivent restituer ces mêmes événements dans le même ordre.
4. [deduction.c](../src/deduction.c) produit les trois listes, les preuves d’accord et le calcul. Le théorème `interpretation` relie les événements ukrainiens aux quantités calculées. Modifier les trois listes à l’identique peut préserver leur accord tout en invalidant ce théorème.

## Questions et problèmes

Dans [calcul.c](../src/calcul.c), chaque nombre est une feuille de l’arbre. Une opération
relie deux branches. La multiplication et la division ont priorité sur l’addition et la
soustraction. Les parenthèses modifient cet ordre. Les rôles grammaticaux fixent
les opérandes dans les consignes. Ainsi, « Відніми два від семи » se lit `7 - 2`.

Le lecteur [numeraux.c](../src/numeraux.c) reconnaît les nombres ukrainiens de 0 à 9999 en lettres. Les chiffres couvrent la même plage sans zéro initial. Chaque expression accepte jusqu’à 40 nombres et
16 niveaux de parenthèses. Les résultats intermédiaires doivent tenir sur 32 bits
signés. Une division exige un diviseur non nul et un reste nul. La soustraction
et la division utilisent `Int` dans Lean, les autres expressions utilisent `Nat`.

Dans [probleme.c](../src/probleme.c), la première phrase fixe le lieu, l’objet
et le stock initial. Une phrase intermédiaire ajoute ou retire une quantité.
La dernière demande le solde. Les trois lectures doivent conserver le même arbre,
les mêmes actions et le même objet. Par exemple, acheter et recevoir sont deux
actions distinctes, même quand les deux augmentent le stock du même nombre.

Pour un [inventaire](../src/inventaire.c), chaque proposition indique une
personne ou un lieu, un objet, une quantité et une opération. Les noms de
l’original servent de référence. Dans « У Маші 3 яблука, у Василя 5 яблук »,
« яблука » et « яблук » renvoient à « яблуко ». La question choisit un stock,
la somme des stocks d’un même objet ou la différence absolue entre deux quantités.
La lecture conserve le signe de chaque mouvement. Le contrôle compare aussi les
personnes et les objets, même lorsque les totaux coïncident. Un retrait impossible,
une question sans objet identifiable ou deux stocks initiaux pour la même paire
interrompent la compilation.

La commande `make` construit [l’index des formes](../scripts/noms.py) après
`make vesum`. Une forme peut garder plusieurs candidats à l’instrumental
ou [au pluriel après un nombre](vesum.md#index-de-la-lecture-libre).
La question doit départager les candidats pour un décompte par nom.
Les 2 806 291 entrées sont communes au programme natif et au navigateur.
Les [équivalents français et anglais](../src/etiquettes.c) servent à proposer
des traductions. Un nom sans traduction enregistrée garde son lemme ukrainien.
Ce lexique indique comment identifier un objet. Les règles de calcul déterminent
ensuite ce que l’on peut en déduire.

L’option `--auto` accepte un calcul ou un problème en ukrainien seul.
Dans le parcours trilingue, les traductions proposées sont relues par
le compilateur. Seules des traductions fournies séparément apportent
une lecture indépendante. Pour les exercices arithmétiques décrits
ci-dessous, le compilateur construit directement une formule rationnelle.
Les deux parcours requièrent VESUM.

## Vérifier un exercice

Le [lecteur scolaire](../src/ecole.c) examine les notations usuelles,
puis essaie les lecteurs spécialisés. Chaque nombre écrit en chiffres
reçoit un nom court, dans l’ordre du texte. Les vérifications portent sur
les objets, les unités et l’action demandée. Un calcul sur les valeurs
reconnues ne prouve pas à lui seul que le texte était sans ambiguïté.

| Lecteur | Rôle | Contrôle |
| --- | --- | --- |
| [Notation](../src/ecole.c) | Décimaux, fractions et exposants | Priorité des opérations et diviseurs non nuls |
| [Équations](../src/egalites.c) | Isoler une occurrence de x | Substitution dans les deux membres |
| [Divisibilité](../src/divisibilite.c) | PGCD, PPCM, reste, réduction et arrondi | Entiers naturels et second argument positif pour les opérations de divisibilité |
| [Dimensions](../src/dimensions.c) | Convertir une mesure ou reconstruire une figure | Grandeurs compatibles et racine exacte |
| [Situations](../src/situations.c) | Relier quantités, prix, vitesses et variations de stock | Cohérence des unités, du verbe et de la question |

Pour `3(x + 4) = 42`, on enlève d’abord la multiplication par trois, puis
l’addition de quatre. On obtient `x = 42 / 3 - 4 = 10`. Le compilateur garde
les deux membres initiaux. Dans le [graphe de calcul](../src/formule.c),
`?egal` introduit l’expression de la solution puis les deux membres séparés
par le caractère `;`. Lean vérifie que remplacer x par 10 donne bien
`3 * (10 + 4) = 42`. Cette vérification atteste la solution proposée.
Elle ne démontre pas l’unicité générale des solutions d’une équation.

Pour les calculs écrits en notation décimale, `?decimal` conserve le sens
de la virgule, même dans `0,008`. Le cahier GSM8K garde sa convention
pour le séparateur des milliers. Le [bilan des tests](kmit.md) précise
les résultats et le protocole.

## Déduire une expression à partir de la prose

Le mode automatique commence par les règles précises. Si cette grammaire ne
reconnaît pas une formulation, [prose.c](../src/prose.c) cherche une lecture
par rôles. Une incohérence déjà établie bloque le calcul. Les traductions
saisies manuellement restent soumises au contrôle trilingue initial.

1. Identifier la demande, les nombres et leurs voisins. Écarter les dates et les âges explicitement repérés pour une question portant sur d’autres objets.
2. Associer à chaque quantité un objet, une personne si elle est indiquée et une opération. Le datif dans « Марко віддав Інні 3 олівці » désigne la destinataire. Une personne perd trois crayons et l’autre en reçoit trois.
3. Appliquer la relation demandée. Par exemple, « по » peut donner la taille de chaque groupe et « порівну » impose une division exacte. Un total récapitulatif doit correspondre aux quantités précédentes.
4. Relire le calcul avec l’analyseur arithmétique. Le compilateur produit les deux traductions de cette expression puis les obligations Lean. Le texte libre ne peut jamais fournir de code à exécuter.

La construction [verbes.py](../scripts/verbes.py) extrait de VESUM 6.8.6
2 785 formes verbales, 8 031 datifs de prénom à lecture unique et
173 lectures pour 86 datifs partagés entre plusieurs prénoms. La commande
`python3 -B scripts/verbes.py --verifier` compare les tables locales à leur
source. Les entrées restent sous la licence du [dictionnaire](vesum.md).
Les fonctions du programme C17 sont identiques dans le terminal et dans le
navigateur. Aucun modèle génératif ni service de traduction ne participe à la lecture.

La méthode reprend deux idées décrites par [Roy et Roth](https://aclanthology.org/D15-1202/)
et [Hosseini et ses coauteurs](https://aclanthology.org/D14-1058/). Les propriétés
associées à chaque quantité permettent de construire une expression. La catégorie
du verbe décrit une évolution des stocks. Dans uklean, les règles sont écrites
explicitement et les flexions proviennent de VESUM.

Le [corpus de régression](../tests/prose.tsv) contient des résultats attendus
et des cas à refuser. Il couvre ces constructions précises. Une formulation
inédite peut encore conduire à un refus ou à une interprétation incorrecte.
Le résultat de Lean porte sur la formule extraite.

## Vérifier le sens du don

Une égalité comme `12 = 12` reste vraie si le lecteur omet une phrase entière.
Le [journal](../src/transferts.c) traite donc le mouvement avant le filtre
par personne. Il enregistre le compte de la personne citée dans la question
et vérifie que le don concerne le même objet. Un mouvement reconnu dont les
rôles restent incompatibles bloque le retour à l’arithmétique générale.

![Contrôle du sens du don](don.svg)

Le marqueur `?don` demande une nouvelle lecture du texte. Il ne contient
aucun nombre. Le [journal C17](../src/transferts.c) propose une analyse.
Le [module d’émission](../src/don.c) joint trois éléments au vérificateur
[Don](../lean/Don.lean).

| Élément | Contenu |
| --- | --- |
| `original` | Le texte ukrainien complet, sans le dernier saut de ligne de transport |
| `lexique` | Les lectures de ses formes dans les tables VESUM, y compris les homonymes |
| `certificat` | Le stock initial, le titulaire, l’objet, la liste ordonnée des dons et la personne interrogée |

`Don.lire` reçoit le texte et le lexique. La première phrase fixe le stock
et la dernière pose la question. Chaque phrase intermédiaire décrit un don.
`Don.lireEtape` exige quatre groupes, dans un ordre libre. Il faut un sujet
au nominatif, un destinataire au datif, un verbe de don et une quantité
suivie de son objet. Chaque mot sert une seule fois. La lecture conserve
les mots, les rôles, la quantité et les autres destinataires possibles.

`Don.verifier` compare toute la liste à celle du certificat. Supprimer,
dupliquer ou permuter deux dons distincts modifie cette liste, même quand
le total reste le même. Le théorème `unique` établit que deux certificats
acceptés pour le même texte et le même lexique ont la même lecture et le
même résultat.

### Énumération dans une phrase

> У Тараса є 120 яблук. Він віддає 25 яблук Алісі, 30 Бонні та 12 Нікі. Скільки яблук залишилося у Тараса?

Un seul donneur distribue des objets de même nature. Chaque groupe
reprend le verbe du premier. Il peut répéter le nom de l'objet ou
l'omettre. Le journal C17 exige un destinataire pour chaque montant
et contrôle le solde à chaque retrait. Un destinataire peut être un
proche désigné au datif, par exemple « сестрі ». Le nombre peut être
écrit en lettres, comme dans « два Маші ».
Il produit le calcul `120 - 25 - 30 - 12`. Lean vérifie que le résultat
vaut 53. Cette preuve porte sur le calcul. La certification des rôles
par `?don` exige toujours une phrase complète par transfert.

### Essai avec deux dons

> В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Олена віддала Ірині 3 яблука. Скільки яблук тепер має Олена?

| Étape | Donneur | Destinataire | Calcul du stock d’Олена |
| --- | --- | --- | --- |
| Départ | | | 12 |
| 1 | Оксана | Олена | 12 + 5 = 17 |
| 2 | Олена | Ірина | 17 - 3 = 14 |

~~~sh
printf '%s\n' 'В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Олена віддала Ірині 3 яблука. Скільки яблук тепер має Олена?' > build/suite.txt
build/uklean semantique --auto < build/suite.txt > build/Suite.lean
build/uklean don verifier build/Suite.lean < build/suite.txt
sed 's/solde1 - 3/solde1 + 3/; s/ 14 :=/ 20 :=/g' build/Suite.lean > build/Faux.lean
lean -DwarningAsError=true build/Faux.lean
~~~

La vérification locale donne 14. La dernière commande échoue. Le calcul
`17 + 3 = 20` est exact mais la seconde phrase de don désigne Олена comme
donneuse. Le théorème `lecture` échoue et `#eval` affiche « Refus ».

### Une preuve pour toute longueur

`Don.evaluer` utilise `List.foldl`. Il part du stock initial et applique
chaque don au solde précédent. `some 17` représente un solde connu de 17.
`none` indique un échec. Par exemple, donner 3 pommes quand on en possède
2 entraîne un refus, même si on en reçoit 5 ensuite. Le théorème
`refusPersistant` prouve cette propriété pour toute suite de dons.

La preuve de `Don.parcours` procède par induction.

1. Sans don, le solde de départ est aussi le solde final.
2. Avec un premier don, Lean vérifie son effet pour chaque destinataire
   possible. Tous doivent donner le même solde. La preuve se poursuit
   sur les dons restants à partir de ce solde.

`Don.suiteCertifiee` relie ce parcours à la lecture du texte original.
Le module produit applique ce théorème au récit. La preuve `reponse`
établit le résultat final. La preuve `etapes` compare aussi chaque solde
à la liste calculée par `List.scanl`. Ainsi, inverser les deux signes de
`12 + 5 - 5` conserve le total de 12 mais remplace le solde de 17 par 7.
Le contrôle des étapes rejette cette modification.

Le [test de l’atelier](../tests/wasm/don.js) part de 12 pommes. À chaque
étape, Олена en reçoit 5 ou en donne 3. Le test énumère 1 022 suites
comportant entre un et neuf dons. Il calcule le solde de référence
indépendamment du journal C. Il vérifie l’ordre des opérations et le
solde final des 956 suites admises par le module embarqué. Il contrôle
aussi les 66 refus pour solde insuffisant. La preuve par induction couvre
également les listes plus longues.

### Essai avec une négation

~~~sh
printf '%s\n' 'В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?' > build/question.txt
build/uklean semantique --auto < build/question.txt > build/Don.lean
lean -DwarningAsError=true build/Don.lean
sed 's/"олені", "віддала"/"олені", "не", "віддала"/' build/Don.lean > build/Modifie.lean
lean -DwarningAsError=true build/Modifie.lean
~~~

La première exécution donne 17. La dernière commande doit échouer.
Le théorème `lecture` est faux et `#eval` affiche « Refus ». Si le texte
original contient également « не », `refusNegation` exclut tout certificat,
quel que soit le lexique. La grammaire ne donne aucune valeur au don nié.

### Ambiguïté et limites

Dans « Марко віддав Марині 6 яблук », « Марині » peut renvoyer à Марина
ou à Мариня. Le titulaire connu permet de fixer un destinataire compatible.
Si tous les candidats sont externes, Lean retrouve la liste dans le lexique
et exige le même solde pour chaque candidat. Aucun solde initial nul n’est
attribué à un tiers. Le théorème `conservation` reste valable pour toute
paire de soldes réalisables.

La garantie couvre **un stock, un ou plusieurs dons explicites et une
question**. Chaque don concerne le même objet et le titulaire du stock.
Les déclarations se terminent par un point. La question commence par
« Скільки » et nomme l’objet et la personne. Les cardinaux de 0 à 9 999
peuvent être écrits en chiffres ou en lettres. Le verbe doit appartenir aux
formes admises du présent ou du passé. Les récits avec plusieurs stocks,
des pronoms ou un mélange de dons et d’achats sortent de cette garantie.

Le théorème Lean vaut pour toute liste finie. Le journal C17 limite la
saisie à 128 mots et signes de ponctuation au total, 12 personnes et moins
de 4 096 octets. Les [tests](../tests/wasm/don.js) comprennent une suite
de 19 dons. Une proposition qui ne couvre pas toutes les phrases ne peut
pas produire le certificat `?don`.

La preuve dépend du texte et du lexique inscrits dans le module. Elle ne
prouve ni la justesse du dictionnaire ni l’identité d’un fichier reçu avec
la saisie d’origine. La page autonome génère le module. La validation exige
le succès de Lean sur le module complet.

Les [tests](../tests/wasm/don.js) croisent 16 prénoms, deux titulaires et
deux ordres, soit 960 cas dans WebAssembly. Ils contrôlent dans Lean les
24 permutations des quatre groupes dans chaque sens, puis modifient les
mots, le texte, les rôles, les nombres et la question.
Voir les [exemples](../tests/transferts.tsv) et la [source UML](don.puml).

### Contrôler un module reçu

Un fichier Lean peut contenir des commandes exécutables. Pour vérifier le
module transmis par une autre personne, conserver séparément la question
originale et utiliser la même révision de uklean.

~~~sh
build/uklean don verifier build/Don.lean < build/question.txt
~~~

Le [contrôle C17](../src/controle_don.c) reconstruit le module à partir de
la question et des tables locales. Il compare le fichier reçu à cette
copie octet par octet. Il ferme ensuite le fichier reçu. Seule la copie locale
peut être transmise à Lean. Le programme attend la fin de la vérification
avant d’écrire le solde sur la sortie standard.

![Contrôle local d’un certificat reçu](controle-don.svg)

Dans l’essai précédent, `Don.lean` donne 17. Remplacer le fichier par
`Modifie.lean` entraîne un refus, même si les nombres restent identiques.
Une autre mise en page ou un commentaire ajouté au module entraîne aussi
un refus. Pour le texte de la question, un unique saut de ligne final LF
ou CRLF est facultatif. Les autres espaces et retours à la ligne comptent.

| Code | Signification |
| --- | --- |
| 0 | Module identique et résultat vérifié |
| 2 | Entrée hors format |
| 3 | Lecture incohérente ou fichier différent |
| 4 | Lean indisponible ou preuve refusée |
| 5 | Erreur de lecture ou de ressources |

La commande `make test-don` couvre les modifications du texte, du lexique,
du vérificateur et du calcul. Elle vérifie aussi qu’une commande ajoutée au
fichier reçu ne s’exécute pas et qu’un échec de Lean laisse la sortie vide.
Voir la [source UML](controle-don.puml).

## Identifier la grandeur demandée

Les [exemples de l’atelier](atelier.md#changer-la-question-en-gardant-les-mêmes-nombres)
illustrent le choix du calcul. Les règles spécialisées interviennent avant
la lecture générale des stocks. Chaque règle peut indiquer trois issues.

1. La famille est inconnue. Essayer la règle suivante.
2. La famille est reconnue et les données suffisent. Produire une expression.
3. Il manque une donnée ou deux lectures se contredisent. Arrêter cette analyse.

| Source | Données reliées | Contrôle |
| --- | --- | --- |
| [Âges](../src/ages.c) | Personne, âge, date et relations familiales | Ramener les dates à aujourd’hui, suivre les relations puis appliquer la date demandée. |
| [Achats](../src/tarifs.c) | Produit, quantité, prix et monnaie | Distinguer le prix unitaire, la dépense, la remise et la monnaie rendue. |
| [Proportions](../src/prose.c) | Deux unités et une cadence explicite | Pour `a` objets en `b` minutes, calculer `b * c / a` pour `c` objets. Exiger une division exacte. |
| [Lots et actions](../src/prose.c) | Contenant, contenu, état et mouvement | Lier les lots par le nom du contenant. Comparer les lemmes des verbes pour retrouver le mouvement demandé. |

Les âges utilisent des années entières et au plus six personnes. Le contrôle
du genre des pronoms reste partiel pour les prénoms inconnus. Le panier admet
huit types d’articles au plus et une seule monnaie. Une remise globale peut
porter sur un seul type d’article. Les traductions automatiques sont dérivées
de la formule retenue. Elles en contrôlent la cohérence, sans établir que le
sens de la phrase initiale est unique.

Le [diagnostic sur corpus](corpus.md) mesure les réponses, les erreurs et
les refus. Les [tests d’âge](../tests/ages.tsv), de [prix](../tests/tarifs.tsv)
et de [proportions](../tests/proportions.tsv) utilisent des exemples créés
pour le projet.

## Ajouter une règle de comptage par lots

Le fichier UTF-8 utilise des tabulations entre les champs. Placer le vocabulaire avant les phrases. Les lignes vides et les commentaires qui commencent par `#` sont admis dans ce fichier. Terminer chaque ligne par un saut de ligne.

| Première colonne | Champs suivants, dans l’ordre |
| --- | --- |
| `nombre` | Valeur, forme ukrainienne, forme française, forme anglaise |
| `objet` | Identifiant du concept, mot ukrainien, mot français, mot anglais |
| `trait` | Forme ukrainienne, lemme, traits VESUM requis |
| Identifiant de règle | Action, objet, valeur, phrase ukrainienne, phrase française, phrase anglaise |

Une ligne définit une phrase fixe après normalisation. Deux lignes de même identifiant et de même action permettent de faire varier la quantité, l’objet ou les deux. Les mots qui restent doivent être identiques dans chaque langue. Le compilateur rejette les exemples incompatibles et les règles concurrentes.

~~~text
compte	debut	livre	2	Кількість книг 2.	Total des livres 2.	Book count 2.
compte	debut	fenetre	4	Кількість вікон 4.	Total des fenêtres 4.	Window count 4.
~~~

Le patron ukrainien obtenu est `кількість @ #.`. En anglais, il devient `@ count #.`. Le symbole `@` désigne un objet du dictionnaire. Les symboles sont visibles avec `--trace`. Il suffit d’écrire les exemples sans ces symboles. Une répétition du même paramètre impose une même valeur. Ainsi « 10 на 9. » échoue pour le patron `# на #.`.

Pour compter des étoiles, copier le fichier de règles dans `build/etoiles.tsv` et ajouter ces deux lignes avant la première phrase.

~~~text
objet	etoile	зірок	étoiles	star
trait	зірок	зірка	noun:inanim:p:v_rod
~~~

~~~sh
printf '%s\n' 'Кількість зірок 6.' 'Total des étoiles 6.' 'Star count 6.' > build/etoiles.txt
build/uklean semantique --regles build/etoiles.tsv < build/etoiles.txt > build/Etoiles.lean
~~~

Le [test automatisé](../tests/semantique.sh) ajoute ensuite deux lots et vérifie que 6 + 9 + 7 = 22. Le même binaire traite les trois objets.

## Actions et ordre

Le signe `-` dans la colonne objet reprend l’objet initial. Dans la colonne valeur, il indique une action sans nombre.

| Rang | Action | Rôle |
| --- | --- | --- |
| 1 | `debut` | Introduire un objet et un premier lot positif |
| 2 | `ajout` | Ajouter zéro ou plusieurs lots |
| 3 | `etapes` ou `carre` | Donner le nombre d’étapes et, pour un carré, la longueur du côté |
| 4 | `total` | Annoncer une somme à prouver |
| 5 | `cible` | Désigner un élément de l’ensemble |
| 6 | `ensemble`, `unique` ou `reprise` | Compter tous les éléments, la cible ou reprendre le décompte |
| 7 | `resultat` | Donner la réponse observée après le décompte |

Le premier lot est obligatoire. Une cible appelle un décompte. L’action `unique` exige une cible. Sans longueur explicite, le calcul se limite aux lots présents. Avec une longueur, la convention du domaine est de prolonger une progression arithmétique non décroissante. Les deux premiers termes fixent le pas. Le troisième terme et tous les suivants doivent le confirmer. Lean démontre la formule de la somme par récurrence. Pour un carré, il vérifie aussi le produit des dimensions.

« Я полічив знову. » après la désignation d’une cible ouvre deux lectures. Avec cent fenêtres, « Одне. » ne correspond qu’à la cible. Lean prouve cette unicité dans `portee_unique`. Si le total vaut un, les deux lectures donnent un et le compilateur refuse de conclure. Sans réponse, il refuse aussi de choisir par défaut. L’option `--dernier` permet alors d’imposer la cible. Le module signale cette convention et ne revendique aucune preuve d’unicité.

## Périmètre

Le rédacteur choisit les actions et les correspondances entre les mots. La preuve vérifie leurs conséquences dans ce modèle de comptage. Le choix du sens poétique reste une convention explicite. Pour ajouter une nouvelle opération mathématique, il faut définir son comportement en C et ses obligations de preuve dans Lean.

Pour les récits par lots, les quantités nouvelles se saisissent en chiffres de 0 à 9999, sans zéro initial. Les nombres en lettres sont limités aux valeurs des exemples du patron et aux formes du dictionnaire. Une forme qui exige un autre accord demande un exemple adapté. Un récit accepte 40 phrases par langue, 32 lots, un seul objet et une seule cible. Le total doit être compris entre 1 et 9999.

Le code de sortie vaut 0 en cas de succès, 2 pour une entrée inconnue ou mal formée, 3 pour une incohérence ou une ambiguïté sémantique, 4 pour un échec de Lean et 5 pour un problème de configuration ou de ressource. Les diagnostics vont sur la sortie d’erreur.

## Composer des propositions

« Хто біжить, той зігрівається » lie le même sujet à la condition et à la
conséquence. La condition peut suivre sa conséquence dans la phrase.
Une locution sans analyse complète peut rester un prédicat littéral avec
un sujet variable. Le lecteur compare alors les mots de cette locution
dans leur ordre. Une question peut déplacer un prénom après le verbe.

Pour « Чи дме вітер і світить сонце? », la réponse positive demande les
deux faits. Une négation établie sur un seul suffit pour la réponse
négative. Si les deux preuves existent, le résultat est un conflit. Si
aucune n’existe, la question reste ouverte. Le moteur construit des
règles locales pour cette question sans l’ajouter aux faits de départ.

Dans le fragment verbal, après une négation, le génitif d’un objet est
prioritaire sur un accusatif pluriel homographe. Cette convention exige
une vérification humaine quand les deux lectures sont possibles.

## Questions en contexte

Le [guide des questions en contexte](lecture-contextuelle.md) explique
la reprise des prénoms, les questions courtes et la distinction entre
la position, la provenance et la destination.

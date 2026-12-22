<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Retrouver la quantité manquante

uklean | Auteur — Dmytro Shytyi

Chaque [observation](../src/releve.h) contient une valeur, une position dans
le texte, une forme et le nom proposé par VESUM. Une devise éventuelle est
conservée. Le [lecteur](../src/registre_releve.c) reçoit le texte seul
quand les lecteurs spécialisés et la composition précédente ont rendu la main.
Il sépare les heures écrites avec deux points des quantités à additionner.

![Du texte au calcul vérifié](bilans.svg)

Le [diagramme UML](bilans.puml) montre les dépendances des lecteurs.
Le code les essaie dans un ordre fixe, de gauche à droite, selon les mots
rencontrés. Le premier calcul complet fournit le graphe. Un calcul en
erreur interrompt cette recherche. Lean vérifie les égalités et les
inégalités produites. Le choix du sens des mots reste à vérifier par
la personne qui lit le texte.

## Suivre les gains

Avant cette série, le lecteur autonome résolvait 570 des 1 319 questions.
Le [rejeu des deux modes](corpus.md) conserve chaque réponse exacte
de la version précédente. Les deux problèmes d’âge du proposeur passent dans le registre à l’étape 962.
Le modèle de la ferme passe à son tour dans le lecteur autonome à l’étape 1 271.

| Modification | Gain autonome | Total autonome |
| --- | ---: | ---: |
| [Bilan de mouvements](https://github.com/dmytroshytyi/uklean/pull/114) | 13 | 583 |
| [Cadence et calendrier](https://github.com/dmytroshytyi/uklean/pull/115) | 19 | 602 |
| [Capacité et lots entiers](https://github.com/dmytroshytyi/uklean/pull/116) | 28 | 630 |
| [Mesures composées](https://github.com/dmytroshytyi/uklean/pull/117) | 30 | 660 |
| [Base des pourcentages](https://github.com/dmytroshytyi/uklean/pull/118) | 23 | 683 |
| [Comparaisons successives](https://github.com/dmytroshytyi/uklean/pull/119) | 35 | 718 |
| [Partage des quantités](https://github.com/dmytroshytyi/uklean/pull/120) | 37 | 755 |
| [Produits par groupe](https://github.com/dmytroshytyi/uklean/pull/122) | 27 | 782 |
| [Âges et chronologie](https://github.com/dmytroshytyi/uklean/pull/123) | 18 | 800 |
| [Prix unitaires et frais fixes](https://github.com/dmytroshytyi/uklean/pull/124) | 32 | 832 |
| [Équations à une inconnue](#retrouver-une-inconnue) | 28 | 860 |
| [Suites et seuils](#suites-et-seuils) | 18 | 878 |
| [Cadences composées](#cadences-composées) | 27 | 905 |
| [Base des pourcentages](#base-des-pourcentages) | 28 | 933 |
| [Lots et arrondis](#lots-et-arrondis) | 27 | 960 |
| [Registre et propositions](https://github.com/dmytroshytyi/uklean/pull/83) | 2 | 962 |
| [Relations entre groupes](#relations-entre-groupes) | 24 | 986 |
| [Fractions et conversions](#fractions-et-conversions) | 21 | 1 007 |
| [Étapes et horaires](#étapes-et-horaires) | 31 | 1 038 |
| [Parts liées au solde](#parts-liées-au-solde) | 14 | 1 052 |
| [Comparaison des soldes](#comparaison-des-soldes) | 14 | 1 066 |
| [Comptes et devises](#comptes-et-devises) | 33 | 1 099 |
| [Effectifs composés](#effectifs-composés) | 55 | 1 154 |
| [Répartitions proportionnelles](#répartitions-proportionnelles) | 50 | 1 204 |
| [Conversions de mesures](#conversions-de-mesures) | 13 | 1 217 |
| [Ventilation des quantités](#ventilation-des-quantités) | 26 | 1 243 |
| [Portée de la question](#portée-de-la-question) | 12 | 1 255 |
| [Échelles et capacités](#échelles-et-capacités) | 7 | 1 262 |
| [Précisions de lecture](#précisions-de-lecture) | 2 | 1 264 |
| [Repères de calcul](#repères-de-calcul) | 5 | 1 269 |
| [Deux espèces à la ferme](proposition-ferme.md) | 2 | 1 271 |

Les [variantes numériques](composition.md#vérifier-que-la-réponse-suit-les-données)
contrôlent le comportement des règles sur des données différentes.
Le [diagnostic](diagnostic.md) conserve les énoncés étudiés, y compris
les huit désaccords avec le corrigé.

## Identifier le solde demandé

Le [bilan](../src/registre_bilan.c) cherche le rôle de chaque nombre.
Un objectif peut précéder ou suivre la liste des apports. La question
détermine si elle demande le complément, le solde ou le minimum à fournir.

Exemple en ukrainien.

~~~text
Її бюджет складає 300 гривень. Вона купила книгу за 95 гривень і блокнот за 49 гривень. Скільки грошей залишиться у неї?
~~~

Le budget vaut 300. Les dépenses valent 95 et 49. Le lecteur propose
156. Lean contrôle que 156 est positif ou nul et que 95 + 49 + 156 = 300.
Changer le prix du carnet en dollars interrompt ce calcul.

Pour atteindre au moins 100 signatures avec 105 déjà recueillies, il
reste zéro signature à obtenir. Lean vérifie que le seuil est atteint.
Dans un budget strict, une dépense dépassant les fonds entraîne un refus.
Le suivi de la température autorise les valeurs négatives et vérifie
chaque mouvement dans les deux sens.

Le lecteur admet une semaine de travail du lundi au vendredi pour le
partage par jour ouvré. Les cinq jours doivent être désignés une seule fois
en comptant la question. Ce calendrier et les groupes supposés disjoints
sont des hypothèses de lecture. Les preuves vérifient les opérations qui
en découlent. Les [essais](../tests/bilans.tsv) changent les unités, les
destinations et les montants.

## Compter les périodes

Le [lecteur de cadences](../src/registre_periode.c) sépare deux calendriers.
Une semaine vaut sept jours, un jour vaut vingt-quatre heures. Une année
vaut douze mois. Un mois sans autre précision ne donne aucun nombre
de semaines ou de jours. Le lecteur accepte les mois nommés de durée
fixe et les durées données explicitement en semaines.

Pour un retrait mensuel de 15 sur un solde de 500 pendant deux ans, le
calcul donne 500 - 24 * 15 = 140. Lean vérifie que le solde reste positif
ou nul et que la restitution des retraits donne exactement 500.
La même relation permet de retrouver le solde initial.

Pour plusieurs tarifs, on soustrait chaque durée connue de la durée du
contrat. Le dernier tarif porte sur le reste. Pour deux stocks distincts,
on vérifie chaque solde avant de les comparer. Les [essais de calendrier](../tests/periodes.tsv)
couvrent aussi les durées imprécises et les changements de devise.

## Choisir un nombre entier de lots

Le [calcul de capacité](../src/registre_capacite.c) utilise deux règles.
Pour charger des boîtes, on veut le plus grand nombre qui respecte la
limite de poids. Pour servir des invités, on veut le plus petit nombre
de paquets qui couvre les besoins. Une capacité nulle interrompt le calcul.

Si le pont supporte 175 kg et si le véhicule vide pèse 100 kg, il reste
75 kg. Six boîtes de 12 kg pèsent 72 kg. Sept boîtes pèseraient 84 kg.
Le registre transmet les deux inégalités à Lean. Pour les lots à acheter,
il vérifie que le nombre retenu suffit et, s'il est positif, qu'un lot de
moins serait insuffisant. La taille des lots doit être strictement positive.
Chaque contrôle concerne les nombres de la question.

La lecture des groupes reste importante. Si deux couleurs occupent des
rangées distinctes, on calcule le nombre de rangées de chaque couleur
avant de faire la somme. L'ordre des achats peut changer. Une couleur
répétée laisse l'autre sans quantité et entraîne un refus.

Les [essais de capacité](../tests/capacites.tsv) vérifient ces limites.
Plusieurs lectures reposent sur une convention. Un prix de vente sans
unité explicite porte sur le conditionnement mentionné. Les consommateurs
partagent le même tarif. Les rangées restent séparées et chaque intervalle
complet accueille un objet. Ces conventions relèvent de la grammaire.
Lean vérifie le calcul une fois les rôles attribués.

## Convertir une mesure

Une autonomie de 120 kilomètres avec 8 litres donne 210 kilomètres pour
14 litres. Le [lecteur](../src/registre_mesure.c) exige la même unité de
volume et une quantité de départ strictement positive. Lean vérifie
ensuite le produit croisé, soit 210 * 8 = 120 * 14. Les [essais](../tests/mesures_composees.tsv)
couvrent aussi le cas où le volume est exprimé en gallons.

Les conversions s'appliquent avant la somme. Pour deux tâches de 5 minutes
et 1,25 heure, la durée totale vaut 5 + 75 = 80 minutes. Une part de cette
durée utilise donc 80 comme base. Un pourcentage parcouru se calcule sur
la distance totale. Les arrêts déjà inclus dans la vitesse moyenne ne
s'ajoutent pas une seconde fois.

Les hypothèses du modèle restent visibles. Le rendement est constant,
les participants se partagent également le travail, une arrivée occupe
une place et aucune place ne se libère sans départ indiqué. Pour les
naissances, seul le groupe initial se reproduit sur la période considérée.
Le lecteur reconnaît aussi les demandes impératives terminées par un point.

## Identifier la base d'un pourcentage

Le [lecteur de taux](../src/registre_taux.c) distingue la part, la hausse
et la baisse. Pour un taux de 20 % et une base de 50, la part vaut 10.
Après une hausse, la valeur vaut 60. Après une baisse, elle vaut 40.
Lean vérifie que cent fois la part vaut la base multipliée par le taux
et que l'opération inverse reconstitue la base.

Trois classes de même effectif réunissent 90 élèves. Chaque classe
comprend 40 % de filles. Le premier partage donne 30 élèves par classe.
Il y a donc 12 filles et 18 garçons par classe selon les deux catégories
de l'énoncé. Un effectif fractionnaire entraîne un refus. Les [essais](../tests/taux.tsv)
changent la question tout en gardant les données. Un générateur calcule
aussi les deux effectifs avant d'écrire 36 questions, de 0 à 100 %.

Les primes de salaire utilisent la convention de 52 paiements hebdomadaires
dans l'année. Les remises portent sur les articles désignés. Les calculs de
part supposent que les catégories complémentaires épuisent la population.

## Repérer la valeur comparée

Le [lecteur des écarts](../src/registre_ecart.c) sépare trois questions.
Quelle quantité sert de référence, quel mouvement a eu lieu et quelle
personne la question désigne-t-elle ?

Boris a 70 pommes. Bek en a 24 de moins, soit 46. Si Boris lui en donne
9, Boris en garde 61 et Bek en a 55. Leur écart vaut 6. Le total de 116
pommes doit rester identique. Un écart initial de 24 s'annule lorsqu'on
transfère 12 pommes. Au-delà, la question qui suppose Bek encore moins
bien pourvu doit être reformulée. Les [essais](../tests/ecarts.tsv)
vérifient également un changement de destinataire et de fruit.

Après une partie, une personne a trois fois le score de son adversaire.
Pour retrouver le score initial, on retire les points de la dernière
partie. Le registre vérifie qu'en les rajoutant, on retrouve exactement
le score final et que le score initial est possible.

## Partager un reste

Le [lecteur de partage](../src/registre_partage.c) vérifie que le nombre
de participants est strictement positif. Il multiplie chaque part par
le nombre de participants pour retrouver le total. La division peut donner
une mesure fractionnaire. Un objet indivisible impose une part entière.

Pour 480 hryvnias et des livres à 10 hryvnias, le premier calcul donne
48 livres. Le partage entre quatre enfants donne 12 livres chacun.
Avec 490 hryvnias, le premier calcul donne 49 livres. Le partage égal
de tous les livres est alors impossible. Les [essais](../tests/partages.tsv)
vérifient aussi un prix nul et un prix dans une autre devise.

Dans un triangle euclidien, les trois angles totalisent 180 degrés.
Si les deux plus grands valent deux et trois fois le plus petit,
les coefficients valent 1, 2 et 3. Le plus petit angle vaut 30 degrés
et le plus grand 90 degrés. Les tests modifient les coefficients et
le sens de la question en maintenant la somme des angles.

## Relier les groupes par leur nom

Le [lecteur de groupes](../src/registre_groupes.c) multiplie un effectif
par la quantité attribuée à chaque membre. Il additionne les produits.
Si le texte donne aussi un effectif total, il vérifie que les groupes
le reconstituent. Un stock insuffisant entraîne un refus quand la question
demande un reste. Si la question demande la quantité à acheter, un stock
suffisant donne zéro.

~~~text
Олені потрібно 5 грамів цукру, щоб зробити партію печива, і 9 грамів цукру, щоб зробити партію цукерок. Скільки цукру потрібно, щоб зробити 9 партій цукерок і 6 партій печива?
~~~

Une fournée de biscuits demande 5 grammes et une fournée de bonbons
9 grammes. La commande commence par les bonbons. Le nom de chaque produit
relie la recette à la commande. On obtient 9 × 9 + 6 × 5 = 111 grammes.
Deux mentions des bonbons dans la commande laisseraient les biscuits
sans quantité. Le lecteur refuse ce cas.

Les [exemples](../tests/produits.tsv) contrôlent aussi les stocks de roues,
les groupes d'animaux et la divisibilité par deux pour former des paires.
Le lecteur exige des noms explicites dans les deux listes. Un synonyme
inconnu ou un produit implicite peut donc interrompre la lecture.

## Ramener les âges à la même date

Le [lecteur de chronologie](../src/registre_chronologie.c) suit les
années écoulées pour chaque personne. Pour comparer deux âges, il les
ramène à la même date. Pour retrouver un âge à partir d'une somme,
il calcule la valeur puis reconstruit le total demandé. Dans ce fragment,
chaque âge doit être entier et positif ou nul.

~~~text
Ірина, Антон і Сергій зустрілися. Вони зрозуміли, що сума їхніх віків становить 34. Якою буде сума їхніх віків через 5 років?
~~~

Trois personnes vieillissent chacune de cinq ans. Leur total passe de
34 à 49. Avec une question portant sur cinq ans plus tôt, le total
devient 19 sous l'hypothèse que les trois personnes étaient déjà nées.
Le total seul ne permet pas de retrouver leurs âges individuels.

Dans un autre exemple, deux jumeaux ont chacun quatre ans de plus que
chacun des triplés. La somme des cinq âges vaut 68. Retirer les deux
écarts donne 60, soit 12 ans pour chaque triplé. Les jumeaux ont donc
16 ans. Le registre contrôle que 2 × 16 + 3 × 12 = 68. Les
[tests](../tests/chronologie.tsv) demandent successivement les deux âges
et vérifient le refus quand le total devient 69.

## Distinguer le prix unitaire des frais fixes

Le [lecteur de prix](../src/registre_prix.c) rattache chaque quantité à
un tarif. Si le texte indique le prix d'un lot, le lecteur divise ce prix
par la taille du lot. Il multiplie le résultat par la quantité achetée.
Les frais fixes sont ajoutés une seule fois. Un prix et une dépense doivent
être exprimés dans la même devise. Les calculs gardent les fractions
exactes sans arrondi implicite.

~~~text
У магазині чотири яблука коштують 8 гривень, а три апельсини - 9 гривень. Скільки заплатить Олена за 4 апельсини і 5 яблук?
~~~

Une pomme vaut 8 / 4 = 2 hryvnias et une orange 9 / 3 = 3 hryvnias.
Les quatre oranges et les cinq pommes coûtent 22 hryvnias. Échanger
l'ordre des fruits dans la question conserve le même prix.

Si le texte annonce des prix proportionnels, chaque conditionnement connu
doit donner le même prix unitaire. Les [tests](../tests/prix_unitaires.tsv)
font varier la taille du dernier lot de crayons. Ils contrôlent aussi les
refus pour un lot vide, des tarifs incompatibles, une autre devise et des
produits absents ou répétés.

## Relier deux formes du même article

~~~text
На ринку три абрикоси коштують 15 гривень, а два банани коштують 10 гривень. Скільки заплатить Ірина за 6 абрикосів і 2 банани?
~~~

Après « три », VESUM donne deux lemmes possibles pour « абрикоси ».
Après 6, « абрикосів » désigne seulement le lemme « абрикос ».
Le lecteur peut donc relier la demande au premier tarif. Le montant vaut
6 × (15 / 3) + 2 × (10 / 2) = 40 hryvnias.

Le [contrôle de l’accord](../src/noms.c) fonctionne dans les deux sens.
Si les deux formes sont ambiguës, le lecteur refuse le calcul.
Il refuse aussi un tarif qui conviendrait à plusieurs articles demandés.
Les [essais générés](../tests/wasm/parametres.js) permutent les articles
de deux à quatre achats dans trois devises. Lean contrôle les 96 montants.
Le lecteur refuse les 192 variantes qui répètent ou remplacent un article.
Ces essais sont distincts des 1 319 exercices.

## Retrouver une inconnue

Le [lecteur](../src/registre_inconnue.c) transforme les données en une
équation de la forme `x * k + b = t`. Le nombre `x` est inconnu. Le coefficient
`k` indique combien une unité de plus modifie le total. La partie fixe
`b` est connue. La lettre `t` représente le total observé.

~~~text
Команда зіграла 30 ігор. Вони виграли більше ніж програли на 8. Скільки ігор вони виграли?
~~~

Dans ce modèle, chaque match est une victoire ou une défaite. Si le texte
mentionne un match nul, la règle se retire. Pour `x` défaites, il y a
`x + 8` victoires. Le total donne `x * 2 + 8 = 30`. Le calcul retrouve
11 défaites et répond 19 victoires. Avec 31 matchs, aucune réponse entière
ne convient.

Le [registre](../src/ir_registre.c) refuse un coefficient nul, une quantité
négative ou un effectif fractionnaire. Lean vérifie que la valeur trouvée
satisfait l'équation. Il démontre ensuite que toute autre solution rationnelle
lui est égale en retranchant la partie fixe puis en divisant par le coefficient
non nul. La réponse peut dépendre de cette valeur intermédiaire.

Les [exemples](../tests/equations.tsv) changent la grandeur demandée et
le sens de la comparaison. Les [tests du registre](../tests/ir.c) construisent
les totaux à partir de valeurs connues. Dans les problèmes de populations,
on suppose deux pattes pour les oiseaux et quatre pour les mammifères reconnus.
Dans les problèmes de durées additionnées, on suppose des tâches successives.
Ces hypothèses de lecture restent à valider sur le texte.

## Suites et seuils

Le [lecteur de suites](../src/registre_suite.c) sépare trois questions.
Pour 5 oiseaux le premier jour et deux fois plus chaque jour, la suite
sur trois jours donne 5, 10 et 20. Le dernier jour en compte 20, le cumul
vaut 35 et la moyenne est de 35/3. Le calcul du dernier terme effectue
deux transitions. Si le départ précède le premier jour, trois jours
complets demandent trois transitions.

Un seuil strict exige de vérifier les étapes antérieures. Une plante de
4 mètres qui double de taille chaque jour atteint 16 mètres au deuxième
jour et les dépasse au troisième. Lean vérifie chaque comparaison, y
compris celle du départ. Le lecteur limite la recherche à 32 transitions.
Une unité incompatible ou un seuil hors de portée provoque un refus.

Le même test décide d'une prime au-dessus d'un seuil et de la partie
facturée en supplément. Un forfait associe les quantités par nom d'objet.
Une catégorie inconnue ou répétée dans la commande bloque le calcul.
Les [essais](../tests/suites.tsv) couvrent entre autres le seuil déjà
franchi, l'égalité, la diminution et les changements de question.

## Cadences composées

Le [lecteur](../src/registre_rythme.c) décompose le récit en périodes.
Pour chaque période, il relève le débit, l'unité de temps, la durée et
le sens de la variation. Une hausse de 5 degrés par heure pendant
3 heures ajoute 15 degrés. Une baisse de 2 degrés toutes les 10 minutes
pendant 30 minutes retire 6 degrés. Le bilan est de 9 degrés de plus.

Une durée inconnue se déduit de la même équation. Pour collecter
800 гривень à raison de 200 гривень en 2 heures, le débit vaut
100 гривень par heure. La question sur la durée totale donne 8 heures.
La question sur la durée restante donne 6 heures. Les [tests](../tests/rythmes.tsv)
vérifient les deux lectures, le cas où l'objectif est atteint, les monnaies
incompatibles et la division par zéro.

Le lecteur vérifie aussi le nombre de jours annoncé, les sous-groupes
et les unités des différentes étapes. Pour les deux moitiés d'avril,
juin, septembre ou novembre, il compte 15 jours chacune. Pour un trajet
domicile-travail du lundi au vendredi avec une distance aller simple,
il compte un aller et un retour par jour. Ces conventions limitent
la portée de la lecture.

## Base des pourcentages

Une hausse de 10 % porte un prix de 200 à 220. Une baisse de 10 % du
prix initial retire 20 et donne 200. Une baisse de 10 % du prix précédent
retire 22 et donne 198. Le [lecteur](../src/registre_bases.c) conserve les
deux prix. Dans une suite de ce type, chaque étape nomme sa base.

Pour un panier soumis à une taxe, le lecteur sépare les articles concernés
des articles exonérés. Il connaît une liste fermée de produits alimentaires
et d'objets. Une catégorie inconnue provoque un refus. Pour les prix de vente,
deux frais sur le même prix gardent la même base. Une commission sur le
bénéfice utilise le solde après déduction du coût d'achat.

Les lectures suivent les conventions du cahier. En particulier, la ligne
188 applique un intérêt simple à une dette pour laquelle aucune
capitalisation n'est indiquée. La ligne 1160 calcule une part conditionnelle
sur les proportions annoncées. La preuve porte sur ces modèles.

Les [exemples](../tests/bases.tsv) changent la catégorie taxée, le prix
de référence et la couleur recherchée. Le [générateur](../tests/wasm/parametres.js)
énumère 84 récits de une à trois étapes. Il choisit le sens et la base à
chaque étape, puis calcule le prix attendu avant l'appel au lecteur.
Lean contrôle la valeur extraite du texte.

## Lots et arrondis

Le [lecteur](../src/registre_arrondi.c) sépare deux opérations. Combien de
caisses entières peut-on charger sur un camion de 10 kg si chaque caisse
pèse 6 kg ? Une seule. Combien de camions faut-il pour 4 caisses ? Quatre.
À 5 kg la caisse, deux camions suffisent. Une caisse trop lourde interdit
le chargement. Les [tests](../tests/arrondis.tsv) vérifient ces trois cas.

Pour les prix, le lecteur associe chaque article vendu au tarif du même
nom. Si le texte impose un arrondi du prix unitaire, il arrondit chaque
tarif avant de multiplier par la quantité. Une valeur à égale distance
de deux entiers est arrondie vers le haut. Un doublon interrompt le calcul.

Le registre conserve les inégalités des deux côtés de la borne.
Par exemple, une recette donne deux douzaines par fournée. Pour 50 pièces,
deux fournées n'en donnent que 48. Trois fournées en donnent 72. La réponse
vaut trois en fournées et six en douzaines.

Les conventions de calendrier retenues sont 365 jours pour la première
année de consommation et 52 semaines pour une année de lessive. Dans
l'offre « купи, отримай », le calcul inclut les unités gratuites dans le
total emporté. Une question sur les seules unités payées est distincte.

## Relations entre groupes

« Синіх олівців на 3 більше, ніж жовтих. Жовтих олівців 10.
Червоних олівців на 5 менше, ніж синіх. Скільки олівців разом? »

Le [lecteur](../src/registre_liens.c) conserve une case par couleur.
Il connaît 10 crayons jaunes. Il en déduit 13 bleus puis 8 rouges,
soit 31 crayons. Si le texte donne les 8 rouges en premier, il remonte
les mêmes relations dans l'autre sens.

Chaque passage doit remplir au moins une case vide. Une fois les valeurs
connues, le lecteur vérifie chaque égalité, même celle dont il ne s'est
pas servi. Un lien contradictoire, un groupe sans point de départ ou un
effectif négatif ou fractionnaire entraîne un refus. Le graphe du calcul
conserve uniquement des dépendances vers des valeurs déjà calculées.

Les [essais](../tests/liens.tsv) changent l'ordre des indices et des
catégories. Le vocabulaire reste délimité. Par exemple, la question 162
demande un nombre de poissons. Le corrigé inclut les étoiles de mer.
Le lecteur laisse cette catégorie en attente d'une précision.

## Fractions et conversions

Le [lecteur de fractions](../src/registre_fractions.c) rattache chaque
part à une quantité déjà lue. Pour une vente en deux temps, le mot
« початкової » désigne la surface initiale. « залишку » désigne la surface
encore disponible. Le graphe conserve les deux valeurs.

Prenons 60 mètres carrés. Après une première vente de la moitié, il reste
30 mètres carrés. La deuxième vente porte sur un quart.

| Base de la deuxième vente | Surface vendue | Surface restante |
| --- | ---: | ---: |
| Surface initiale | 15 | 15 |
| Surface restante | 7,5 | 22,5 |

Sans précision sur la base, ce lecteur refuse de choisir. Il refuse aussi
une vente qui dépasse le solde. Les [essais](../tests/fractions_liees.tsv)
reprennent les deux lectures, le cas ambigu et le dépassement.

Le [relevé](../src/registre_releve.c) regroupe les milliers avant
de lire les unités. Les écritures `28 000` et `28000` donnent une seule
quantité. La première conserve les deux positions dans le texte et
le calcul `28 * 1000 + 0`. Les ventes, les prix relatifs et les distances
partagent cette lecture.

Lean vérifie les égalités, les bornes et les divisions du graphe.
Les conventions de mesure, dont les huit pintes par gallon et les seize
onces par livre dans ces exercices, sont des règles du lecteur.

### Préciser la surface vendue

Dans l’[atelier](../demo/Atelier.html), reprendre le texte de la vente
ambiguë des [essais](../tests/fractions_liees.tsv). Les deux lectures
donnent 90 et 105 pour le produit total des ventes. Le lecteur demande
« Чи потрібно обчислити частку другого продажу від початкової площі землі? ».
Choisir « Так » pour la surface initiale ou « Ні » pour le solde. Le bouton
« Скасувати вибір » permet d’annuler la décision.

![Choix de la surface](choix-base.svg)

Le [diagramme UML](choix-base.puml) décrit une décision. La clé de session
dépend du texte saisi et du module des deux calculs. Une autre surface ou
une autre preuve demande donc un nouveau choix. Le stockage de session
conserve uniquement la clé et la réponse. Quand il est indisponible, la page
garde le dernier choix en mémoire. La mesure autonome ouvre une session
vide et ne clique sur aucun bouton. La question 1162 reste classée en refus.

Pour vérifier les trois modules depuis le terminal, préparer une seule
fois le texte puis appeler le compilateur avec chaque mode.

~~~sh
awk -F '\t' '/своєї землі/ {print $2}' tests/fractions_liees.tsv > build/vente.txt
for mode in '?base' '?base oui' '?base non'
do
    { printf '%s\n' "$mode"; cat build/vente.txt; } | build/uklean formule > build/Vente.lean
    lean -DwarningAsError=true build/Vente.lean
done
~~~

Le premier module prouve que les deux prix sont distincts et donne les
deux valeurs. Les autres vérifient aussi le lien entre le choix et la
solution. Le terminal et le serveur local invoquent Lean. La page autonome
produit les preuves et permet leur vérification séparée. Le choix du sens
reste humain. Cette règle couvre la vente d’une moitié, puis d’une fraction
de la terre et enfin du reste au mètre carré.

Avec les dépendances du [diagnostic](corpus.md#reproduire-le-diagnostic),
lancer `python3 -B tests/base.py` pour contrôler les clics, le rechargement,
la modification du texte et l’annulation dans Chromium.

## Étapes et horaires

Le [lecteur](../src/registre_etapes.c) garde les heures de la journée à
part. De 18 h à 21 h, la durée vaut trois heures. Si la première est
gratuite, il reste deux heures à payer. À 20 dollars pour la première
heure payante puis trois fois ce prix pour la suivante, la facture vaut
80 dollars. En dessous du seuil de gratuité, la facture vaut zéro.

Le [calendrier](../src/registre_agenda.c) compte les deux bornes de la
plage « з неділі по середу ». Elle dure quatre jours. Il en reste trois
dans la semaine. Pour le mois, la règle des vidéos demande que le texte
précise le nombre de semaines.

Le [calcul par tarif](../src/registre_tarifs_etapes.c) relie chaque lot
à sa durée. Les durées peuvent apparaître dans un autre ordre. Chaque
lot doit avoir une seule durée et la somme des effectifs doit retrouver
le total annoncé. La division et la soustraction produisent des contrôles
dans le [graphe](../src/etapes.h). Lean vérifie chaque contrôle.

Certaines lectures dépendent d'une convention. Pour le numéro 783, les
deux cyclistes font 27 sorties chacun sur leurs propres vélos. On compte
54 trajets individuels. Pour le numéro 929, la comparaison s'applique
séparément au mardi et au mercredi. Le calcul seul ne prouve pas cette
interprétation du texte.

Les [essais](../tests/etapes.tsv) comprennent des heures inversées, une
facturation sans règle pour les fractions d'heure, deux jours qui se
recouvrent et des lots sans tarif unique. Ces entrées sont refusées.

## Parts liées au solde

Une fraction doit désigner une quantité précise. Dans une suite de
dépenses, deux fractions du salaire partagent la même base. Un don de la
moitié du solde porte sur ce qui reste après ces dépenses. Le
[lecteur des parts](../src/registre_parts_liees.c) conserve les deux
montants dans le graphe. Il refuse un solde négatif et une fraction
supérieure à l'unité.

Pour un mélange, il faut identifier le liquide renversé avant de calculer
la quantité d'eau. Prenons huit litres de jus de pomme contenant trois
quarts d'eau et dix litres de jus de prune contenant un tiers d'eau.
On renverse un litre de jus de prune. Il reste dix-sept litres de mélange.

| Boisson | Volume restant en litres | Eau en litres |
| --- | ---: | ---: |
| Pomme | 8 | 6 |
| Prune | 9 | 3 |
| Total | 17 | 9 |

Le même calcul doit échouer si le texte annonce dix-huit litres à la fin.
Les [essais](../tests/parts_liees.tsv) vérifient aussi un tarif absent,
un ingrédient en double et un prélèvement supérieur au stock.

Le [lecteur de volumes](../src/volume.c) laisse désormais les débits par
distance et les collectes proportionnelles au solde aux lecteurs de
composition. Une erreur de calcul reste bloquante. Les interprétations
restent limitées aux formes reconnues. Par exemple, au numéro 178,
l'allocation destinée aux dépenses de la semaine est versée une fois.

## Comparaison des soldes

Le [lecteur](../src/registre_soldes.c) commence par identifier les deux
quantités visées. Il calcule ensuite les soldes de chaque groupe et
applique le sens de la question.

Deux lecteurs de musique ont chacun 80 places. Le premier contient
20 chansons. Le second en contient trois fois autant. Il reste 60 places
sur le premier et 20 sur le second. Le second peut donc accueillir
40 chansons de moins. Si la capacité passe à 50, le second appareil est
déjà trop rempli. Le calcul échoue avant la comparaison.

| Question | Calcul |
| --- | --- |
| Quel est l'écart entre les deux scores ? | Retirer le plus petit du plus grand. |
| Combien de femelles de plus que de mâles ? | Retirer le nombre de mâles du nombre de femelles. Refuser un résultat négatif. |
| Combien de chemises sans boutons ? | Retirer du groupe indiqué les chemises avec boutons de ce groupe. |

Les [essais](../tests/soldes.tsv) permutent les observations, changent le
sujet de la question et dépassent une capacité. Les expressions
« сьогодні » et « вчора » dans la question excluent un cumul sur deux
jours. Une négation est acceptée seulement dans le cas précis où le
second lecteur n'a lu aucune page ce jour-là.

Au numéro 190, les billets sont payés en groupe. Le calcul applique aussi
au groupe le prix de chaque attraction avant le partage. Lean contrôle
le calcul sous cette interprétation.

## Comptes et devises

Le [lecteur de comptes](../src/registre_comptes.c) reconnaît chaque
montant, effectif, fraction et taux dans l'ordre du texte. Il garde une
seule devise. Il convertit les centimes ou les kopecks avant de calculer,
puis revient à l'unité de la question. Un taux de remise s'applique au
prix du lot concerné.

Olha reçoit 5 hryvnias par jour. Elle achète deux pommes à 25 kopecks
chacune. Elle garde donc 5 − 2 × 25 / 100, soit 4,50 hryvnias par jour.
En quatre jours, elle économise 18 hryvnias. Si les pommes coûtent
350 kopecks chacune, le retrait dépasse le budget. La lecture échoue.

Les [essais](../tests/comptes.tsv) changent la devise, le nombre de
billets, le budget et la durée. Pour une location de groupe, le lecteur
retire les absents avant de compter les suppléments. En dessous du
forfait, le supplément vaut zéro. Une quantité de lots nulle ne peut
pas servir de diviseur.

Les tournures admises restent délimitées. Dans les questions de prix
du cahier, « у центрах » est lu comme « у центах » pour un tarif en
dollars. Au numéro 853, chaque lot contient un panier de chaque sorte.
Ces interprétations linguistiques restent des conventions. Lean vérifie
les calculs obtenus. Le numéro 145 reste en attente en mode autonome.
Le prénom de la question diffère de celui du récit. Une
[confirmation explicite](#confirmer-une-donnée-absente) permet le calcul.

## Effectifs composés

Le [lecteur des effectifs](../src/registre_effectifs.c) réutilise la
[distribution en groupes](../src/registre_groupes.c). Chaque groupe
a un effectif et une quantité par membre. Le moteur multiplie ces
deux nombres pour chaque groupe, puis additionne les produits.

Une personne achète sept paquets de crayons. Trois contiennent huit
crayons chacun et quatre en contiennent six chacun.

| Contrôle | Calcul | Résultat |
| --- | --- | ---: |
| Paquets annoncés | 3 + 4 | 7 |
| Crayons dans le premier groupe | 3 × 8 | 24 |
| Crayons dans le second groupe | 4 × 6 | 24 |
| Crayons achetés | 24 + 24 | 48 |

Si le texte annonce huit paquets, il manque le contenu d'un paquet.
Le lecteur refuse la réponse. Il vérifie aussi les quantités écrites
en lettres, les membres qui n'ont rien acheté et le solde de chaque
retrait avant l'arrivée d'une nouvelle livraison.

Les [essais](../tests/effectifs_composes.tsv) changent le nombre de
groupes, les unités et le sens des comparaisons. Les énoncés sans aucun
chiffre sont aussi éprouvés avec des quantités écrites en lettres.
Pour la question 591, on prévoit une place pour la personne qui organise
l'événement. Pour la question 1138, le calcul du mélange suppose que les
deux volumes d'eau se mélangent sans perte de chaleur. Ces conventions
sont des hypothèses de lecture.

## Répartitions proportionnelles

Le [lecteur des répartitions](../src/registre_reliquats.c) conserve deux
nombres pour chaque groupe, la part déjà comptée et le reste. Le
[lecteur des coefficients](../src/registre_coefficients.c) rattache
ensuite les mots de comparaison à la quantité concernée.

Une file contient 24 personnes le matin. La moitié vote avant midi.
À 17 heures, la moitié des personnes encore en attente a voté.

| Étape | Base | Votants de cette étape | Reste |
| --- | ---: | ---: | ---: |
| Avant midi | 24 | 12 | 12 |
| De midi à 17 heures | 12 | 6 | 6 |

La question doit reprendre la dernière heure observée. La seconde moitié
porte sur 12 personnes. Les [tests](../tests/reliquats.tsv) refusent
une autre heure, une fraction supérieure au tout ou un partage qui
produirait une fraction de personne.

Dans un autobus, une entrée peut être proportionnelle à la sortie du
même arrêt. Le registre contrôle les sorties avant de calculer les
entrées. Pour les comparaisons de poids, VESUM vérifie aussi le rôle des
mots après « стільки ж, скільки ».

Les règles du cahier gardent des limites de lecture. Au numéro 326, le
personnel est réparti en deux catégories. Au numéro 354, les trois
activités constituent ensemble la première part du temps. Au numéro 372,
les ventes et les retours sont comptés en paires. Au numéro 444, le
pourcentage réduit la durée de nage. Au numéro 895, les paiements sont
proportionnels au nombre de tontes. Au numéro 1199, la seconde plantation
de chênes dépasse la première du nombre indiqué. Lean contrôle les
conséquences arithmétiques de ces choix.

## Conversions de mesures

Le [lecteur des mesures](../src/registre_conversions.c) commence par
associer chaque nombre à son unité. Il calcule dans la même unité pour
toute la somme. La conversion demandée vient à la fin.

Par exemple, six petits pains de six pouces occupent 36 pouces.
Deux baguettes d'un pied ajoutent 24 pouces. La rangée de 60 pouces
mesure donc cinq pieds. Inverser les deux noms dans la liste des lots
ne change pas le résultat. Donner deux longueurs au même article laisse
l'autre article sans mesure. Le lecteur refuse ce cas.

Pour un séjour du soir au lendemain matin, le calcul compte les minutes
jusqu'à minuit, puis les minutes du lendemain. Le séjour doit tenir dans
le forfait long. Une heure incomplète demande une règle de facturation
supplémentaire. Le lecteur vérifie les tarifs et les durées répétés avant
de comparer les coûts. Les [essais](../tests/mesures_mixtes.tsv) changent
une seule donnée à la fois.

Pour les exercices du cahier, la pyramide suppose une hauteur par étage.
Le coût du stationnement reprend le minimum indiqué. Le lecteur conserve
le sens ukrainien de la dizaine. Il ne la convertit jamais en douzaine
pour retrouver le corrigé.

## Ventilation des quantités

Le [lecteur](../src/registre_ventilation.c) distingue les quantités,
les positions et les identifiants. Le [budget](../src/registre_budget.c)
associe les produits aux prix par leur nom dans VESUM.

Pour un sondage, 20 % de 50 personnes en donnent 10. Les 60 % suivants
portent sur les 40 personnes qui restent. Le deuxième groupe en compte
donc 24 et le dernier 16. Dans la question 761, un numéro comme `#7`
désigne le cheval choisi. Demander le premier ou le deuxième cheval
change la réponse. Le lecteur exige trois numéros distincts et une
question qui reprend l'un des trois. Il refuse un numéro inconnu,
un choix répété ou un signe `#` étranger à cette construction.

Pour un transport, diviser la masse totale par la capacité donne une
borne inférieure après arrondi supérieur. Le calcul vérifie aussi
que les colis peuvent être distribués en chargements identiques.
Quatre sacs de cinq livres et deux caisses de dix livres remplissent
deux chargements de vingt livres. Chacun contient deux sacs et une
caisse. Un autre rangement peut exister quand ce contrôle échoue.
Le lecteur laisse alors la question ouverte.

Pour les achats, deux articles peuvent partager un tarif. Chaque nom
de la liste doit renvoyer à un seul prix. Les [essais](../tests/ventilation.tsv)
permutent les achats, remplacent un nom et répètent un article.

Les conventions suivantes précisent les limites de ces lectures.

- La question 506 compare les rendements de deux achats sans mélange de formats.
- La question 807 applique le multiplicateur au taux de réussite du groupe précédent.
- La question 1184 compte les objets conservés et ceux ramassés à la fin.
  Les objets relancés ne sont plus disponibles.
- Pour la question 1191, les livraisons sont disponibles le jour de la
  commande. La preuve porte sur le solde de chaque fin de journée.
- La question 1252 indique que la dernière face se termine avec la précédente.

## Portée de la question

Le [lecteur](../src/registre_portee.c) sépare une consigne finale,
une précision sur le calendrier et une deuxième question. Chaque
lecture vérifie sa propre ponctuation. Une parenthèse inconnue ne peut
pas être supprimée pour obtenir un résultat.

Pour la question 1017, chaque hausse annuelle porte sur le prix
initial. Avec un prix de 102 et un taux de 5 % pendant trois ans,
les trois hausses valent chacune 5,10. Le prix final vaut 117,30.
La demande explicite d'arrondi donne 117. À égale distance de deux
entiers, la convention est de choisir le plus grand.

Pour la question 611, le tarif par mètre reste commun aux deux rues.
Le lecteur calcule les deux coûts puis répond à la dernière question,
qui porte sur leur différence. Dans la question 1097, la période
inclut les deux dates. Le rappel sur la durée du mois est vérifié.

Les mots qui expriment une approximation ont une portée précise.
Pour le cas 1196, l'heure permet de retrouver le groupe cité. Les
effectifs sont entiers. Pour le cas 1216, la question porte explicitement
sur l'erreur d'une estimation. Le taux de remplissage sert à construire
cette estimation. La quantité observée intervient seulement dans le
calcul de l'écart absolu.

Les [essais](../tests/portee.tsv) contrôlent les changements de consigne,
d'unité et de date. Ils vérifient aussi le recouvrement de deux groupes,
les durées positives du relais et les sous-totaux du calendrier.

### Préciser le nombre de périodes hebdomadaires

Deux blocs de trente feuilles par semaine donnent soixante feuilles
par semaine. Pour connaître le total mensuel, il faut préciser combien
de fois compter cette consommation. Un mois peut contenir quatre ou
cinq occurrences d'un même jour de la semaine.

Le [lecteur](../src/registre_semaines.c) propose deux hypothèses
sur des périodes entières. Dans l'[atelier](../demo/Atelier.html),
la question « Чи врахувати чотири щотижневі періоди за місяць замість п’яти? »
présente 240 et 300. Choisir le premier bouton pour quatre périodes,
le second pour cinq. Si aucune hypothèse ne convient, laisser les deux
boutons libres. Le choix reste lié au texte et aux deux calculs dans
l'onglet. Toute modification du texte ou des calculs change cette clé.

![Choix de la surface ou de la période](choix-base.svg)

Le serveur local vérifie les deux résultats dans Lean avant de proposer
le choix. Hors ligne, la page produit le module à vérifier séparément.
La commande suivante permet de vérifier les trois cas dans Lean.

~~~sh
sed -n '3p' tests/semaines.tsv | cut -f3 > build/papier.txt
for mode in '?semaines' '?semaines 4' '?semaines 5'
do
    { printf '%s\n' "$mode"; cat build/papier.txt; } | build/uklean formule > build/Papier.lean
    lean build/Papier.lean
done
~~~

Le premier module prouve que les deux totaux diffèrent. Les deux autres
prouvent aussi que le résultat correspond au choix indiqué. La preuve
porte sur le calcul conditionnel. Elle ne déduit aucune durée du calendrier.

Les [quatre essais](../tests/semaines.tsv) couvrent le papier, une paie
avec prime, un déficit de livraison et une location. La paie suppose des
semaines payées en entier avec la prime. La location suppose une séance
par jour de location. Les questions 121, 305, 573 et 1004 restent des
refus dans la mesure autonome, qui ne fournit aucun choix.

### Échelles et capacités

Un pneu effectue 725 tours sur deux milles. Pour 400 milles par mois,
on compte 4 800 milles par an, soit 1 740 000 tours. Une limite de
10 440 000 tours donne six ans. Le [lecteur](../src/registre_echelles.c)
vérifie l'unité de distance avant d'appliquer ce rapport. Remplacer
les deux milles par deux kilomètres sans convertir le trajet déclenche
un refus.

Le point ou la virgule reste le séparateur décimal du lecteur général.
Le lecteur spécialisé applique les conventions suivantes.

- Dans un nombre de tours comme `10,440,000`, chaque virgule sépare un
  groupe de trois chiffres. Le lecteur exige au moins deux virgules.
- Les exercices 820 et 1039 utilisent deux montants en dollars groupés
  par milliers. Dans ces deux constructions, une virgule suivie de
  trois zéros indique un millier. Cette convention dépend du format de
  la source. Pour éviter l'ambiguïté, écrire `50 000`.
- Pour la marche du mois de juin, lire `9,300` comme 9,3 milles
  donnerait un trajet inférieur aux deux marches prévues chaque jour.
  La lecture par milliers doit laisser une distance supplémentaire
  positive ou nulle. Si les deux lectures conviennent, le calcul s'arrête.

Chaque groupe possède sa position dans le texte. Le registre multiplie
le groupe précédent par mille avant d'ajouter le suivant. Les
[essais](../tests/echelles.tsv) vérifient les changements de devise, les
groupes incomplets et un nombre trop grand.

Pour les pages imprimées, les quatre positions et les numéros de page
doivent se correspondre. Pour le repas, le lecteur exprime les grandes
portions en petites portions avant de retirer le dîner. Enfin, dans la
question 1013, les deux pertes de charge portent sur la capacité totale.
La durée annoncée comme approximative donne une estimation de 94 %.
Lean vérifie l'addition exacte des valeurs retenues.

### Précisions de lecture

L'[atelier](../demo/Atelier.html) indique au-dessus du résultat si le
calcul utilise une estimation de durée, une estimation de charge, un
groupement de dollars par milliers ou une correction du nom de l'unité.
Le [compilateur](../src/registre_composition.c) ajoute la même précision
en français au module Lean. La note explique le choix linguistique.
Elle ne fait pas partie de la preuve.

Pour la question 175, une minute et demie vaut 90 secondes. La coupe
demande environ cinq secondes de plus. Pour 60 pièces de même taille,
la préparation dure donc environ 95 minutes. Le registre conserve la
fraction jusqu'à la conversion finale. Modifier la durée de coupe de
cinq à six secondes donne 96 minutes.

Dans la question 1287, « центрах » désigne normalement des centres.
La lecture monétaire retient « центах » pour une question sur le montant
possédé par une personne déjà nommée. Elle exige plusieurs groupes de
pièces et au moins une valeur en cents explicitement écrite. Une mention
de lieu comme « у центрах міста » arrête cette correction. Le texte
original reste visible. Corriger le mot dans la saisie supprime la note
et conserve le résultat de 105 cents.

Les [variantes et refus](../tests/precisions.tsv) font varier le nombre
de pièces, la durée de préparation, le produit, le lieu et la personne.
Le [test de la page](../tests/base.py) vérifie que la note disparaît
quand elle ne s'applique plus.

### Repères de calcul

Le [lecteur](../src/registre_reperes.c) conserve l’unité et la grandeur
visée. L’atelier affiche les conventions à côté du calcul. Les cinq
exemples suivants font partie des résultats numériques du tableau.

| Exemple | Calcul | Interprétation |
| --- | --- | --- |
| 185 | 100 × (3/6 − 1/4) = 25 | Écart en points de pourcentage. Le dé est supposé équilibré et les lancers indépendants. |
| 341 | 3 + 4 × 1 − (2 + 1) = 4 | Il reste quatre balles en main. Les deux balles rattrapées et la balle perdue expliquent les trois chutes. |
| 424 | 28 + 4 = 32 et 28 − 6 + 2 = 24 | Le deuxième article coûtait **8 de moins** avant remise. L’écart absolu correspond au corrigé. Le sens de la question est inversé. |
| 974 | 50 + (50/2 + 4) = 79 | Le modèle scolaire fixe à 50 le nombre d’États des États-Unis. Il déduit l’autre effectif de la relation donnée. |
| 1002 | 17 h − 180 minutes = 14 h | La réponse du cahier est 2 sur un cadran de douze heures. La page affiche 14:00 (2 PM). |

Pour le dernier exemple, Lean vérifie aussi la correspondance des deux
cadrans. Le lecteur exige une heure entière le même jour. Les
[tests](../tests/reperes.tsv) couvrent midi, minuit, les unités
incompatibles et les changements de sens. Une égalité numérique avec
le corrigé ne garantit pas la justesse des hypothèses linguistiques.

### Choisir une hypothèse de calcul

Le lecteur attend une réponse quand deux hypothèses admissibles donnent
des nombres différents. Pour les camions, chaque objet pèse 75 livres.
Un véhicule de capacité 2 000 livres emporte 26 objets entiers. Trois
véhicules n’en emportent que 78. Il en faut quatre pour 80 objets.
Si la charge peut être divisée, ses 6 000 livres tiennent dans trois
véhicules. La question « Чи потрібно перевозити кожен предмет цілим,
без поділу між вантажівками? » propose donc 4 pour « Так » et 3 pour « Ні ».

![Choix d’une hypothèse dans le calcul](choix-base.svg)

Les [lectures possibles](../src/registre_hypotheses.c) et les
[conventions](../src/registre_conventions.c) alimentent le même graphe.
Le compilateur vérifie les unités, les quantités et les bornes, puis
émet un module Lean avec deux valeurs distinctes. Si elles coïncident,
la commande de clarification refuse ce témoin. Une hypothèse déjà
précisée ou une entrée incompatible peut aussi conduire à un refus.

| Donnée à préciser | Exemples |
| --- | --- |
| Cumul ou valeur sur une seule période | 214, 1051 |
| Objets indivisibles, pages ou feuilles, dizaines ou douzaines | 289, 952, 1242 |
| Durée du taux, paie, calendrier, nombre de préparations | 381, 410, 511, 1239 |
| Traversées successives, fréquence des applications, nombre de soins supplémentaires | 836, 978, 1227 |
| Base de la fraction, du taux ou du multiplicateur | 955, 1049, 1167 |
| Dépendance des deux gains | 1153 |

Pour 1153, les deux chances de gain sont de 20 % et 60 %. L’indépendance
donne 12 % de gains conjoints. Si chaque gain du premier billet entraîne
celui du second, on obtient 20 %. Le graphe vérifie les quatre issues
possibles de chaque modèle et leur somme de 100 %. D’autres dépendances
restent possibles. Le lecteur peut laisser la question sans réponse.

Pour vérifier les trois modules du premier exemple, exécuter ces commandes.

~~~sh
awk -F '\t' '!/^#/ {print $3; exit}' tests/hypotheses.tsv > build/charge.txt
for mode in '?lecture' '?lecture oui' '?lecture non'
do
    { printf '%s\n' "$mode"; cat build/charge.txt; } | build/uklean formule > build/Charge.lean
    lean -DwarningAsError=true build/Charge.lean
done
~~~

Le premier appel affiche les deux valeurs. Les appels suivants prouvent
que la solution est la valeur choisie. Le serveur local compare le
module natif à celui de la page pour la question et vérifie les montants
avec Lean. Hors ligne, la page prépare les modules pour une vérification
séparée. L’empreinte porte sur le texte complet et le module des deux
lectures. Une modification du texte invalide le choix enregistré.

Les [essais](../tests/hypotheses.tsv) changent les données pour chaque
lecture. Les [contrôles](../tests/wasm/hypotheses.js) comparent les deux
compilateurs, vérifient les trois modules avec Lean et testent les refus.
Aucun clic ne participe à la [mesure autonome](corpus.md).

### Confirmer une donnée absente

Quand une seule hypothèse permet de poursuivre, le [lecteur](../src/registre_condition.c)
la formule en ukrainien. « Так » confirme la convention. « Ні » laisse le
problème sans réponse. On peut annuler la décision. Les noms, les prix
et les unités sont relus à chaque compilation. La valeur du corrigé ne
fait jamais partie de la commande.

| Cas | Information à confirmer | Valeur sous cette hypothèse |
| --- | --- | ---: |
| 61 | La question manque. On cherche les bons fruits et les catégories sont disjointes. | 17 |
| 145 | Les deux prénoms désignent la même personne et le devis comprend les clients potentiels. | 20 |
| 257 | Les pièces non précisées valent chacune un cent et les billets un dollar. | 45 |
| 547 | L’alphabet à recopier compte 26 lettres. | 130 |
| 641 | Le prix du véhicule inclut le remorquage. | 43 500 |

Exécuter les deux commandes suivantes avec le premier exemple.

~~~sh
awk -F '\t' '!/^#/ {print $2; exit}' tests/conditions.tsv > build/panier.txt
for mode in '?condition' '?condition oui'
do
    { printf '%s\n' "$mode"; cat build/panier.txt; } | build/uklean formule > build/Panier.lean
    lean -DwarningAsError=true build/Panier.lean
done
~~~

Les deux appels affichent 17. Le premier module définit seulement un
candidat. Le second contient aussi la solution et la preuve de son
égalité avec ce candidat. L’acceptation de la convention relève du
lecteur. Les [tests de refus](../tests/conditions.tsv) changent notamment
les devises, les achats, les personnes ou le nom de l’alphabet.

## Appliquer une convention scolaire

Le [registre](../src/registre_releve.c) reçoit la commande fermée
`?scolaire` sur la première ligne et l’énoncé sur la suivante.
Chaque lecteur reconstruit les valeurs dans un graphe distinct.
Le [diagramme UML](scolaire.svg) et son [source](scolaire.puml)
situent cette étape dans l’atelier.

~~~sh
{ echo '?scolaire'; sed -n '3p' tests/semaines.tsv | cut -f3; } | build/uklean formule
~~~

[Deux hypothèses](../src/registre_hypotheses.c) peuvent conduire à des
résultats différents. Lean vérifie chaque valeur, leur différence et
le lien entre la solution et la branche retenue. Pour une [donnée
absente](../src/registre_condition.c), la preuve donne la valeur
conditionnelle. Le commentaire français précise l’hypothèse.

Supposer que la charge des camions est divisible change le problème.
Une lecture qui exige des objets entiers reste disponible en désactivant
le profil. Le [test des variantes](../tests/wasm/scolaire.js) compare
la sortie native et la page, puis contrôle la valeur calculée par Lean.

### Conserver deux calculs

Le [lecteur de variantes](../src/registre_relectures.c) rend explicite
une reformulation de la question. Dans le profil scolaire, il sélectionne
la seconde valeur. Voici les six cas du lot.

| N° | Première lecture | Reformulation du corrigé |
| --- | --- | --- |
| 19 | 84 œufs font 42/5 dizaines. | 84 œufs font 7 douzaines. |
| 307 | Les deux périodes se partagent la moitié des 20 pains, soit 5 chacune. | Chaque période reçoit la moitié des 20 pains, soit 10. |
| 369 | Le score avant le gain vaut 3 × 8 − 14 = 10. | Le gain relatif vaut 3 × 8. On obtient 8 + 24 − 14 = 18. |
| 650 | La quantité atteint 70 fois la base, puis augmente de 20 000, soit 160 000. | L’augmentation seule vaut 70 fois la base, soit 162 000 au total. |
| 655 | Pour 24 œufs, il faut 3 boîtes de dix. | Il faut 2 boîtes de douze. |
| 769 | Les deux lecteurs ont lu 300 + 150 = 450 livres. | Si les deux réalisent le projet au même rythme relatif, le total atteint 675. |

« Десяток » désigne dix unités. Le passage à douze modifie donc l’unité.
Dans le terminal, remplacer la première ligne par `?lecture oui` pour
examiner le premier calcul, ou par `?lecture non` pour le second.
Les [essais](../tests/relectures.tsv) changent les nombres, le support,
la personne ou l’unité et vérifient les refus.

## Donner une durée explicite

Pour une cadence hebdomadaire, préciser la durée dans la question permet
d’éviter une convention sur la longueur du mois.

~~~sh
printf '%s\n' '?donnees' 'Мігель використовує 2 блоки паперу на тиждень для своїх малюнків. Якщо в одному блоці паперу 30 аркушів, скільки аркушів паперу він використовує за 6 тижнів?' | build/uklean formule
~~~

Le [lecteur](../src/registre_semaines.c) forme la quantité hebdomadaire
de 60 feuilles, puis utilise le nombre de semaines du texte, ici six.
La réponse est 360. L’[architecture](composition.md#prendre-en-compte-une-précision-donnée-par-lauteur)
conserve la même distinction entre la cadence et l’intervalle pour le
salaire, les livraisons et le coût de location.

## Identifier la relation qui change le résultat

Dans une collecte à rythme constant, diviser l’objectif par le montant
horaire donne la durée totale. Pour répondre à « скільки годин їм потрібно
ще збирати », il faut aussi retrancher le temps écoulé. Au numéro 707
les deux lectures donnent respectivement neuf et six heures.
Le [mode d’examen](composition.md#comparer-deux-calculs-contestés)
indique la modification avant la sélection. Son
[rejeu conditionnel](corpus.md#rejouer-les-textes-initiaux-sans-formule-annotée)
reste séparé des lectures scolaires et autonomes.

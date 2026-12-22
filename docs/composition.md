<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Composer les relations d'un récit

uklean | Auteur — Dmytro Shytyi

Le dernier lecteur des grandeurs construit une expression par quantité.
Il utilise le même [registre](../src/ir_registre.c) dans le terminal et
l'atelier. Le [diagramme UML](composition.svg) montre les décisions.
Le [source PlantUML](composition.puml) permet de le modifier.
Le [lecteur de la ferme](proposition-ferme.md) intervient en amont
pour les questions qui opposent deux espèces. Il vérifie une paire
d’effectifs avec deux équations et conserve les octets de la question.

```sh
printf '%s\n' 'У саду 17 яблунь, на 5 груш більше, ніж яблунь, і вдвічі більше слив, ніж груш. Скільки дерев усього?' | build/uklean semantique --auto
```

Le jardin contient 17 pommiers. Les poiriers sont cinq de plus, soit 22.
Il y a deux fois autant de pruniers que de poiriers, soit 44. La réponse
est donc 83. Changer cinq en sept donne 89. La valeur de la seconde ligne
sert à la fois au total et au calcul de la troisième.

Le [découpage](../src/registre_composition.c) conserve les intervalles
d'octets, les nombres rationnels et les facteurs écrits en lettres. Le
[lecteur de comparaisons](../src/registre_relations.c) cherche un objet,
un nom ou un rang explicite. Une proposition relative peut fournir la base
après l'écart. Quand le tout est donné, la dernière part est le complément.
Lean vérifie la non-négativité des quantités dérivées et la restitution
du tout. Le calcul se limite à seize termes et aux comparaisons entières.

La [batterie de variantes](../tests/formule.c) fait varier les quantités
et les opérations. Elle comprend des refus pour un antécédent absent,
des unités incompatibles, un partage non entier et un dépassement de capacité.
Les [tests de bout en bout](../tests/comparaisons.tsv) passent dans Lean.
La preuve porte sur les relations retenues. Une association linguistique
incorrecte reste possible, en particulier si le récit implique plusieurs
propriétaires ou une catégorie non exprimée.

## Isoler le calcul sous hypothèse

Le [profil scolaire](corpus.md#activer-les-conventions-scolaires) conserve
le graphe de calcul et la justification du choix. Le [diagramme UML](scolaire.svg)
montre le point de décision. Une valeur obtenue sous hypothèse reste
identifiable dans la page, le module Lean et le journal.

Quand la composition a déjà donné un nombre, l’atelier ne propose la
[seconde valeur](bilans.md#conserver-deux-calculs) en mode scolaire que si
la première reproduit exactement le calcul initial. La preuve expose les
deux valeurs rationnelles. Désactiver le profil rétablit la première lecture.

## Vérifier l’objet demandé

Dans l’exemple du jardin, remplacer « Скільки дерев усього? » par
« Скільки корів усього? » conserve tous les nombres. Répondre 83 donnerait
un nombre de vaches sans avoir observé une seule vache.

Le lecteur vérifie les noms avant de former la somme. VESUM rapproche
les formes d’un même nom. La [table des classes](../src/scene.c) indique
qu’un pommier est un arbre. Les règles de [composition](../src/registre_relations.c)
précisent les cas où le contexte compte. Ainsi, « груша » peut désigner
le fruit ou l’arbre. Une question sur les arbres autorise le poirier.
Une question sur les seules poires demande un sous-total et ne permet pas
de cumuler toutes les espèces. Pour les rapports, les compléments et
les achats à prix fixe, un nom explicite après « скільки » doit retrouver
un objet du récit ou une devise reconnue.

Ce vocabulaire est limité. Un refus peut donc signaler une catégorie
absente. Les relations admises restent des choix de modélisation à relire.

## Distinguer une période et un total

Si une quantité est donnée pour mercredi, puis pour jeudi, la phrase
« у п'ятницю втричі більше, ніж у середу » multiplie celle de mercredi
par trois. Le lecteur recherche le jour désigné parmi les faits précédents.
Deux quantités associées au même mercredi laissent le lien indéterminé.
La règle refuse aussi une date absente.

Les noms de l'objet peuvent changer de forme. VESUM permet de rapprocher
« банани » et « бананів » dans un récit de collecte. La question doit
porter sur la collection de la même personne. Une fraction comme « 1/4 від
кількості яблук першого ящика » exige un rang et une quantité entière
après multiplication.

## Répartir selon un rapport

Le [lecteur de rapports](../src/registre_rapport.c) traite deux groupes
ordonnés. Dans un rapport de 3 à 5, le premier groupe reçoit trois parts
et le second cinq. Si le total vaut 64, une part vaut 8. Si le second
groupe contient à lui seul 65 objets, une part vaut 13.

Le lecteur identifie l'objet demandé dans la question. Il peut comparer
les deux parts, déduire une dépense ou calculer un âge futur. Il exige
un résultat initial entier pour chaque groupe. Un coefficient nul, un
groupe non identifié et un solde négatif entraînent un refus.

Lean vérifie que les deux produits croisés sont égaux et que les parts
restituent la donnée initiale. Les [tests](../tests/repartition.tsv)
inversent les noms sans changer les coefficients. La réponse doit changer
quand la question porte toujours sur le même objet.

## Convertir les lots avant de compter

Le [lecteur de lots](../src/registre_lots.c) sépare les pièces de monnaie
des objets vendus par douzaines. Il convertit chaque lot avant de calculer
le solde. Une douzaine et demie contient 18 objets. Deux douzaines de
verres et trois douzaines d'assiettes ne permettent pas de perdre 25 verres.
Le registre vérifie un solde par type d'objet à chaque retrait.

Pour les pièces américaines, le cent sert d'unité commune. Un nickel vaut
cinq cents, un dime dix cents et un quarter vingt-cinq cents. Le lecteur
exige une valeur identifiable. Pour un achat à prix fixe, deux inégalités
prouvent que la somme suffit pour la quantité annoncée et qu'une unité
supplémentaire dépasserait le budget. Les [tests de lots](../tests/groupes.tsv)
incluent des montants insuffisants et des coupures de valeur inconnue.

## Vérifier que la réponse suit les données

```sh
node tests/wasm/test.js --page --parametres
```

Le [test](../tests/wasm/parametres.js) exerce six propriétés distinctes.

1. Pour 709 calculs, il applique trois variations. Le
   [tableau des paramètres](../tests/parametres.tsv) ne contient que le numéro,
   les positions à modifier et le pas. La première lettre correspond au
   premier groupe de chiffres. Une décimale contient deux groupes.
   Deux lettres font varier deux nombres du même pas. Au numéro 21,
   ajouter trois litres à la première boisson augmente aussi le volume
   final de trois litres. Au numéro 898, le stock final suit l'achat.
   Pour un nombre écrit en lettres, le test remplace aussi
   la constante du témoin par le paramètre correspondant. Le lecteur reçoit
   uniquement la question. Un second appel compile la formule du cahier.
   Lean prouve que les deux réponses sont égales pour les 709 originaux et
   les 2 127 variantes. On exige quatre réponses distinctes par énoncé.
2. Un générateur indépendant compose des récits de deux à quatre boîtes.
   Chaque nouvelle boîte peut peser sept kilogrammes de plus, sept de moins
   ou deux fois autant que n'importe quelle boîte précédente. Cela donne
   3 récits pour deux boîtes, 18 pour trois et 162 pour quatre. Lean
   contrôle les 183 totaux. En remplaçant le dernier lien par une référence
   à la boîte elle-même, le lecteur de composition refuse les 183 cycles.

3. Le générateur conserve les nombres et remplace les kilogrammes demandés
   par des kilomètres dans les 183 récits. Dans 573 autres énoncés,
   il remplace la cible après « скільки » par des tracteurs. Quand la
   question introduit son propre prix unitaire, la substitution porte
   sur la devise. Le lecteur de composition doit refuser les 756 variantes.
4. Le test construit 36 questions sur des classes de même effectif.
   Les filles représentent de 0 à 100 % des élèves. À données identiques,
   la question porte tour à tour sur les filles puis sur les garçons.
   Lean contrôle chaque résultat par rapport à l'effectif choisi au départ.
5. Pour deux, trois et quatre produits, le test permute toutes les lignes
   de la commande. Lean contrôle les 32 totaux. Pour chaque commande, le
   test crée trois erreurs en répétant un produit, en ajoutant un nom
   inconnu à la place d'un produit ou en remplaçant le sucre par du sel
   dans une recette. Il contrôle aussi les 96 paniers obtenus en faisant
   varier la monnaie et l'ordre des achats. Au total, 128 calculs doivent
   réussir et 288 associations incorrectes doivent échouer.
6. Sur une à trois étapes, un prix augmente ou diminue de 10 % du prix
   initial ou du dernier prix. Lean contrôle les 84 suites possibles.

Ces tests mesurent la variation des paramètres et le choix d'un antécédent
dans une grammaire bornée. Les 2 127 variantes conservent les formulations
d'un jeu déjà étudié. Elles ne constituent pas une mesure sur un corpus
indépendant.

Le [test des mélanges](../tests/wasm/melanges.js) fait varier les deux
volumes, la perte et la boisson renversée. Il exprime l'eau attendue en
douzièmes de litre. Lean compare ce nombre entier à douze fois la réponse.
Les 16 lectures ont chacune un total incompatible à refuser. Huit autres
questions désignent une troisième boisson absente du mélange.

## Prendre en compte une précision donnée par l’auteur

Le [lecteur C17](../src/registre_donnees.c) traite certaines relations
dont la base, la durée ou l’unité sont indiquées dans le texte.
L’atelier l’essaie automatiquement. Dans le terminal, la commande
`?donnees` permet d’isoler ce lecteur.

~~~sh
printf '%s\n' '?donnees' '60 учнів мають бути розділені на групи по 6 учнів у кожній. Для проведення заходу потрібно 12 груп. Скільки ще груп потрібно сформувати?' | build/uklean formule
~~~

Chaque groupe compte six élèves. Les soixante élèves forment donc dix
groupes. Il reste deux groupes à former pour atteindre douze. Si on lit
« 6 груп », le nombre six désigne des groupes entiers. Ce lecteur écarte
alors le calcul précédent.

Le [diagramme UML](donnees.svg) et son [source](donnees.puml) décrivent
le parcours. Le registre conserve les positions des quantités et les
contrôles sur chaque opération. Par exemple, un partage de personnes
doit donner un entier et le prix d’une option incluse ne doit pas être
ajouté une seconde fois. Le mode explicite fonctionne avec le profil
scolaire désactivé. Il ne consulte aucun fichier d’exercices.

Les [variantes](../tests/donnees.tsv) modifient les quantités, les unités,
les noms et la portée des comparaisons. Les [tests](../tests/wasm/donnees.js)
comparent les modules natifs et WebAssembly, puis la valeur vérifiée
dans Lean avec celle attendue. La grammaire reste limitée aux constructions
décrites par les lecteurs. Lean vérifie leurs conséquences arithmétiques.

## Comparer deux calculs contestés

Dans l’atelier, cocher « Comparer les calculs contestés ». Cette option
est désactivée au départ. Elle intervient avant les conventions scolaires.
Elle sert à discuter une modification de la consigne. Le second calcul
peut contredire un fait explicite. Le premier peut aussi dépendre d’une
hypothèse commune, par exemple deux hausses de salaire de même taux.

~~~sh
printf '%s\n' '?examen' "Іван та його сусідка Оля їдять по 5 груш на день. Скільки груш вони з'їдять за 12 днів?" | build/uklean formule > build/Examen.lean
lean build/Examen.lean
~~~

Le premier calcul donne 120 poires. Attribuer une seule poire par jour
à la seconde personne donne 72. Cette modification est arbitraire.
Le [lecteur C17](../src/registre_examen.c) expose les deux calculs avec
leurs prémisses. Il ne consulte ni le numéro ni les réponses du cahier.
Le [diagramme UML](examen.puml) montre les deux branches du graphe.

Dans le terminal, remplacer la première ligne par `?examen oui` pour
garder la première relation ou `?examen non` pour retenir la seconde.
Sans choix, le module montre la différence sans définir de solution.
Dans l’atelier, les boutons affichent les deux valeurs. Le choix reste
lié au texte et au témoin dans l’onglet. Une modification du texte
déclenche un nouvel examen. La page autonome génère le module. Le serveur
local et les tests le vérifient dans Lean.

Les [tests](../tests/wasm/examen.js) vérifient les lectures natives et
WebAssembly sur les 14 cas et sur des quantités modifiées. La grammaire
repère des relations locales. Elle peut encore se tromper sur un nom,
une unité ou une négation. Le noyau vérifie les calculs des deux graphes.
Il ne certifie pas l’intention du rédacteur.

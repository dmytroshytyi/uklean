<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Composer les relations d'un récit

Le dernier lecteur des grandeurs construit une expression par quantité.
Il utilise le même [registre](../src/ir_registre.c) dans le terminal et
l'atelier. Le [diagramme UML](composition.svg) montre les décisions.
Le [source PlantUML](composition.puml) permet de le modifier.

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

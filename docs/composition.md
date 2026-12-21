<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Composer les relations d'un récit

Le dernier lecteur des grandeurs construit une expression par quantité.
Il utilise le même [registre](../src/ir_registre.c) dans le terminal et
l'atelier. Le [diagramme UML](composition.puml) montre les décisions.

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

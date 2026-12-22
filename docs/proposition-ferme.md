<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Compter deux espèces à la ferme

uklean | Auteur — Dmytro Shytyi

Le lecteur autonome reconnaît une question sur deux espèces. Il prend
le nombre total d’animaux, puis utilise le nombre de pattes ou le rapport
entre les deux effectifs. Il retrouve le nombre demandé dans la question.

## Lire la question seule

~~~sh
echo 'На фермі є 20 тварин, всі або корови, або кури. Вони мають у цілому 70 ніг. Скільки з цих тварин є коровами?' > build/question.txt
build/uklean semantique --auto < build/question.txt > build/Ferme.lean
lean -DwarningAsError=true build/Ferme.lean
~~~

Le résultat vaut 15. Si les 20 animaux avaient deux pattes chacun,
on compterait 40 pattes. Chaque vache en ajoute deux. Les 30 pattes
supplémentaires correspondent donc à 15 vaches.

L’[atelier](../demo/Atelier.html) utilise le même [lecteur C17](../src/ferme.c)
compilé en WebAssembly. Le marqueur `?ferme` indique quel lecteur relancer.
Il ne contient aucun nombre. Le lecteur relit l’énoncé et construit une
consigne contrôlée. La page affiche le résultat calculé et produit le code
Lean. La vérification a lieu à l’exécution du module dans Lean.

![Vérification du modèle](ferme.svg)

Le [diagramme UML](ferme.puml) montre les deux contrôles nécessaires
à la preuve. Lean reconstruit la question et la consigne depuis le même
modèle puis compare les octets UTF-8. Il vérifie les effectifs et démontre
l’unicité de la réponse dans ce modèle. La grammaire fixe les espaces,
la ponctuation et la casse. Une fin de ligne LF ou CRLF est facultative.

## Vérifier une reformulation externe

Le proposeur reçoit seulement la question. Un autre programme peut fournir
le même format de texte contrôlé. Le vérificateur reçoit séparément
l’original et la proposition. Les deux textes restent des données.

```sh
echo 'На фермі є 20 тварин, всі або корови, або кури. Вони мають у цілому 70 ніг. Скільки з цих тварин є коровами?' > build/question.txt
build/uklean ferme proposer < build/question.txt > build/candidat.txt
build/uklean ferme verifier build/candidat.txt < build/question.txt > build/Reponse.lean
lean build/Reponse.lean
```

La reformulation est « корови + кури = 20. Ніг = 70. Знайди кількість корів. »
Le modèle scolaire attribue deux pattes aux poules, aux oies et aux canards.
Il en attribue quatre aux vaches, aux lapins et aux chèvres. Cette convention
est explicite dans [Ferme.lean](../lean/Ferme.lean). Utiliser cette commande
uniquement si cette convention convient à la question.

La variable x compte les bipèdes et y les quadrupèdes. Le texte impose
x + y = 20 et 2x + 4y = 70. La cible désigne les vaches, donc y.
Lean vérifie que x = 5 et y = 15 satisfont les deux équations et que
toute autre solution entière naturelle donne ces mêmes effectifs.

La seconde forme donne le double ou le triple d’un groupe et demande
le nombre total de pattes. Le lecteur contrôle le génitif du groupe
comparé et l’instrumental du groupe demandé. Les deux espèces peuvent
échanger leur place. Les formes reconnues et les deux constructions sont
énumérées dans le module Lean. Les quantités positives ont au plus six
chiffres. La consigne et la source occupent chacune une ligne de moins
de 4 096 octets, sans la fin de ligne facultative LF ou CRLF.

`ferme auto` enchaîne les deux opérations. Le test `make test-ferme` change
les espèces, l’ordre, la proportion et la cible. Une cible différente est
refusée même quand les deux groupes ont exactement le même effectif.

Les [essais du navigateur](../tests/wasm/ferme.js) changent les
effectifs, inversent les deux espèces, puis changent la grandeur
demandée. Ils vérifient 28 modèles dans Lean et contrôlent 14 refus.
Un autre essai modifie le premier octet dans le module. Lean refuse
le certificat.

Les exercices 340 et 1318 ont servi à choisir les deux constructions.
Ils sont désormais résolus en lecture autonome. L’option `--propositions`
reste disponible pour essayer une reformulation après un refus.

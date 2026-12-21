<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Vérifier une reformulation externe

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

L’évaluation avec `--propositions` essaie ce lecteur après un refus des
autres lecteurs. Les cas 340 et 1318 ont servi à choisir ces constructions.
Leur réussite mesure la couverture de ce cahier. Elle ne constitue pas
une mesure de généralisation à des questions inédites.

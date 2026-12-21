<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Examiner chaque échec

Le [relevé par énoncé](diagnostic.tsv) correspond au lecteur autonome de
`a603609`. Chacune des 786 lignes conserve le numéro du [cahier](../exemples/cahier.tsv).
Les 533 autres questions donnent la valeur de référence. Le proposeur facultatif
résout ensuite les cas 340, 596, 882 et 1318.

Le relevé sépare trois observations.

1. Le statut vient du navigateur et de Lean. Un texte reconnu sans solution
   numérique porte le statut `texte`. Une valeur encore dépendante d'une donnée
   absente porte le statut `variable`.
2. Chaque lecteur C reçoit séparément la question seule. Le code 0 indique une
   lecture, 2 une construction non reconnue et 3 un refus de la règle.
   L'étape est la dernière visitée dans le lecteur de prose. La position du
   registre est un décalage en octets UTF-8 depuis zéro. Elle indique où le
   lecteur a rendu la main. Une tentative abandonnée peut revenir en arrière.
3. La première lettre décrit l'opération principale retenue à la relecture.
   Une seconde précise une opération associée. Les indices lexicaux, le calcul
   du cahier et sa description aident à examiner cette décision. La dernière
   colonne signale les réserves sur le corrigé ou le texte.

| Code | Relation | Code | Relation |
| --- | --- | --- | --- |
| A | Chronologie | B | Bilan de mouvements |
| C | Comparaison | D | Cadence ou durée |
| E | Équation à inverser | F | Fraction ou partage |
| G | Groupes ou produits | M | Moyenne |
| P | Pourcentage | R | Arrondi ou lots entiers |
| U | Conversion | V | Prix et recettes |
| X | Progression ou dénombrement particulier | ? | Nouvelle ligne à examiner |

Par exemple, la question 455 indique que chaque personne mange quatre pommes
par jour. Le résultat de 240 pour deux personnes et trente jours est cohérent
avec le texte. Le corrigé attend 150. Les cas 513 et 975 demandent
respectivement la longueur d'un tour et le salaire horaire. Une valeur
supplémentaire changerait les données du problème.

## Reproduire et comparer

Produire les journaux avec [la mesure du corpus](corpus.md). Conserver le
premier avant de modifier le lecteur. Depuis la racine du dépôt, exécuter
les commandes suivantes.

```sh
make test-diagnostic
python3 -B scripts/diagnostic.py build/avant.jsonl > build/avant.tsv
python3 -B scripts/diagnostic.py build/apres.jsonl --avant build/avant.jsonl > build/apres.tsv
awk -F '\t' '$1 == 455 {print $2}' exemples/cahier.tsv
```

La commande compare les identifiants, les références et les statuts. Une
perte ou une nouvelle réponse incorrecte fait échouer la comparaison.
Le relevé décrit les lecteurs du binaire utilisé. Rejouer chaque version avec
son binaire pour localiser un changement d'étape. Le classement manuel reste
dans ce dossier. Le compilateur et les proposeurs ne le consultent jamais.

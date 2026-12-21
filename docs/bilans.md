<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Retrouver la quantité manquante

Chaque [observation](../src/releve.h) contient une valeur, une position dans
le texte, une forme et le nom proposé par VESUM. Une devise éventuelle est
conservée. Le [lecteur](../src/registre_releve.c) reçoit le texte seul
quand les lecteurs spécialisés et la composition précédente ont rendu la main.
Il sépare les heures écrites avec deux points des quantités à additionner.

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

<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Examiner chaque échec

uklean | Auteur — Dmytro Shytyi

[Ouvrir les 786 fiches](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html)
ou ouvrir le [fichier local](../demo/Diagnostic.html) dans un navigateur.
La recherche accepte un numéro, un mot ukrainien, une partie du commentaire
ou un emplacement dans le code. Les filtres se combinent. Par exemple,
choisir la comparaison et les cas sans égalité avec le corrigé laisse
8 énoncés. La page fonctionne hors ligne. Seuls les liens vers le code
source demandent une connexion.

## Comparer les textes

Le filtre [Comparer les énoncés révisés](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#revision)
ouvre les 48 variantes à côté des textes initiaux. Chaque fiche donne le
motif de la modification. Les deux liens envoient uniquement le texte
choisi à l’atelier. Insérer ce texte puis lancer le calcul en laissant
les conventions scolaires désactivées. Pour le numéro 455, le passage de
quatre pommes à une pour la voisine change le total de 240 à 150.
Les [deux mesures](corpus.md#comparer-les-deux-éditions) restent séparées.

## Comparer les modes

Le tableau en tête de page reprend les [quatre mesures](corpus.md#rejouer-les-textes-initiaux-sans-formule-annotée).
Chaque bouton affiche les fiches ajoutées à cette étape et efface les
filtres précédents. On peut ainsi vérifier les 32 conventions, les
14 modifications de prémisses et les [deux données externes](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#variable).

Le filtre [Accord sous hypothèse](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#scolaire)
réunit les 32 énoncés pour lesquels une convention change la réponse.
Chaque fiche précise la règle et le résultat. Essayer le numéro 369.
Le calcul initial donne 10. Cocher « Autoriser les conventions scolaires »
fait apparaître les deux valeurs et retient 18 sous hypothèse.

Le filtre [Écart après hypothèses](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#restant)
isole les 16 cas qui nécessitent encore une intervention du corrigé.
Les deux variables exigent une donnée absente. Les 14 autres cas ont un
calcul annoté. Le [rejeu complet](corpus.md#vérifier-les-16-écarts)
vérifie la provenance de chaque résultat.

La [liste des conventions](conventions.tsv) provient des journaux validés.
Pour la renouveler après une mesure, lancer ces deux commandes et examiner
les différences avant de publier le relevé.

~~~sh
python3 -B tests/scolaire.py --ecrire
python3 -B scripts/suivi.py --ecrire
~~~

## Comparer deux calculs sur le même texte

Le filtre [Deux calculs contestés](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#examen)
réunit les 14 paires du [rejeu conditionnel](corpus.md#rejouer-les-textes-initiaux-sans-formule-annotée).
Ouvrir le texte initial, l’insérer et cocher « Comparer les calculs contestés ».
Choisir une valeur après lecture de la modification. Les deux variables
sans valeur restent dans le filtre « Écart après hypothèses ».

Après `make test-examen`, le relevé peut être régénéré avec
`python3 -B tests/examen.py --ecrire` puis `python3 -B scripts/suivi.py --ecrire`.

## Examiner une décision

Le filtre [Décision attendue](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#guidage)
réunit les 21 choix entre deux lectures et les 5 confirmations de données
absentes. Deux filtres permettent de séparer ces groupes. Le filtre
[Réserve](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#reserve)
affiche les 22 énoncés nécessitant une relecture du texte ou du corrigé.

1. Rechercher la fiche 289 et ouvrir l’énoncé dans l’atelier.
2. Choisir « Insérer l’énoncé du lien », puis « Produire le code Lean 4 ».
3. Vérifier la question sur les camions. Il en faut quatre si les objets
   restent entiers et trois si la charge est divisible.

Le [diagramme UML](diagnostic.puml) montre les données échangées.
Le lien contient seulement le texte ukrainien après le signe « # ».
Le numéro, la formule, le choix du test et la réponse restent dans le
diagnostic ou ses fichiers de contrôle. Le champ reste vide avant le clic.
Pour utiliser les deux pages hors ligne, placer les deux fichiers HTML
dans le même dossier.

![Du diagnostic à la lecture dans l’atelier](diagnostic.svg)

## Lire une fiche

Le [relevé par énoncé](diagnostic.tsv) part du lecteur autonome de
`a603609`. Chacune des 786 lignes conserve le numéro du [cahier](../exemples/cahier.tsv).
Les 533 autres questions donnent la valeur de référence. Le lecteur des
[deux espèces](proposition-ferme.md) résout les cas 340 et 1318. Les âges aux lignes 596 et 882 sont déduits directement.

Le relevé sépare cinq observations.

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
   du cahier et sa description aident à examiner cette décision. La colonne
   « réserve » signale les difficultés du corrigé ou du texte.
4. La condition en C situe le retour observé en instrumentant une copie
   des lecteurs lors de la relecture. Les liens visent la révision
   [7233bce](https://github.com/dmytroshytyi/uklean/commit/7233bcee147f4a23cd2a9e4cbcacbca8d3cab601).
   Les 40 conditions correspondent aux mêmes codes et étapes que lors
   de la première mesure. Le terme relevé précise la condition quand un
   signe ou un mot la déclenche. Un trait long indique une absence de terme.
   Ce point d’arrêt concerne uniquement le lecteur de prose. Par exemple,
   un refus sur le signe % ne signifie pas que les autres lecteurs ignorent
   les pourcentages, ni que supprimer ce signe suffirait à résoudre le cas.
5. Les quatre dernières colonnes comparent les deux modes après ajout des
   [règles de composition](composition.md) et des [bilans](bilans.md). Le résultat numérique provient
   du second mode. La référence du corpus reste inchangée. Le lecteur
   autonome gagne 738 réponses. Le proposeur donne le même total.
   Les 48 cas restants comprennent 38 refus, deux inconnues et huit autres valeurs. Le [bilan](corpus.md) présente
   aussi les 533 réponses déjà exactes.

Le [rejeu des décisions](corpus.md#rejouer-les-décisions-documentées)
distingue 21 choix entre deux lectures et 5 hypothèses à confirmer
parmi les 38 refus. Les 12 autres refus, les deux inconnues et les
huit résultats différents forment les 22 cas commentés dans le cahier.

Les cadences (10), les arrondis (4) et les comparaisons (8) représentent
22 des 48 cas restants. Les familles se fondent sur le calcul
à construire. Ainsi, les 98 arrêts sur le signe « - » couvrent aussi bien
des noms composés que des qualificatifs de mesure et de la ponctuation.
Les traiter tous comme une soustraction fausserait le calcul.

Chaque ligne du tableau compte une seule fois chaque énoncé de la
famille, selon sa première lettre. Le filtre « Sans égalité avec le
corrigé » correspond à la dernière colonne.

| Code | Relation principale | Au départ | Gains autonomes | Gains du proposeur | Restent |
| --- | --- | ---: | ---: | ---: | ---: |
| C | Comparaison | 142 | 134 | 0 | 8 |
| D | Cadence | 88 | 78 | 0 | 10 |
| P | Pourcentage | 83 | 79 | 0 | 4 |
| F | Partage | 92 | 86 | 0 | 6 |
| R | Arrondi | 71 | 67 | 0 | 4 |
| G | Groupes | 66 | 64 | 0 | 2 |
| E | Inversion | 40 | 37 | 0 | 3 |
| U | Conversion | 49 | 44 | 0 | 5 |
| B | Bilan | 41 | 39 | 0 | 2 |
| V | Prix | 57 | 57 | 0 | 0 |
| X | Progression | 18 | 17 | 0 | 1 |
| M | Moyenne | 12 | 11 | 0 | 1 |
| A | Chronologie | 27 | 25 | 0 | 2 |
| | Total | 786 | 738 | 0 | 48 |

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

## Vérifier la page publiée

Le relevé enrichi est une photographie de la mesure. La commande de
comparaison ci-dessus produit les quatorze colonnes de travail pour une
nouvelle analyse. Elle ne modifie pas les sept dernières colonnes relues
du relevé publié. La page ajoute le type de clarification du
[fichier de test](../tests/choix.tsv) à chaque fiche concernée.
La commande refuse une décision sans fiche ou portant sur une réponse
déjà résolue. Le [test du navigateur](../tests/liens_diagnostic.py)
contrôle les 786 liens initiaux, les 48 variantes et l’insertion manuelle sur un écran de 390 pixels.
Lancer `python3 -B tests/liens_diagnostic.py` après installation des
[dépendances du navigateur](corpus.md#reproduire-le-diagnostic).
Pour publier une nouvelle mesure, examiner d'abord chaque réponse
qui change. Mettre à jour le tableau des familles ci-dessus et les deux lignes du tableau dans
[le bilan du corpus](corpus.md). Puis exécuter les commandes suivantes.

```sh
python3 -B scripts/suivi.py --actualiser build/corpus-uk/resultats.jsonl build/corpus-uk/propositions.jsonl
git diff -- docs/diagnostic.tsv
```

Le script compare les questions du corpus au cahier et contrôle l'ordre
des deux journaux. Il protège les succès précédents, y compris les 533
absents du tableau. Seuls les deux statuts actuels et le résultat numérique
sont remplacés. Une proposition doit suivre un refus du lecteur autonome.
La commande suivante reconstruit la page hors ligne à partir du tableau
déjà publié.

```sh
python3 -B scripts/suivi.py --ecrire
make test-diagnostic
```

Le test contrôle la numérotation, les calculs, les comptes par statut et
l’identité des données affichées avec le tableau et les questions sources.

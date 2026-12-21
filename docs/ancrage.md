<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Vérifier une inclusion de classes

Une classe est un ensemble d'objets. Dire que chaque poisson est un animal
signifie que tout membre de la classe des poissons appartient aussi à celle
des animaux. Si chaque animal est un être vivant, on peut en déduire que
chaque poisson est un être vivant.

## Premier essai

Après la préparation de Lean et de VESUM décrite dans le fichier README,
lancer ces commandes à la racine du dépôt.

```sh
make
build/uklean ancrage --trace < exemples/ancrage/poisson.txt > build/Poisson.lean
lean -DwarningAsError=true build/Poisson.lean
```

La commande lit trois phrases, dans l'ordre ukrainien, français et anglais.
Chaque phrase contient deux hypothèses suivies d'une conclusion. Ouvrir
[poisson.txt](../exemples/ancrage/poisson.txt) pour voir la ponctuation.
Les cinq fichiers du dossier donnent des exemples complets.

## Architecture UML

![Les trois analyses convergent avant la preuve](ancrage.svg)

Le graphe de traitement est défini dans [main.c](../src/main.c).
Chaque nœud attend ses prédécesseurs. Les trois lectures sont distinctes.
Le premier échec arrête le traitement avant publication. Le fichier
[ancrage.puml](ancrage.puml) donne la source du diagramme.

1. La lecture contrôle les caractères et sépare les mots.
2. VESUM donne les analyses possibles des formes ukrainiennes. Le registre
   de [ancrage.c](../src/ancrage.c) associe chaque sens à une classe.
3. Le sujet est au nominatif. Le quantificateur et le qualificatif
   s'accordent avec lui. Le verbe « є » introduit un attribut à
   l'instrumental. « Твариною є кожна риба » garde le même sens que
   « кожна риба є твариною ».
4. Le français et l'anglais utilisent les groupes nominaux du registre.
   Les deux hypothèses et la conclusion doivent correspondre dans le même ordre.
5. Lean compare les trois arbres et démontre l'implication pour toute
   interprétation des classes. La sortie standard reçoit le module complet.

## Limites du registre

| Exemple | Première classe | Classe intermédiaire | Dernière classe |
| --- | --- | --- | --- |
| poisson | риба | тварина | істота |
| appareil | прилад | пристрій | предмет |
| paquet | пакет | повідомлення | предмет |
| serrure | дверний замок | механізм | предмет |
| chateau | феодальний замок | будівля | споруда |

Les lectures de « замок » portent les étiquettes VESUM `xp1` et `xp2`.
Dans ce registre, « дверний » sélectionne la serrure et « феодальний »
sélectionne le château. Sans qualificatif, les deux sens restent possibles.
Les traductions ne peuvent pas choisir à la place du texte ukrainien.

Les hypothèses appartiennent au texte. Le registre ne fournit aucun fait
sur les objets du monde. Par exemple, la preuve sur les paquets reste
conditionnelle aux deux hypothèses. La validité du raisonnement est
distincte de la validité empirique de ces hypothèses. Le choix du sens
et la rédaction des entrées du registre restent à examiner humainement.

## Contrôles

`python3 tests/ancrage.py build/uklean` teste les cinq triplets, l'inversion,
les désaccords, une ambiguïté et une conclusion sans preuve.
`make test-tagtext` vérifie séparément que chaque lecture retenue figure
parmi les candidats de TagText. Cette comparaison utilise Java 21.
La compilation utilise uniquement le code C, VESUM et Lean.

Le code de retour 2 signale un format incorrect, 3 une lecture ou un accord
refusé, 4 un échec du contrôle Lean et 5 une ressource indisponible.
Toujours vérifier le code de retour avant d'utiliser la sortie.

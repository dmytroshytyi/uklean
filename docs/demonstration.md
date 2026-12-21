<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Reproduire « L’arithmétique du soir »

L’objectif est d’obtenir une page autonome et quatre fichiers Lean vérifiés.
Le poème décrit cent fenêtres éclairées. Le dernier vers en désigne une seule.
La démonstration montre comment les deux décomptes peuvent porter sur la même façade.

## Préparer Ubuntu 24.04 sur x86_64

Prévoir une connexion Internet, un navigateur et au moins 6 Go d’espace libre.
Les données de [VESUM 6.8.6](vesum.md) sont sous licence CC BY-NC-SA 4.0.
Pour un usage commercial de ces données, obtenir les droits correspondants.

~~~sh
sudo apt update
sudo apt install -y build-essential libssl-dev git ca-certificates curl bzip2 tar zstd coreutils diffutils python3 xdg-utils
git clone https://github.com/dmytroshytyi/uklean.git
cd uklean
git submodule update --init --recursive --single-branch --depth=1 --jobs=4
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make demonstration
~~~

Les sous-modules sont récupérés aux révisions fixées par le dépôt. Si le transfert
s’interrompt, relancer la commande `git submodule update` ci-dessus. Les scripts
contrôlent les empreintes des archives de Lean et de VESUM. Lean est installé
dans le projet. Le compilateur et la coordination des étapes sont écrits en C17.
Python 3 sert à comparer les sources intégrées dans la page.

## Ouvrir la démonstration

Dans une session graphique, depuis la racine du dépôt, exécuter la commande suivante.

~~~sh
xdg-open bui../tests/poeme/ArithmetiqueDuSoir.html
~~~

Sur une machine sans interface graphique, copier ce fichier HTML sur un poste
équipé d’un navigateur et l’ouvrir directement. La page fonctionne hors ligne.
Le bouton « Reproduire » donne les commandes dans chacune des trois langues.
« Poème entier » affiche les douze correspondances entre les vers et le code.
« Preuve / Lean 4 » donne accès aux trois modules intégrés à la page. À la fin, les cent fenêtres
restent allumées et une seule attire le regard.

Dans un nouveau terminal, revenir à la racine du dépôt et relancer uniquement
les commandes suivantes si les dépendances sont déjà installées.

~~~sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make demonstration
~~~

## Distinguer les calculs des annotations

Le fichier [poeme.txt](../exemples/recits/poeme.txt) contient neuf phrases par
langue. Le compilateur lit les phrases ukrainiennes avec VESUM et les
[règles du récit](../regles/recits.tsv). Il compare chaque événement à ses
deux traductions. Le français et l’anglais doivent préserver l’action, l’objet
et la valeur. Les neuf lignes suivantes alimentent la génération de `Recit.lean`.

| Ligne | Texte ukrainien | Rôle dans le calcul |
| --- | --- | --- |
| 1 | Засвітив одне вікно. | Le premier lot contient une fenêtre. |
| 2 | Тоді ще три. | Le deuxième lot en ajoute trois. |
| 3 | Ще п’ять. | Le troisième lot confirme le pas de deux. |
| 4 | Ще сім. | Le quatrième lot confirme la progression. |
| 5 | Десять на десять. | Le carré fixe dix étapes et dix fenêtres par côté. |
| 6 | Я нарахував сто вікон. | Le total annoncé de cent doit être démontré. |
| 7 | Ти підійшла до свого. | Une fenêtre devient la cible. |
| 8 | Я полічив знову. | Le nouveau décompte peut viser l’ensemble ou la cible. |
| 9 | Одне. | Seul le décompte de la cible donne un. |

Les deux autres strophes sont annotées à la main dans
[Contexte.lean](../tests/poeme/Contexte.lean). La première prête au soir la capacité
d’apprendre à compter. La seconde décrit la lumière qui monte, tourne à gauche
et semble se souvenir du chemin. Lean contrôle la cohérence des définitions.
L’interprétation littéraire reste un choix humain.

## Vérifier les fichiers produits

| Fichier dans `build/demo/` | Origine et contrôle |
| --- | --- |
| `Angle.lean` | Le compilateur traduit [Angle.txt](../tests/poeme/Angle.txt) et fait vérifier par Lean la règle d’addition pour un angle de la façade. |
| `Recit.lean` | Le mode sémantique génère les preuves de la progression, du total et du décompte final à partir des neuf phrases. |
| `CentFenetres.lean` | La démonstration historique reprend la règle d’angle et ajoute à la main la preuve par récurrence et le choix d’une fenêtre. Lean vérifie le module complet. |
| `Contexte.lean` | Lean vérifie les annotations manuelles des deux strophes. |
| `ArithmetiqueDuSoir.html` | La page intègre les trois modules `CentFenetres.lean`, `Recit.lean` et `Contexte.lean`. |

Le [script de démonstration](../scripts/demonstration.sh) compare les deux modules
générés aux références de `demo/`, puis vérifie les trois sources intégrées dans
le HTML octet par octet. Il contrôle aussi les entrées trilingues, les noms
des déclarations et la présence de la règle de l’angle dans la preuve initiale.
La cible `make verification` effectue ces mêmes contrôles dans GitHub Actions.
Un échec de preuve, une source absente ou un écart
interrompt la commande avant la publication. Un ancien résultat peut donc rester
dans `build/demo/`. Vérifier que la commande s’est terminée avec succès avant de
diffuser la page.

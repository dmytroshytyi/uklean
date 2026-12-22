<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# L’arithmétique du soir et l’atelier

uklean | Auteur — Dmytro Shytyi

Depuis la racine du dépôt, exécuter `make demonstration` avec Make et Python 3.
Les deux pages de `build/demo/` fonctionnent hors ligne dans un navigateur.

## Lire le poème

~~~sh
xdg-open build/demo/ArithmetiqueDuSoir.html
~~~

Choisir la langue puis « Animation » pour regarder les fenêtres s’allumer.
Le trait doré marque les vers dont le code Lean 4 apparaît sous la façade.
Par exemple, « Ще п’ять. » correspond à `ajout 1 2 2 = 5`. Le premier terme
vaut 1, le pas vaut 2 et le troisième groupe a pour indice 2.
La même déclaration accompagne les traductions française et anglaise.

L’image [ArithmetiqueDuSoir.svg](../demo/ArithmetiqueDuSoir.svg) accompagne
la page HTML dans le même dossier. Les trois README utilisent cette même
animation avec les fragments `#uk`, `#fr` et `#en`. Si le navigateur réduit
les mouvements, l’image montre le dernier vers et sa preuve.

« Suite » et les flèches du clavier permettent de lire les six strophes à son
rythme. « Poème entier » met les vers en regard des déclarations Lean.
« Preuve / Lean 4 » donne accès aux trois modules de la page.

- uklean traduit [neuf vers par langue](../exemples/recits/poeme.txt) en événements dans [Recit.lean](../tests/poeme/Recit.lean). La somme des dix premiers nombres impairs donne cent fenêtres. Au dernier vers, le regard en sélectionne une seule.
- [Contexte.lean](../tests/poeme/Contexte.lean) décrit les deux strophes annotées à la main, où le soir apprend à compter et la lumière retrouve son chemin.
- [CentFenetres.lean](../tests/poeme/CentFenetres.lean) conserve la preuve d’origine. La récurrence et le choix final d’une fenêtre y ont été ajoutés à la main à partir de la [règle de l’angle](../tests/poeme/Angle.txt).

## Ouvrir un atelier vide

L’atelier ne charge aucun texte initial et n’intègre aucune réponse de référence.

~~~sh
xdg-open build/demo/Atelier.html
~~~

Saisir le texte dans le champ ukrainien. Choisir « Analyser le texte ukrainien »
pour examiner les mots et les relations ou « Produire le code Lean 4 » pour
demander un modèle. Les raisonnements dépendent des règles disponibles.
La page produit du code. Pour le vérifier, utiliser Lean ou le
[serveur local](atelier.md#lancer-le-serveur-local).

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
make
make atelier
~~~

Les sous-modules sont récupérés aux révisions fixées par le dépôt. Si le transfert
s’interrompt, relancer la commande `git submodule update` ci-dessus. Les scripts
contrôlent les empreintes des archives de Lean et de VESUM. Lean est installé
dans le projet. Le compilateur et la coordination des étapes sont écrits en C17.
Python 3 prépare les index. Le serveur local ouvre le même atelier.

## Contrôler une modification

Après modification du code C ou des règles, utiliser `make atelier-web`
pour reconstruire le moteur et `make test-atelier` pour contrôler la page.
Les jeux de phrases WebAssembly résident dans `tests/wasm`.

Une fois Lean et VESUM installés, `make test-poeme` régénère les modules
`Angle.lean` et `Recit.lean` et vérifie les preuves dans un dossier temporaire.
Le [script de contrôle](../tests/poeme/verifier.sh) compare aussi les modules
intégrés au HTML avec leurs sources et les vers de l’animation avec ceux de la
page dans les trois langues. Il compare les douze extraits du SVG et la
définition de `ajout` aux déclarations d’origine. Lean vérifie ensuite les
deux modules avec les retours à la ligne et les retraits de l’animation.

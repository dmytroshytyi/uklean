<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# L’arithmétique du soir et l’atelier

La commande `make demonstration` prépare deux pages autonomes.

## Lire le poème

Ouvrir `build/demo/ArithmetiqueDuSoir.html`. Les flèches permettent de lire les six étapes. Le bouton de preuve donne accès aux fichiers Lean. Le calcul du récit provient du compilateur. La récurrence et le choix du sens du dernier vers ont été formalisés à la main. La commande `make test-poeme` vérifie les fichiers intégrés à la page.

## Ouvrir un atelier vide

L’atelier est une page indépendante.
Elle fonctionne hors ligne et demande uniquement Python 3, Make et un navigateur
si le dépôt est déjà présent. Elle ne charge aucun texte initial et n’intègre
aucune réponse de référence.

~~~sh
make demonstration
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
La cible `make test-poeme` vérifie les anciens modules dans un répertoire
temporaire. Elle ne copie aucun fichier dans la démonstration.

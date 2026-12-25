<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Un fichier pour le terminal et l’atelier

uklean | Auteur — Dmytro Shytyi

Téléchargez `uklean-linux-x86_64` depuis [GitHub Releases](https://github.com/dmytroshytyi/uklean/releases/latest).
La plateforme de référence est Ubuntu 24.04 x86-64 avec glibc et les bibliothèques
système de GNU C++. Avant de lancer le programme, comparez son empreinte SHA-256
à celle indiquée dans les notes de la version téléchargée.

~~~sh
sha256sum uklean-linux-x86_64
~~~

Si les deux empreintes correspondent, lancez l’atelier.

~~~sh
chmod +x uklean-linux-x86_64
./uklean-linux-x86_64 --version
./uklean-linux-x86_64 atelier
~~~

Le terminal affiche `uklean | Auteur : Dmytro Shytyi` au démarrage.
La signature passe par la sortie d’erreur lorsqu’elle est reliée au terminal.
La sortie standard reste réservée au résultat de la commande. Les options
`--help` et `--version` indiquent aussi l’auteur, même avec une redirection.

Ouvrir [l’atelier local](http://127.0.0.1:8765/) dans le navigateur.
Le serveur écoute uniquement sur l’adresse locale. Pour l’arrêter, taper
Ctrl+C dans le terminal.

## Service Linux

Sur Ubuntu 24.04 x86-64 avec systemd, installer `curl` et `iproute2` si
nécessaire. Arrêter toute instance manuelle sur le port 8765. Prévoir
environ 400 Mio dans `/usr/local` et 2 Gio libres dans `/var/cache`.
Le système doit autoriser l’exécution des outils dans ce cache.

Le [script d’installation](../install-service.sh) est prévu pour le
[binaire v0.1.1](https://github.com/dmytroshytyi/uklean/releases/download/v0.1.1/uklean-linux-x86_64).
Depuis la racine du dépôt, indiquez le chemin de ce fichier.

~~~sh
less install-service.sh
sudo bash install-service.sh ./uklean-linux-x86_64
~~~

Le script vérifie l’empreinte SHA-256 de **v0.1.1** avant d’installer
`/usr/local/bin/uklean` et `/etc/systemd/system/uklean.service`.

Pour passer de v0.1.0 à v0.1.1, lancer la même commande avec le nouveau
script et le nouveau binaire. Le script contrôle les deux fichiers de
l’installation précédente avant de les remplacer. Il redémarre le service
et restaure les anciens fichiers en cas d’échec. Prévoir la place pour les
deux versions pendant cette opération. La commande `uklean --version`
doit ensuite afficher `v0.1.1` et `Dmytro Shytyi`.

Ouvrir [l’atelier](http://127.0.0.1:8765/) depuis la machine qui exécute
le service. Les comptes locaux peuvent y accéder. Pour utiliser un serveur
distant, ouvrir un tunnel depuis le poste de travail avec
`ssh -L 8765:127.0.0.1:8765 utilisateur@serveur`.

systemd active le service à chaque démarrage. Il lance le programme sous
un compte dynamique sans privilèges et réserve `/var/cache/uklean-atelier`
au service. Le premier lancement décompresse les outils. Le démarrage
se termine lorsque la page répond. Une nouvelle installation de la même
version conserve le processus actif. Le script refuse de remplacer une unité
modifiée ou un exécutable étranger.

![Installation du service](service.svg)

Pour lire l’unité avant installation, vérifier le service, consulter ses
journaux ou le redémarrer, utiliser la commande correspondante.

~~~sh
bash install-service.sh --unit
systemctl status uklean.service
sudo journalctl -u uklean.service -n 50 --no-pager
sudo systemctl restart uklean.service
~~~

Pour arrêter le service et supprimer son activation, son cache, son unité
et son binaire, exécuter la commande suivante. Les caches des utilisateurs
et la copie téléchargée restent disponibles.

~~~sh
sudo bash install-service.sh --uninstall
~~~

Le [test du service](../tests/service.sh) utilise une machine temporaire
Ubuntu 24.04. Il vérifie notamment une réponse de Lean après le redémarrage.

## Calculer depuis le terminal

~~~sh
printf '%s\n' 'В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?' > recit.txt
./uklean-linux-x86_64 semantique --auto < recit.txt > Don.lean
./uklean-linux-x86_64 don verifier Don.lean < recit.txt
~~~

La première commande du compilateur écrit le module Lean dans `Don.lean`.
La seconde contrôle ce certificat et affiche 17. Les chemins fournis par
l’utilisateur partent du dossier courant. La commande `--help` présente
les autres entrées.

## Premier démarrage

Le [lanceur C17](../distribution/lanceur.c) et le compilateur font partie
du même exécutable. L’aide et la version sont disponibles immédiatement.
Pour les autres commandes, prévoir 2 Gio libres dans un dossier privé où
l’exécution est permise. Le lanceur place les outils et données dans
`$XDG_CACHE_HOME/uklean` ou, par défaut, dans `$HOME/.cache/uklean`.
Il ne télécharge rien. Il vérifie l’empreinte du contenu intégré avant
de le décompresser puis renomme le dossier complet en une seule opération.
Une nouvelle exécution réutilise le dossier de cette version.

![Démarrage du fichier unique](distribution.svg)

Conserver ce cache sous le contrôle du compte local. En cas de fichier
manquant ou endommagé, arrêter les processus uklean puis déplacer le
dossier du cache. Le prochain lancement le recrée depuis l’exécutable.
Pour désinstaller le logiciel, supprimer le binaire et son cache.

Les modules générés importent Init et Std. Le fichier contient les
composants de Lean nécessaires à ces modules. Pour `c-verifie`, CBMC
utilise le préprocesseur Clang fourni par la même distribution de Lean.
Le fichier `assert.h` transforme chaque assertion en une propriété CBMC.
Les [conditions propres aux composants](dependances.md) restent applicables.
La commande `--licences` donne les mentions incluses. Les index dérivés de
VESUM conservent la licence CC BY-NC-SA 4.0 des données.

## Construire et vérifier

Sur Ubuntu 24.04, installer les outils de compilation de C17, Python 3,
Git, curl, bzip2, zstd et les paquets de développement de zlib, Zstandard
et OpenSSL. Depuis une copie neuve du dépôt, exécuter les commandes suivantes.

~~~sh
git submodule update --init --depth=1 -- tiers/dict_uk tiers/cbmc
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
sh scripts/cbmc.sh
make vesum
make -j2 test-distribution
~~~

Le [test](../tests/distribution.py) copie seulement le fichier livré dans
un dossier temporaire vide. Il teste le terminal, le certificat, les
deux générateurs de C17, le serveur local et plusieurs refus avec un
`PATH` initialement vide. Il utilise le port local 8765.

La [publication](../.github/workflows/publication.yml) est déclenchée par
une modification de [version](../distribution/version) fusionnée dans
`main`. Elle associe le tag à la révision testée, joint un seul fichier
et inscrit son empreinte dans les notes. Le dernier contrôle télécharge
ce fichier depuis GitHub et le compare octet par octet à celui testé.

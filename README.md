<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# uklean

uklean vérifie une même proposition mathématique écrite en ukrainien, en français et en anglais. Le compilateur C17 lit les trois phrases, compare leur structure et demande à Lean 4 de démontrer la proposition. Il écrit le module Lean sur la sortie standard après validation.

Le domaine comprend les entiers naturels, l'addition, six comparaisons et les implications. Chaque construction autorisée a une traduction explicite. Le compilateur refuse le texte libre, les mots sans définition et les hypothèses pour lesquelles il ne trouve aucun témoin.

## Premier essai

Sous Linux x86_64, prévoir Git, GNU Make, un compilateur C17, la locale C.UTF-8, les en-têtes OpenSSL 3 (libssl-dev sous Debian), curl, sha256sum, bzip2, tar et zstd. Le script installe Lean 4.37.1 dans le projet et contrôle son empreinte. Prévoir 6 Go disponibles pour la construction et les dépendances.

La compilation des phrases exige [VESUM 6.8.6](docs/vesum.md). Ses données sont soumises à la licence CC BY-NC-SA 4.0. Vérifier les droits nécessaires avant tout usage commercial.

~~~sh
git clone https://github.com/dmytroshytyi/uklean.git
cd uklean
git submodule update --init --recursive --single-branch --depth=1 --jobs=4
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
build/uklean --trace < exemples/transitivite.txt > build/Transitivite.lean
lean build/Transitivite.lean
~~~

Si la bonne version de Lean est déjà dans le chemin de recherche, les étapes d'installation et de configuration du chemin sont facultatives. Pour un dépôt déjà cloné, reprendre à la commande git submodule update. Elle limite l’historique téléchargé et conserve les versions enregistrées dans le projet. Si la connexion est interrompue, relancer cette même commande.

## Lire un exemple

L'entrée contient trois lignes dans l'ordre UK, FR, EN. Chaque phrase se termine par un point. Le fichier peut commencer par l'en-tête fourni dans les exemples.

~~~text
Число x плюс число 1 більше від числа x.
Le nombre x plus le nombre 1 est supérieur au nombre x.
The number x is less than the number 1 plus the number x.
~~~

Les deux premières phrases donnent « x + 1 > x ». La troisième donne « x < 1 + x ». Le comparateur autorise l'inversion des arguments avec inversion de la relation, ainsi que l'échange des termes d'une somme. Lean vérifie ensuite l'équivalence et le théorème pour toute valeur naturelle de x.

Remplacer 1 par 2 dans la seule phrase française conserve une proposition vraie. Cette modification change pourtant le calcul demandé. uklean la refuse avant d'appeler Lean.

## Utiliser le dictionnaire

Par défaut, uklean charge build/dict_corp_vis.txt. L'option --vesum change uniquement son emplacement. Le compilateur vérifie le contenu intégral de l'export, puis exige une seule analyse compatible par mot lexical ukrainien. Un fichier absent ou modifié produit le code 5 et une sortie vide.

La grammaire fixe les constructions admises. VESUM fournit les analyses morphologiques. Les règles mathématiques donnent leur sens aux expressions.

~~~sh
build/uklean --vesum build/dict_corp_vis.txt < exemples/egalite.txt > build/Egalite.lean
make test-vesum
~~~

## Examiner un cycle lexical

~~~sh
build/uklean miroir < exemples/cycle.tsv > build/Miroir.lean
~~~

Cette commande lit des relations déjà identifiées et fonctionne sans dictionnaire. Elle conserve les noms et les relations, regroupe les mots reliés dans les deux sens et démontre l'absence de cycle entre les groupes. Cette analyse est indépendante des preuves arithmétiques.

## Tester

~~~sh
make test
make verification
make sanitizers
~~~

La première commande teste les modules C. La deuxième ajoute Lean et les essais de bout en bout. La troisième recompile avec AddressSanitizer et UndefinedBehaviorSanitizer.

## Architecture

![Composants et dépendances du compilateur](docs/architecture.svg)

- [Architecture UML et guide de modification](docs/architecture.md)
- [Grammaire, limites et diagnostics](docs/grammaire.md)
- [Condensation du graphe lexical](docs/miroir.md)
- [Données et licence de VESUM](docs/vesum.md)
- [Vérifications et conditions de déploiement](docs/validation.md)
- [Dépendances et licences tierces](docs/dependances.md)

## Licence

Le code et la documentation d'origine sont sous [licence Apache-2.0](LICENSE).
Consulter les [mentions d'attribution](NOTICE) et les [conditions des tiers](docs/dependances.md).
La licence du code ne confère aucun droit supplémentaire sur les données VESUM.
Pour un usage commercial du compilateur avec ces données, obtenir les droits correspondants auprès des titulaires.

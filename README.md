<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська мова](README.uk.md) | [La langue française](README.md) | [English language](README.en.md)

# uklean

Une même idée mathématique peut s’exprimer de plusieurs façons. Le projet uklean s’intéresse à la manière dont le sens d’un énoncé ukrainien se retrouve dans ses traductions française et anglaise.

Les premiers exemples portent sur les entiers naturels. Ils combinent l’addition, six relations de comparaison et des implications.

Le mode [ancrage](docs/ancrage.md) vérifie des inclusions de classes dans les trois langues. Il refuse un sens ambigu avant de soumettre le raisonnement à Lean.

## Démonstrations

### 1. [L’arithmétique du soir](https://rawcdn.githack.com/dmytroshytyi/uklean/f1f30864b50a48cfa4dc09fae657ac5805436532/demo/ArithmetiqueDuSoir.html)

1. uklean prend en charge la partie arithmétique.
2. La preuve par récurrence et l’interprétation formelle du dernier vers ont été ajoutées à la main pour cette démonstration.

### 2. [Démonstration interactive](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#libre)

[Groupes et actions](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#groupes) | [Objets sur un support](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#support) | [Volume d’eau](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#volume)

Modifiez les nombres, le verbe ou le lieu. Le calcul détaille ce qui est compté. Une réponse proposée est vérifiée séparément.

[Appliquer une règle à un nouveau sujet](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#inference). La même personne doit satisfaire toutes les conditions. La page indique les propositions utilisées pour chaque réponse.

Essayez « Якщо хтось уважний, то він читає. Олег уважний. Чи читає Олег? ». Remplacez le prénom de la question pour observer ce qui reste inconnu. [Mesures et limites de la lecture](docs/mesurer.md).

[Déduire une réponse](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#discours) à partir des conditions de votre texte. Effacez « Марія читає книжку. » et la réponse devient indéterminée. [Suivre un déplacement](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#trajet) pour distinguer le départ, l’arrivée et le total du groupe.

[Déduire une règle](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#synthese) à partir des exemples. Quand [deux règles](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#ambiguite) prédisent des résultats différents, Lean vérifie les deux. Une [quantité non précisée](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#contraintes) reste une variable.

[Relier des grandeurs](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#dependances), [convertir des unités inventées](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#conversions) ou [attribuer des points](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#points). Vous pouvez déplacer la question, renommer les objets et modifier leurs relations dans le même texte.

[Définir un paquet](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#paquet). Les champs, leur taille et les règles viennent du texte. Dans l’exemple, remplacez le compteur 9 par 1 pour déclencher un rejet.

[Décrire des transitions](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#automate). Modifiez les états et les événements dans le texte. Lean vérifie chaque étape du parcours.

[Construire le modèle IPv4](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#ipv4) dans le même champ. La demande « побудувати математичну модель інтернет протоколу версії чотири » produit un [programme Lean 4](lean/IPv4.lean) qui vérifie un datagramme et simule un saut. Le TTL passe de 64 à 63. Pour changer la valeur initiale, essayer « Змоделюй IPv4 з TTL 10 ».

[Fragmenter et réassembler](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#mtu) le paquet de 115 octets. Une MTU de 68 donne deux fragments. Le [modèle](docs/atelier.md#construire-un-modèle-de-protocole) contrôle les options et les données reconstituées.

[Essayer une équation](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#algebre), [une remise](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#remise) ou [des fractions](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#fractions). Pour `3(x + 4) = 42`, le lecteur obtient `x = 10`. Lean remplace x par 10 et vérifie l’égalité. Essayer ensuite 54 à la place de 42.

Sans formules préparées, les [6 301 exercices de Kmit Math 5](docs/kmit.md) donnent les valeurs de référence après correction. Ces variantes générées couvrent 35 compétences de cinquième année.

[Ouvrir le cahier de problèmes](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#cahier/1). Chacun des [1 319 exercices possède une formule préparée](docs/cahier.md). Dans le premier exercice, remplacer 16 œufs par 21 fait passer la recette de 18 à 28. Les nombres, la formule et les hypothèses complémentaires sont modifiables.

Coller un énoncé du cahier dans « Texte libre ». Pour chacun des 1 319 problèmes, la page présente le calcul ou explique pourquoi la réponse n’est pas unique. Quand elle utilise une formule préparée, elle affiche le numéro du problème. [Essayer les règles seules](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#regles).

Dans l’exercice 513, la longueur du tour manque. Saisir 0,4 km donne 192 ml. [Les 22 cas revus](docs/cahier.md#coller-une-question) distinguent les données absentes, les contradictions et les hypothèses du corrigé.

Dans « Texte libre », saisir ou coller un texte ukrainien. Le code Lean 4 apparaît après une courte pause. Le navigateur analyse le texte sans modèle de langue. La prose ordinaire se lit sans traduction.

Saisir une question ou choisir « Géométrie ».

> Скільки кутів в прямокутній квартирі?

Lean énumère les paires d’extrémités des deux axes du rectangle et renvoie **4**. Le modèle exclut les cloisons. Si la forme du logement manque, l’atelier demande de la préciser.

Essayer de changer uniquement la question.

> Було 4 книги. Додали ще 3 книги. Скільки книг додали?

La question porte sur les livres ajoutés. La réponse vaut `3`. Avec « Скільки книг стало? », la question porte sur le total. Lean calcule `4 + 3` et renvoie `7`. L’atelier accepte aussi des problèmes d’âge, d’achat, de remise et de proportion.

Essayer deux changements de prix successifs.

> Ціна 100 грн. Її підвищили на 20%, потім знизили на 20%. Яка тепер ціна?

La hausse porte le prix à 120 hryvnias. La remise s’applique à ces 120 hryvnias. Lean renvoie **96**.

[Compter les cris des canetons](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#repetitions). Vingt-trois canetons poussent deux cris chacun. Lean vérifie `23 * 2 = 46`. Si l’énoncé précise « загалом 2 рази », les deux cris concernent tout le groupe.

[Relier plusieurs faits](https://rawcdn.githack.com/dmytroshytyi/uklean/efc656f39dc75322fb278ff564b86e7bb0aff158/demo/Atelier.html#reseau) permet de retrouver une quantité en remontant une chaîne de comparaisons. Le lecteur suit aussi les transferts entre personnes et vérifie les équations par substitution.

Sans les formules du cahier, [le lecteur autonome](docs/corpus.md) retrouve 532 résultats de référence sur 1 319, contre 421 auparavant. Il produit aussi une autre valeur justifiée et deux formules avec une inconnue. Les 784 autres énoncés restent sans solution dans ce mode.

> Кіт спить. Я читаю книжку.

VESUM propose les lemmes des mots. Lean vérifie que le texte se recompose exactement et affiche `description`. Ajoutez « Чи читаю я книжку? » pour interroger ces déclarations. Le décompte des cinq mots reste accessible avec « Mots et lemmes seuls ».

Choisir « Mots et lemmes seuls » pour lire un passage sans calcul. Exécuter ce module dans Lean Playground transmet tout le texte au service. Pour un texte confidentiel, utiliser `make atelier`.

Pour essayer un calcul, choisir « Le vent des étoiles ».

> Третя зірка зберегла двадцять п’ять мрій, а ранковий вітер приніс ще шість. Скільки мрій?

Le compilateur produit `#eval (25 + 6 : Nat)`. Lean 4 renvoie `31`. Remplacer « приніс ще » par « забрав » puis choisir « Produire le code Lean 4 ». Le calcul devient `25 - 6` et le résultat vaut `19`.

Dans le menu « Macha et Vassyl », la question « У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього? » donne `8`. Une question sur les seules pommes de Vassyl donne `5`.

Choisir « Exécuter dans Lean Playground » puis ouvrir « All Messages ». La commande `make atelier` permet une exécution locale. Lean vérifie le calcul. Comparer la formule avec l’énoncé, surtout en présence de traductions automatiques. Si une donnée manque, préciser le récit ou saisir une expression à la main.

## Calculatrice

[Ouvrir la calculatrice](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html#calculatrice).
L'événement `1+1` fait passer l'automate de l'état nommé `0` à l'affichage du résultat `2`.
Remplacer `1+1` par `7+5` affiche `12`. Le [guide](docs/politiques.md#exécuter-un-protocole-de-calculatrice)
décrit la preuve Lean et l'extraction C17.

## Politiques et documentation vérifiées

[Comparer deux règles IPv4 en ukrainien](docs/politiques.md), préciser une borne ambiguë ou produire un filtre C17. Lean vérifie le premier écart entre les règles. Le [guide](docs/politiques.md#extraire-et-contrôler-un-filtre-c17) précise la portée de la preuve et le contrôle du fichier C. Les automates et un fragment de l’arithmétique de Lean se lisent aussi en ukrainien, en français et en anglais.

## Architecture

L’énoncé ukrainien définit la règle à démontrer. Le compilateur C17 s’appuie sur VESUM pour analyser les mots et sur une grammaire contrôlée pour interpréter la phrase. Il recherche ensuite un témoin, c’est-à-dire un exemple de valeurs qui satisfont toutes les hypothèses.

Le français et l’anglais servent à la triangulation. Lean 4 vérifie séparément les hypothèses et la conclusion de chaque traduction par rapport à l’original, soit quatre équivalences. Il démontre ensuite la règle ukrainienne.

Le compilateur écrit le module vérifié sur la sortie standard. Un mot hors du domaine, une ambiguïté persistante, un désaccord ou l’absence de témoin interrompt la compilation.

![Ukrainien de référence et triangulation en français et en anglais](docs/architecture.svg)

## Premier essai

Sous Linux x86_64, prévoir Git, GNU Make 4.3+, Python 3, un compilateur C17, la locale C.UTF-8, les en-têtes OpenSSL 3 (libssl-dev sous Debian), curl, sha256sum, bzip2, tar et zstd. Le script installe Lean 4.37.1 dans le projet et contrôle son empreinte. Prévoir 6 Go disponibles pour la construction et les dépendances.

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

Si la bonne version de Lean est déjà dans le chemin de recherche, les étapes d'installation et de configuration du chemin sont facultatives. Pour un dépôt déjà cloné, reprendre à la commande `git submodule update`. Elle limite l’historique téléchargé et conserve les versions enregistrées dans le projet. Si la connexion est interrompue, relancer cette même commande.

## Lire un exemple

L'entrée contient trois lignes dans l'ordre ukrainien, français, anglais. Chaque phrase se termine par un point. Le fichier peut commencer par l'en-tête fourni dans les exemples.

~~~text
Число x плюс число 1 більше від числа x.
Le nombre x plus le nombre 1 est supérieur au nombre x.
The number x is less than the number 1 plus the number x.
~~~

Les deux premières phrases donnent « x + 1 > x ». La troisième donne « x < 1 + x ». Le comparateur autorise l'inversion des arguments avec inversion de la relation, ainsi que l'échange des termes d'une somme. Lean vérifie ensuite l'équivalence et le théorème pour toute valeur naturelle de x.

Remplacer 1 par 2 dans la seule phrase française conserve une proposition vraie. Cette modification change pourtant le calcul demandé. uklean la refuse avant d'appeler Lean. Si les deux traductions remplacent 1 par 2, le refus reste le même. Les traductions ne peuvent pas modifier la référence.

## Utiliser le dictionnaire

Depuis la racine du dépôt, uklean lit l'export `build/dict_corp_vis.txt` et les tables sémantiques du sous-module `tiers/dict_uk`. L'option `--vesum` change uniquement le chemin de l'export. Le compilateur vérifie le contenu intégral de l'export, puis exige une seule analyse compatible par mot lexical ukrainien. Un fichier absent ou modifié produit le code 5 et une sortie vide.

La grammaire fixe les constructions admises. VESUM fournit les analyses morphologiques. Les règles mathématiques donnent leur sens aux expressions.

~~~sh
build/uklean --vesum build/dict_corp_vis.txt < exemples/egalite.txt > build/Egalite.lean
make test-vesum
~~~

## Mesurer le rôle de chaque hypothèse

~~~sh
build/uklean --sonder < exemples/transitivite.txt > build/Sondes.lean
~~~

Le compilateur retire une hypothèse à la fois. Dans la règle de transitivité,
retirer `x < y` laisse `y < z`. Avec `x = 1`, `y = 0` et `z = 1`, cette
hypothèse reste vraie et la conclusion `x < z` est fausse. Lean vérifie
ce témoin dans `indispensable_1`.

Si la recherche bornée ne trouve aucun témoin, Lean doit démontrer la
conclusion à partir des hypothèses restantes pour tous les entiers naturels.
La preuve porte alors le nom `redondante_1` pour la première hypothèse.
Si la preuve échoue, la commande ne publie rien. Sans hypothèse, le
module conserve le contrôle de la négation de la conclusion.

## Examiner un cycle lexical

~~~sh
build/uklean miroir < exemples/cycle.tsv > build/Miroir.lean
~~~

Pour chaque triplet accepté, le module contient déjà le graphe des lemmes ukrainiens. La commande `miroir` lit des relations déjà identifiées et fonctionne sans dictionnaire. Elle conserve les noms et les relations, regroupe les mots reliés dans les deux sens et démontre l'absence de cycle entre les groupes. Cette analyse est indépendante des preuves arithmétiques.

## Tester

~~~sh
make test
make verification
make sanitizers
~~~

La première commande teste les modules C. La deuxième ajoute Lean et les essais de bout en bout. La troisième recompile avec AddressSanitizer et UndefinedBehaviorSanitizer.

Deux tests complémentaires sont disponibles. La commande `make test-tagtext` confronte les analyses ukrainiennes à celles de TagText. La commande `make test-comparaisons` vérifie les six relations sur les valeurs 0, 1 et 2. Ces tests utilisent Python 3 et le premier exige aussi Java 21.

## Guides techniques

- [Parcours d'une phrase et limites de la preuve](docs/conformite.md)
- [Architecture UML et guide de modification](docs/architecture.md)
- [Règles sémantiques et preuves de comptage](docs/semantique.md)
- [Reproduire la démonstration depuis une installation minimale](docs/demonstration.md)
- [Lancer l’atelier interactif](docs/atelier.md)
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

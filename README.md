<!-- Author : Dmytro Shytyi , date 20:12:2026 -->

[Українська мова](README.uk.md) | [La langue française](README.md) | [English language](README.en.md)

# uklean

Le compilateur C17 lit un texte ukrainien. Il utilise VESUM pour identifier les mots et construit un modèle à partir des relations reconnues. Lean 4 vérifie les propriétés formulées dans ce modèle.

Auteur — Dmytro Shytyi

[Inscription et accès au projet](docs/inscription.md) | [Installer le binaire Linux x86-64](docs/distribution.md)

Le portail exige une adresse GitHub confirmée, une connexion LinkedIn et un numéro vérifié par Telegram.
La déclaration signée ouvre automatiquement le clonage en lecture seule et les téléchargements.
La restriction générale prendra effet après le passage des sources en privé.

Pour démarrer l’atelier avec systemd, fournir le fichier téléchargé à
`sudo bash install-service.sh ./uklean-linux-x86_64`.
Le [guide du service](docs/distribution.md#service-linux) décrit le contrôle
de l’empreinte, les 2 Gio de cache privé et la désinstallation.

## L’arithmétique du soir

[![Une fenêtre s’allume, puis trois de plus, puis cinq, puis sept… Les cent fenêtres restent allumées. Le regard en retient une seule.](demo/ArithmetiqueDuSoir.svg#fr)](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#fr)

[Lire le poème strophe par strophe et consulter les preuves Lean 4](https://raw.githack.com/dmytroshytyi/uklean/main/demo/ArithmetiqueDuSoir.html#fr)

Le trait doré indique les vers qui correspondent au code Lean 4 affiché sous la scène. Dans `Recit.lean`, uklean reconstitue le décompte à partir de neuf vers. Dans `Contexte.lean`, les images du soir et de la lumière sont annotées à la main.

## [Ouvrir l’atelier](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Atelier.html)

Saisir son propre texte. L’atelier démarre avec un champ vide. Aucune réponse enregistrée ne complète l’analyse. Quand le sens reste incertain, examiner les mots, les relations et les hypothèses avant de valider la lecture.

La saisie est libre. Les raisonnements disponibles dépendent des règles implémentées. Une restitution du texte conserve ses mots et ne prouve aucune affirmation sur le monde.

[Analyse trilingue](docs/ancrage.md) | [Protocoles et politiques](docs/politiques.md) | [Mesure de couverture](docs/corpus.md)

Pour [définir ses propres relations](docs/relations.md), commencer par
`Відношення.`. Une règle peut relier plusieurs faits et prendre un verbe
inconnu comme variable. Le moteur suit aussi les chaînes de relations,
sans consulter VESUM pour ce bloc. Si un but reste ouvert, il peut
[proposer une règle à partir des exemples](docs/relations.md#construire-une-règle-qui-manque-pour-atteindre-un-but)
et en démontrer les conséquences sous hypothèse.
[Quatre exemples](docs/exploration.md) montrent comment chercher un fait
manquant, départager deux hypothèses, généraliser plusieurs conditions et
transférer une règle entre domaines. Les règles peuvent aussi être exportées
et réutilisées dans une autre tâche.
Le [raisonnement combiné](docs/raisonnement.md) essaie plusieurs hypothèses
ensemble, explique les étapes et vérifie l’effet du retrait d’une phrase.

[Décisions à examiner](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#guidage) | [Examen des 786 cas](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html) | [Calculs composés et modèle UML](docs/composition.md) | [Quantités et preuves de calcul](docs/bilans.md)

Sur les 1 319 exercices, le lecteur retrouve 1 271 références de manière
autonome, y compris les [deux problèmes de ferme](docs/proposition-ferme.md). Avec 26 décisions explicites,
le [test guidé](docs/corpus.md#rejouer-les-décisions-documentées)
en retrouve 1 297. Le [profil scolaire facultatif](docs/corpus.md#activer-les-conventions-scolaires)
retrouve 1 303 références avec 32 hypothèses explicites, dont
[six reformulations](docs/bilans.md#conserver-deux-calculs).
Les [16 écarts restants](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#restant)
peuvent être examinés sans formule annotée. Le [rejeu conditionnel](docs/corpus.md#rejouer-les-textes-initiaux-sans-formule-annotée)
atteint 1 319 accords numériques en ajoutant deux données du corrigé
et en changeant une prémisse dans 14 calculs. Exécuter `make test-examen`.
Le résultat autonome reste de 1 271 sur les textes initiaux.
[`make test-scolaire`](docs/corpus.md#vérifier-les-16-écarts) vérifie la provenance
des 1 319 résultats. Le [parcours guidé](docs/corpus.md#contrôler-les-1-319-parcours)
reste disponible pour tester les décisions manuelles.

Sur une [édition distincte de 1 319 exercices](docs/corpus.md#comparer-les-deux-éditions),
le lecteur autonome retrouve les 1 319 références numériques. Cette édition
conserve 1 271 textes et [adapte 48 énoncés](https://raw.githack.com/dmytroshytyi/uklean/main/demo/Diagnostic.html#revision)
à partir des solutions publiées. La commande `make test-revisions` vérifie
ce second lot.

## Architecture

[Choisir un contrôle et essayer la calculatrice](docs/verification.md) | [Graphe UML des contrôles](docs/verification.svg)

L’énoncé ukrainien définit la règle à démontrer. Le compilateur C17 s’appuie sur VESUM pour analyser les mots et sur une grammaire contrôlée pour interpréter la phrase. Il recherche ensuite un témoin, c’est-à-dire un exemple de valeurs qui satisfont toutes les hypothèses.

Le français et l’anglais servent à la triangulation. Lean 4 vérifie séparément les hypothèses et la conclusion de chaque traduction par rapport à l’original, soit quatre équivalences. Il démontre ensuite la règle ukrainienne.

Le compilateur écrit le module vérifié sur la sortie standard. Un mot hors du domaine, une ambiguïté persistante, un désaccord ou l’absence de témoin interrompt la compilation.

![Ukrainien de référence et triangulation en français et en anglais](docs/architecture.svg)

Pour [une suite de dons](docs/semantique.md#vérifier-le-sens-du-don),
Lean relit le texte ukrainien avec les formes VESUM. Il compare chaque don
au certificat C17 et vérifie tous les soldes. Si Олена possède 12 pommes,
en reçoit 5 puis en donne 3, son stock passe de 12 à 17 puis à 14.
[Reproduire le refus de la réponse 20](docs/semantique.md#essai-avec-deux-dons).

Pour [contrôler un module reçu](docs/semantique.md#contrôler-un-module-reçu),
utiliser `build/uklean don verifier certificat.lean < question.txt`.
Le programme vérifie uniquement la copie reconstruite localement.

## Premier essai

Sous Linux x86_64, prévoir Git, GNU Make 4.3+, Python 3, un compilateur C17, la locale C.UTF-8, les en-têtes OpenSSL 3 (libssl-dev sous Debian), curl, sha256sum, bzip2, tar et zstd. Le script installe Lean 4.37.1 dans le projet et contrôle son empreinte. Prévoir 6 Go disponibles pour la construction et les dépendances.

La compilation des phrases exige [VESUM 6.8.6](docs/vesum.md). Ses données sont soumises à la licence CC BY-NC-SA 4.0. Vérifier les droits nécessaires avant tout usage commercial.

Une fois le dépôt cloné, enregistrer le texte ukrainien en UTF-8 dans `entree.txt` à sa racine.

~~~sh
git clone https://github.com/dmytroshytyi/uklean.git
cd uklean
git submodule update --init --recursive --single-branch --depth=1 --jobs=4
sh scripts/lean.sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
make vesum
make
build/uklean analyser < entree.txt > build/Analyse.lean && lean build/Analyse.lean
build/uklean semantique --auto < entree.txt > build/Resultat.lean && lean build/Resultat.lean
~~~

La commande `analyser` conserve le texte, relève les lectures lexicales et examine les faits cités. Dans l’atelier, choisir « Analyser le texte ukrainien ». Pour demander un calcul ou un modèle, utiliser `semantique --auto`. L’option `--sonder` du mode trilingue contrôle les hypothèses une à une. La commande `miroir` examine les cycles d’un graphe lexical.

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

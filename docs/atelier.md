<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Atelier interactif

L’atelier montre comment une saisie devient un programme Lean 4 puis un résultat.
On peut modifier les exemples, écrire un nouveau récit de comptage ou comparer
deux traductions. L’ukrainien reste la langue de référence.

## Poser une question

Dans la liste des exemples, choisir « Calcul direct » ou « Texte libre guidé ».
Saisir une seule des questions du tableau. Cliquer sur « Produire le code Lean 4 ».
Les nombres et les opérations peuvent changer.

| Texte ukrainien | Commande générée | Résultat dans Lean |
| --- | --- | --- |
| Скільки буде 1 + 1 . | `#eval (1 + 1 : Nat)` | 2 |
| Скільки буде один плюс один? | `#eval (1 + 1 : Nat)` | 2 |
| До двох додай три. | `#eval (2 + 3 : Nat)` | 5 |
| Відніми два від семи. | `#eval (7 - 2 : Int)` | 5 |
| Чому дорівнює сума двох і трьох? | `#eval (2 + 3 : Nat)` | 5 |
| Обчисли (12 − 5) × 3. | `#eval ((12 - 5) * 3 : Int)` | 21 |
| Два плюс два дорівнює чотирьом. | `#eval (2 + 2 : Nat)` | 4 |

La première ligne de calcul au-dessus du code reprend la valeur proposée par
uklean. Cliquer sur « Exécuter dans Lean Playground » pour vérifier la preuve
et retrouver la valeur dans « All Messages ». Le bouton local affiche la sortie
de Lean directement dans la page. Pour essayer un refus, remplacer le résultat
de la dernière phrase par « трьом ». Le compilateur signale que l’égalité est fausse.

## Résoudre un problème en plusieurs phrases

Saisir le paragraphe suivant en une fois. Les retours à la ligne sont facultatifs.

> У мене було 2 яблука. Мені дали ще 3 яблука. Я з’їв одне яблуко. Скільки яблук у мене тепер?

| Phrase | Définition ou commande produite |
| --- | --- |
| У мене було 2 яблука. | `def phrase_1 : Int := 2` |
| Мені дали ще 3 яблука. | `def phrase_2 := phrase_1 + 3` |
| Я з’їв одне яблуко. | `def phrase_3 := phrase_2 - 1` |
| Скільки яблук у мене тепер? | `#eval (2 + 3 - 1 : Int)` |

Lean vérifie que le retrait est possible à la troisième phrase et donne 4.
Pour faire varier la situation, essayer également « На столі лежало 12 книжок.
Зі столу взяли 1 книжку. Скільки залишилося? ». Le résultat est 11.

Une situation suit soit les pommes ou les livres d’une personne, soit ceux
qui se trouvent sur une table. Chaque phrase indique une action. Le nom
peut être omis quand l’objet a déjà été donné. Un changement d’objet ou un
retrait supérieur au stock interrompt le calcul. Pour obtenir un contrôle
indépendant, remplacer les traductions proposées par ses propres phrases.
Les suggestions reproduisent la lecture du compilateur et peuvent donc
reproduire ses erreurs.

## Utiliser le terminal

Après la préparation de Lean et de VESUM, exécuter les commandes suivantes.

~~~sh
make
printf '%s\n' 'Скільки буде, якщо до двох додати три?' | build/uklean semantique --auto > build/Question.lean
lean build/Question.lean
build/uklean semantique < exemples/recits/pommes.txt > build/Pommes.lean
lean build/Pommes.lean
~~~

La première commande de compilation prépare les deux traductions à partir
de l’ukrainien. La seconde lit les trois blocs fournis. Le compilateur local
lance Lean avant de publier le module sur la sortie standard. La valeur de
`#eval` apparaît déjà sur la sortie d’erreur lors de cette vérification.

## Décrire une progression

1. Choisir « Texte libre guidé ». Saisir les cinq phrases suivantes.
2. Ouvrir « Vérifier le français et l’anglais ». Les traductions proposées sont modifiables. Une correction manuelle désactive les suggestions.
3. Choisir « Produire le code Lean 4 ». Lire la source ou la télécharger. Le bouton `#eval` affiche les deux dernières commandes du module.
4. Choisir « Exécuter dans Lean Playground ». Attendre la fin de la vérification, puis ouvrir « All Messages » dans le volet de droite. Si le navigateur limite les cadres intégrés, utiliser le lien qui ouvre l’éditeur dans un nouvel onglet.

~~~text
Кількість книг 6.
Ще 8.
Ще 10.
Кількість кроків 5.
Разом 50.
~~~

Les trois premiers lots donnent un pas de deux. Les deux derniers lots valent
12 et 14. Lean retrouve 50 livres au total et 50 au dernier décompte. Remplacer
50 par 51 dans le récit fait échouer la preuve du total. Corriger la valeur puis
générer un nouveau module avant de lire les résultats.

Dans « L’arithmétique du soir », la première valeur est 100 et la seconde vaut 1.
Le programme évalue la quantité puis le décompte. L’indice zéro sert d’exemple
pour cette exécution. Le théorème `resultat` vaut pour tout indice de fenêtre
admissible. Les cinq exemples contiennent une sortie antérieure clairement
signalée. Elle est affichée uniquement si l’empreinte du code complet correspond
à celle d’un module réellement exécuté par Lean 4.37.1 lors de la construction.

## Où les étapes sont-elles exécutées ?

| Étape | Page publique | Serveur local |
| --- | --- | --- |
| Analyse | Compilateur C17 traduit en WebAssembly. Les formes du lexique embarqué sont vérifiées avec VESUM avant la construction. | Compilateur C17 et export complet de VESUM 6.8.6 à chaque requête |
| Génération | Le navigateur produit une source à vérifier. | uklean vérifie les théorèmes avant de rendre le code. |
| Exécution | Le bouton envoie le code généré à [Lean Playground](https://live.lean-lang.org/) pour Lean 4.37.1. Le service affiche ses propres diagnostics. | Le serveur reconstruit le module et exécute Lean 4.37.1 sur la machine. |

La page publique prépare le code sans connexion à Lean Playground. Le bouton
d’exécution demande l’ouverture du service externe avec le code dans l’URL.
Les phrases saisies restent dans la page. Les nombres et les identifiants
des concepts figurent dans le code communiqué. Pour un travail confidentiel,
utiliser la version locale. Une génération réussie dans le navigateur ne
garantit pas le succès de la preuve. Toujours lire les diagnostics de Lean.

Les [règles de calcul et de comptage](semantique.md) définissent la grammaire admise.
Les traductions automatiques aident à saisir un exemple. Pour tester
l’indépendance des contrôles, saisir ses propres traductions. Une différence
d’objet, d’action ou de quantité bloque la production du module.

## Lancer le serveur local

Suivre la [préparation sous Ubuntu 24.04](demonstration.md) jusqu’à
`make vesum` inclus. Depuis le dépôt, lancer la commande suivante.

~~~sh
make atelier
~~~

Ouvrir [l’atelier local](http://127.0.0.1:8765/) puis choisir « Exécuter en local ».
Le serveur écoute sur la boucle locale et traite une requête à la fois.
Il accepte du texte et reconstruit le code avant chaque exécution. Aucun
éditeur de code arbitraire n’est exposé. Arrêter le serveur avec Ctrl+C.

## Tester ou reconstruire la version web

Avec Node.js 20 ou plus récent et Python 3, exécuter `make test-atelier`
depuis la racine, une fois le serveur arrêté. Le test vérifie les deux
moteurs et confronte les réponses du serveur à une nouvelle exécution du
code affiché. Il contrôle aussi le rejet d’un désaccord ou d’un total faux.

Pour publier une nouvelle version après modification des règles ou du code C,
lancer `make atelier-web`. Cette cible télécharge WASI SDK 35.0 pour Linux
x86_64 dans le dossier de construction si nécessaire, vérifie l’archive,
contrôle les analyses dans VESUM, puis compile le module WebAssembly. Elle
compare les sources produites pour les cinq exemples au résultat natif,
réexécute les évaluations et met à jour [Atelier.html](../demo/Atelier.html).

Le module embarque les contraintes déclarées par le projet. Les conditions
de [VESUM](vesum.md) et les [mentions des bibliothèques liées](../demo/wasm/LICENCES.txt)
sont fournies avec les sources.

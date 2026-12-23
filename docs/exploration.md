<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Explorer une question ouverte

uklean | Auteur — Dmytro Shytyi

Coller chaque bloc séparément dans l’atelier, ou enregistrer un bloc dans
une entrée du terminal et lancer la commande suivante.

    build/uklean analyser < entree.txt > Probleme.lean

Le statut initial reste « ouvert » jusqu’à ce que le texte suffise à décider.
Le moteur examine les règles seules, puis les faits manquants et [les groupes](raisonnement.md). Il rejette tout conflit nouveau,
même indirect. Chaque théorème nommé *siHypothese* précise ce qu’il faut
admettre pour obtenir la réponse. Les essais ne se confirment pas entre eux.

## Chercher le fait qui manque

~~~text
Відношення.
R1 бачить R2.
Якщо $x бачить $y і $y активний, то $x готовий.
Якщо $x готовий, то $x працює.
Чи R1 працює?
~~~

En remontant les deux règles, le moteur identifie R2. La ligne
« -- Lacune 4 2 affirmé R2 активний. » indique la question 4, la règle
2 et la réponse conditionnelle. Ajouter ce fait suffit. Une autre solution
est de confirmer directement que R1 est prêt. Aucune des deux observations
n’est obligatoire. Le moteur mémorise les sous-buts rencontrés au fil des règles. Il
écarte les variables non résolues et les faits déjà décidés. Une question
peut servir de sous-but, sans jamais être proposée comme un fait manquant.

## Départager deux règles

~~~text
Відношення.
A p B. A q B. C p D. C q D.
E s F. Не E q F. G s H. Не G q H.
U p V. U s V. J p K. J s K.
Чи U q V?
~~~

Les deux premières paires suggèrent que p entraîne q. Les deux suivantes
suggèrent que s entraîne la négation de q. Les deux règles s’appliqueraient
à U et V. L’atelier demande « Чи J q K? ». Répondre oui ajoute le fait
« J q K. » et élimine la seconde hypothèse. Répondre non ajoute
« Не J q K. » et élimine la première. La règle restante exige encore un
accord explicite. Pour chaque paire de règles visant la même question,
le moteur cherche un témoin hors des questions, parmi les conséquences
nouvelles. Il préfère deux signes opposés, puis le motif le plus court.
Il distingue une absence de prédiction d’une prédiction négative. Sans
témoin disponible dans ces modèles, il ne pose aucune question supplémentaire.

## Généraliser plusieurs arguments et conditions

~~~text
Відношення.
A замовляє X у B. B купує_в C. C відвантажує_із D. A очікує X із D.
E замовляє Y у F. F купує_в G. G відвантажує_із H. E очікує Y із H.
I замовляє Z у J. J купує_в K. K відвантажує_із L.
Чи I очікує Z із L?
~~~

Les couples (A, E), (X, Y) et (D, H) deviennent trois variables. Le
moteur rapproche les faits intermédiaires et propose la règle suivante.

    Якщо $v1 замовляє $v2 у $v4 і $v4 купує_в $v5 і $v5 відвантажує_із $v3, то $v1 очікує $v2 із $v3.

Une paire de mots égaux reste constante. Chaque paire ordonnée de mots
différents conserve sa variable dans toute la règle. La recherche étendue
fixe le prédicat au deuxième mot, écarte les prémisses de même prédicat que
la conclusion et relie une à huit prémisses par des variables communes.
Elle complète la recherche binaire directe. Les signes peuvent être négatifs.
Deux conclusions explicites distinctes et non contestées doivent être
attestées par les faits explicites. Une déduction ne vaut pas un exemple.

## Transférer une règle entre domaines

~~~text
Відношення.
Якщо $x підключено_до $y і $y під_тиском, то $x отримує_воду.
Аналогія вода підключено_до електрика приєднано_до.
Аналогія вода під_тиском електрика під_напругою.
Аналогія вода отримує_воду електрика отримує_струм.
Лампа приєднано_до Джерело. Джерело під_напругою.
Чи Лампа отримує_струм?
~~~

La déclaration comporte cinq mots dans l’ordre suivant. Le mot Аналогія
précède le domaine source, son prédicat, le domaine cible et son prédicat.
Le moteur transpose la règle 1 de l’eau à l’électricité. Chaque prédicat
doit disposer d’une correspondance explicite, univoque et non contestée
pour ce couple orienté de domaines. Les autres mots, les signes et l’ordre
des arguments restent identiques. Les noms de domaines identifient la table
de correspondance. Ils ne cloisonnent pas les faits du texte. La règle
proposée décrit ici un modèle simplifié, sans garantir une loi physique.

## Réutiliser les règles dans une autre tâche

Dans l’atelier, accepter la règle souhaitée, puis enregistrer les règles.
Analyser un autre bloc de relations, importer le fichier, relire les
règles proposées et les ajouter au texte. En ligne de commande, enregistrer
le premier bloc de ce guide dans reseau.txt, puis exécuter

    build/uklean analyser --exporter-regles < reseau.txt > regles.txt
    echo 'Відношення. A бачить B. B активний. Чи A працює?' |
      build/uklean analyser --bibliotheque regles.txt > Suite.lean

La seconde réponse est « affirmé ». Le fichier contient uniquement un
préambule et les règles inscrites dans le texte. Les faits, les questions,
les correspondances et les propositions non retenues restent dans la tâche
initiale. L’import refuse les fichiers contenant d’autres déclarations.
Le module Lean contient le texte complet après insertion. Une règle importée
est une hypothèse explicite de la nouvelle tâche.

## Contrôles et limites

Le noyau Lean vérifie les déductions, y compris les preuves conditionnelles.
Le calcul exécuté par Lean contrôle la saturation, les exemples, les
correspondances et les prédictions des témoins. Le fichier HTML autonome
génère le code sans exécuter le noyau. Le terminal vérifie avant publication.

La recherche est déterministe et incomplète. Elle vise les questions
sans variable, dans la limite de huit propositions individuelles, de 2 048 essais
de modèles, de trois millions d’étapes de parcours et de douze millions de
tentatives de jointure entre modèles. Un avertissement signale une
interruption sur budget. Les [bornes de lecture et de déduction](relations.md)
s’appliquent aussi. Les correspondances, puis les schémas binaires,
les généralisations, les transferts de règles apprises, les lacunes et les combinaisons se partagent le budget.
Voir le [diagramme UML](relations.puml) et lancer la cible make test-relations.

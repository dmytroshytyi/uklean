<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Évaluation de Kmit Math 5

uklean | Auteur — Dmytro Shytyi

Le champ « Texte libre » retrouve les **6 301 valeurs de référence** des
35 compétences. Lean 4.37.1 a vérifié puis exécuté chaque module. Les
énoncés et leurs réponses restent en dehors de la page distribuée.

## Portée de la mesure

Les exercices ukrainiens de cinquième année proviennent de générateurs.
Des variantes partagent donc leur construction grammaticale. Le résultat
indique la couverture de ce jeu. Sur le [jeu GSM8K ukrainien](corpus.md),
plus varié, le lecteur est mesuré séparément sur 1 319 énoncés.
Aucun énoncé complet n’est identique entre les deux fichiers.

| Étape | Développement | Contrôle | Total |
| --- | ---: | ---: | ---: |
| [Version initiale](https://github.com/dmytroshytyi/uklean/commit/dde82b3c4c67081059953da0bc7c7bc6b4e937c3) | 925 | 237 | 1 162 |
| Premier passage des nouvelles règles | 5 020 | 1 280 | 6 300 |
| Après correction du retrait inconnu | 5 020 | 1 281 | 6 301 |

La version initiale donnait aussi 27 valeurs erronées, 3 929 refus et
1 183 analyses de texte. Les 27 erreurs concernaient des pourcentages.
Par exemple, quand une remise de 20 % vaut 16, le prix initial est
`16 * 100 / 20 = 80`. Après la remise, le prix est `80 - 16 = 64`.

Le jeu publié contient un seul fichier. Pour le diagnostic, le script prend
le reste de l’empreinte SHA-256 de chaque identifiant divisée par cinq.
Le reste zéro désigne le lot de contrôle. Les 35 compétences sont présentes
dans les deux lots. Un aperçu des thèmes avant la répartition comprenait
six exemples du lot de contrôle. Les règles ont ensuite été développées
à partir du premier lot.

Le premier contrôle a laissé une seule question sans réponse. À la ligne
3 400, deux états du stock sont connus. Il y avait 827 livres, il en reste
149. La question porte sur le retrait. Le lecteur rapproche les formes
« взяли » et « узяли » et calcule `827 - 149 = 678`. Il vérifie que la même
action et la même unité sont demandées. Après cet examen, le dernier
passage constitue un test de régression.

## Résultats par famille

| Famille | Énoncés | Réponses exactes après correction |
| --- | ---: | ---: |
| Entiers, puissances, divisibilité et arrondis | 2 037 | 2 037 |
| Fractions | 1 068 | 1 068 |
| Décimaux | 594 | 594 |
| Conversions | 542 | 542 |
| Périmètres, aires et volumes | 525 | 525 |
| Problèmes en une ou deux étapes | 398 | 398 |
| Équations | 384 | 384 |
| Moyennes | 200 | 200 |
| Déplacements | 198 | 198 |
| Pourcentages | 197 | 197 |
| Angles | 158 | 158 |

## Reproduire les essais

Depuis la racine du dépôt, installer Lean avec `sh scripts/lean.sh` si
nécessaire. La page autonome contient le moteur C17 en WebAssembly et les
index VESUM. Pour reconstruire cette page, suivre le [guide](atelier.md#tester-ou-reconstruire-la-version-web).

~~~sh
export PATH="$PWD/build/lean-4.37.1-linux/bin:$PATH"
python3 -m venv build/venv
. build/venv/bin/activate
python3 -m pip install playwright==1.62.0
python3 -m playwright install chromium
make test-kmit
make test-variantes
~~~

1. [kmit.py](../scripts/kmit.py) télécharge les données dans `build/kmit/` et vérifie leur empreinte, les identifiants, les textes distincts et les effectifs. Les fractions et les décimaux sont normalisés sans arrondi.
2. [evaluer.py](../scripts/evaluer.py) supprime les formules du cahier avant de charger le document dans Chromium. Le navigateur fonctionne hors ligne et reçoit uniquement les énoncés. Les réponses, les compétences, les indices et les numéros restent hors de la page.
3. Chaque module a son propre espace de noms Lean. Quatre processus au maximum vérifient des lots de 32 modules pour partager le chargement de la bibliothèque standard. Une erreur de compilation interrompt la mesure.
4. Le vérificateur compare la sortie de chaque `#eval` à la référence. Les fichiers `developpement-lean.jsonl` et `controle-lean.jsonl` gardent une ligne par question. Une valeur différente, une sortie manquante ou un simple comptage des mots fait échouer la cible.

Le [test de variantes](../tests/variantes.py) produit séparément 260
exercices. Les 60 cas ajoutés font varier les noms et les coefficients,
l’ordre des phrases ou celui des catégories. Le test calcule
les valeurs attendues en Python sur des entiers et des fractions. Les
260 sorties Lean correspondent. Aucun de ces essais ne s’ajoute à
l’effectif annoncé pour Kmit.

Pour comparer avec la version initiale, conserver les mêmes dépendances
et le même script de mesure dans un clone avec historique.

~~~sh
git show dde82b3c4c67081059953da0bc7c7bc6b4e937c3:demo/Atelier.html > build/avant-kmit.html
for nom in developpement controle; do
    python3 scripts/evaluer.py "build/kmit/$nom.jsonl" "build/kmit/$nom-avant.jsonl" --page build/avant-kmit.html
done
~~~

## Source et licence

[Kmit Math 5](https://huggingface.co/datasets/alexshynkarenk0/kmit-math-5/tree/82080b331f15b2415f527aed64c003a464d64bb3),
issu de [Kmit](https://github.com/sashapiscivca-svg/kmit-public), par Oleksandr
Shynkarenko, sous [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Les adaptations locales consistent à sélectionner les colonnes utiles,
à répartir les lignes et à convertir les réponses en fractions exactes.
Le logiciel Kmit et ses autres contenus ont leurs propres conditions.

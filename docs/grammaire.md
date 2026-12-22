<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Grammaire contrôlée

uklean | Auteur — Dmytro Shytyi

Chaque ligne exprime un fait simple ou une implication. Le sujet et le complément de chaque comparaison sont obligatoires. Les trois phrases doivent garder le même ordre des hypothèses et le même nom pour chaque variable.

## Structures possibles

| Langue | Fait simple | Implication |
| --- | --- | --- |
| Ukrainien | A. | Якщо A і B, то C. |
| Français | A. | Si A et B, alors C. |
| Anglais | A. | If A and B, then C. |

A, B et C désignent des comparaisons complètes. On peut employer une, deux ou trois hypothèses. Chaque hypothèse supplémentaire reprend la même conjonction. La virgule avant la conclusion est obligatoire. Une proposition sans hypothèse reçoit la condition vraie.

## Valeurs

Les variables latines x, y et z désignent des entiers naturels, zéro compris. Elles doivent être minuscules. Une constante s'écrit en chiffres ASCII, de 0 à 9999, sans zéro initial superflu. Chaque valeur est précédée d'un nom. Le signe d'addition s'écrit плюс en ukrainien et plus dans les deux autres langues.

| Terme | Ukrainien | Français | Anglais |
| --- | --- | --- | --- |
| Variable | число x | le nombre x | the number x |
| Constante | число 5 | le nombre 5 | the number 5 |
| Somme | число x плюс число 1 | le nombre x plus le nombre 1 | the number x plus the number 1 |

La casse des mots ordinaires est ignorée. Employer les accents précomposés. L'analyse n'effectue aucune translittération. La lettre cyrillique х et la lettre latine x sont différentes.

## Comparaisons

Le tableau contient le prédicat et son complément. Ajouter un sujet à gauche de chaque expression.

| Relation | Ukrainien | Français | Anglais |
| --- | --- | --- | --- |
| Inférieur | менше за число y | est inférieur au nombre y | is less than the number y |
| Supérieur | більше за число y | est supérieur au nombre y | is greater than the number y |
| Égal | дорівнює числу y | est égal au nombre y | is equal to the number y |
| Différent | не дорівнює числу y | est différent du nombre y | is not equal to the number y |
| Inférieur ou égal | не більше за число y | est inférieur ou égal au nombre y | is not greater than the number y |
| Supérieur ou égal | не менше за число y | est supérieur ou égal au nombre y | is not less than the number y |

Le sujet ukrainien est au nominatif. La préposition за impose ici l'accusatif число. La variante від impose le génitif числа. Le verbe дорівнює impose le datif числу. Si le complément est une somme, les deux noms ukrainiens portent le cas attendu. En français, le second terme reprend « le nombre ».

## Reconnaître le sujet ukrainien

La grammaire accepte deux ordres dans une comparaison. Le sujet peut précéder le prédicat ou suivre le groupe formé par le complément et le prédicat. Le cas grammatical indique la fonction. Si les deux ordres donnent chacun une analyse valide, le compilateur refuse de choisir.

L'adjectif « натуральний » est facultatif. Il s'accorde avec le nom au neutre singulier.

| Cas | Groupe | Emploi |
| --- | --- | --- |
| Nominatif | натуральне число x | Sujet |
| Accusatif | за натуральне число y | Complément du comparatif avec за |
| Génitif | від натурального числа y | Complément du comparatif avec від |
| Datif | натуральному числу y | Complément de дорівнює |

Les deux phrases suivantes ont la même structure logique et le même ordre des arguments. Dans les deux cas, x est le sujet.

- Натуральне число x дорівнює натуральному числу y.
- Натуральному числу y дорівнює натуральне число x.

Ces exemples illustrent la grammaire. Une égalité entre deux variables libres doit encore être justifiée par des hypothèses pour devenir un théorème.

## Ce que vérifie chaque étape

1. La grammaire ukrainienne produit l'arbre de référence. Deux autres grammaires produisent les arbres de contrôle. VESUM est obligatoire. Une seule analyse doit rester après filtrage de chaque mot lexical ukrainien. Les variables, nombres et signes de ponctuation ont leurs propres règles.
2. Le comparateur autorise seulement les deux échanges décrits dans le guide principal. Une équivalence mathématique plus large, telle que x + 0 = x, ne justifie aucun remplacement de terme lors de la comparaison des langues.
3. Le moteur cherche un témoin pour les hypothèses parmi 0 à 15 et, pour chaque constante c de prémisse à partir de 15, c moins un, c, c plus un et la partie entière de c divisée par deux. Au plus 64 valeurs sont essayées par variable. L'absence de témoin indique un refus, même si d'autres valeurs pourraient convenir.
4. Lean reçoit trois paires de définitions. Il vérifie séparément les équivalences des hypothèses et celles des conclusions avec la version ukrainienne. Il contrôle ensuite le témoin et démontre l'implication pour tous les naturels. Le domaine de la preuve est indépendant des bornes du moteur de recherche.

## Comparer des règles

La commande [seuils comparer](seuils.md) traite deux fichiers ukrainiens contenant des conditions numériques. Lean contrôle chaque inclusion ou donne le plus petit triplet qui la contredit.

## Diagnostics

| Code | Signification | Contrôle à effectuer |
| --- | --- | --- |
| 0 | Vérification terminée | Conserver le module produit |
| 2 | Erreur d'entrée, de grammaire ou de lecture du graphe | Consulter la langue et la position indiquées |
| 3 | Sens non résolu, désaccord ou témoin absent | Vérifier les valeurs, le sens et l'ordre des conditions |
| 4 | Lean indisponible, interrompu ou preuve refusée | Lire son diagnostic sur la sortie d'erreur |
| 5 | Erreur de configuration, de dictionnaire ou de ressource | Vérifier les chemins et l'espace disponible |

Chaque ligne accepte 4096 octets avant le saut de ligne et au plus 128 mots ou signes de ponctuation. Un mot tient dans 63 octets UTF-8. Les fins de ligne LF et CRLF sont acceptées. L'entrée se termine immédiatement après la troisième ligne. Un refus ne justifie aucune conclusion mathématique sur la phrase.

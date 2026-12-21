<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Contrôler le C17 produit par Lean

Lean génère une fonction et son programme de contrôle dans le même fichier.
Seul CBMC active ce dernier avec `UKLEAN_CBMC`. La compilation ordinaire
conserve uniquement le code de production.

Pour vérifier un fichier généré localement sous Ubuntu 24.04 x86_64,
installer la distribution contrôlée et utiliser le programme suivant.

```sh
sh scripts/cbmc.sh
CBMC=build/verificateur-c make test-cbmc
build/uklean automate c < exemples/recits/calculatrice.txt > build/ecran.c
build/verificateur-c --c17 -DUKLEAN_CBMC --bounds-check --pointer-check \
  --signed-overflow-check --unsigned-overflow-check --pointer-overflow-check \
  --unwinding-assertions build/ecran.c
```

Le contrôle vaut pour la règle ou l’automate ayant produit le fichier.
Recommencer après chaque modification et vérifier le code de sortie.
Le générateur et les contrôles ne contiennent aucune boucle en C.
CBMC explore les entrées symboliques de ces fonctions sur sa cible Linux
64 bits. La cible de test traite trois règles, un automate et la calculatrice.
Elle exige aussi le rejet de quatre altérations volontaires.

- Le filtre lit les octets en place. La taille est libre. Le pointeur nul,
  les petits tampons et les vingt premiers octets d’un paquet plus long
  sont traités séparément. La référence contrôle les octets de tête 69 à 79,
  les longueurs et les bornes. L’appelant garantit une zone lisible de
  la taille annoncée.
- Pour toute paire de deux entiers non signés, le résultat doit correspondre
  au pas de l’automate Lean. Un numéro inconnu impose le rejet. Une seconde
  assertion compare la valeur numérique de l’écran, y compris au rejet.

## Lire un fragment sans copie

Le même fichier exporte `uklean_fragment(paquet, taille)`. Cette fonction
applique la politique puis contrôle le TTL non nul, le bit réservé,
les indicateurs DF et MF, la taille et la position. La structure renvoyée
est nulle au rejet. Toujours lire `valide` avant les autres champs.

| Champ | Sens en cas de succès |
| --- | --- |
| `debut` | Début des données dans le tampon fourni, en octets |
| `longueur` | Octets utiles, sans le bourrage |
| `position` | Début du fragment dans les données réassemblées, en octets |
| `suite` | Un autre fragment doit suivre |

La vue reste relative au tampon de l’appelant. Le calcul de la position
ne forme aucun pointeur en dehors du tampon. Le théorème `zoneLisible`
borne la fin des données. Dans [Fragments.lean](../tests/Fragments.lean),
`accordFragment` démontre l’accord avec `IPv4.valide` sous les conditions
de décodage indiquées, y compris les options valides. CBMC compare
la vue produite à un second calcul sur les octets et vérifie les accès.

Conserver le contrôle indépendant du fichier par `lean --run` décrit dans
[le guide des politiques](politiques.md). Modifier simultanément le C et
ses assertions peut rendre le test inopérant. La confiance inclut les
assertions, CBMC et son solveur. La vérification s’arrête au C source.
La somme de contrôle IPv4, le contenu des options et le réassemblage des
fragments restent en dehors du contrat.

## Conditionner la publication au contrôle de CBMC

Après `sh scripts/cbmc.sh`, les commandes suivantes contrôlent le fichier
généré pour la consigne fournie et le publient en cas de succès.

```sh
build/uklean automate c-verifie < exemples/recits/calculatrice.txt > build/ecran.c
build/uklean politique c-verifie < build/v1.txt > build/filtre.c
```

Créer le second fichier d’entrée avec [la première règle IPv4](politiques.md).
La commande `c` produit le même texte après vérification par Lean seul.
La commande `c-verifie` exige aussi un rapport positif de CBMC 6.11.0
avec une assertion du programme de contrôle. Un outil absent, un échec,
une interruption ou un rapport vide bloque la publication. Le délai
accordé à CBMC est de 60 secondes.

Le chemin par défaut est `build/verificateur-c`. La variable `CBMC`
accepte le chemin explicite d’un exécutable de confiance. La consigne
reste une donnée et ne choisit jamais l’exécutable. Pour préserver un
fichier déjà en service, rediriger la sortie vers un nouveau fichier
puis le renommer seulement lorsque la commande réussit.

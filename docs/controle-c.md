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
Elle exige aussi le rejet de trois altérations volontaires.

- Le filtre lit les octets en place. La taille est libre. Le pointeur nul,
  les petits tampons et les vingt premiers octets d’un paquet plus long
  sont traités séparément. La référence contrôle les octets de tête 69 à 79,
  les longueurs et les bornes. L’appelant garantit une zone lisible de
  la taille annoncée.
- Pour toute paire de deux entiers non signés, le résultat doit correspondre
  au pas de l’automate Lean. Un numéro inconnu impose le rejet. Une seconde
  assertion compare la valeur numérique de l’écran, y compris au rejet.

Conserver le contrôle indépendant du fichier par `lean --run` décrit dans
[le guide des politiques](politiques.md). Modifier simultanément le C et
ses assertions peut rendre le test inopérant. La confiance inclut les
assertions, CBMC et son solveur. La vérification s’arrête au C source.
La somme de contrôle IPv4, le contenu des options et le réassemblage des
fragments restent en dehors du contrat.

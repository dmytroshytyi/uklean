<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Contrôler le C17 produit par Lean

uklean | Auteur — Dmytro Shytyi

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
Elle exige aussi le rejet de cinq altérations volontaires.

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

## Livrer une révision du filtre

![Chaîne de vérification du filtre IPv4](livraison.svg)

La commande `livrer` accepte une règle identique ou plus restrictive que
la précédente. Le fichier fourni en argument contient la version de référence.
La nouvelle règle arrive sur l'entrée standard. Conserver la sortie dans
un fichier temporaire jusqu'au succès de la commande.

```sh
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 1 до 255 і довжина від 20 до 1500 байтів.' > build/avant.txt
sed 's/від 1 до/від 2 до/' build/avant.txt > build/apres.txt
build/uklean politique dossier build/avant.txt < build/apres.txt > build/Dossier.lean &&
build/uklean politique livrer build/avant.txt < build/apres.txt > build/filtre.tmp &&
lean --run build/Dossier.lean build/apres.txt build/filtre.tmp &&
mv build/filtre.tmp build/filtre.c
```

Le couple (1, 20) cesse d'être accepté. En inversant les deux versions,
il devient une autorisation supplémentaire. La commande refuse cette
modification avec le code 3 et conserve le témoin sur le flux d'erreur.
Le diagnostic contient aussi les trois phrases relues par Lean.

Une [décision enregistrée](politiques.md#préciser-une-borne-ambiguë) peut
suivre le nom de la version précédente. Dans ce cas, les deux commandes
lisent la consigne ambiguë et vérifient le reçu. Le fichier à fournir à
`lean --run` est alors la phrase ukrainienne canonique affichée, sans
saut de ligne. L'attestation porte sur cette phrase. La décision humaine
reste une hypothèse explicite.

Le [dossier](../politique/modele.c) relie le prédicat extrait à la lecture
de la version précédente pour chaque couple TTL et longueur. Sa commande
de relecture compare la nouvelle règle et le C aux octets attendus.
Elle ne relance pas CBMC. La commande `livrer` exécute ce dernier contrôle
avant de publier le moindre octet de C. Le contrat du tampon, l'outil
CBMC et le compilateur de la cible restent à contrôler pour le déploiement.
Le [test](../tests/livraison.sh) couvre aussi un reçu altéré et une panne
du vérificateur.

## Lire les données sans copie

Le fichier produit par `uklean politique c-verifie` expose aussi
`uklean_charge(paquet, taille)`. Cette fonction réutilise le contrôle
des fragments et renvoie une vue en lecture seule. La durée de vie de
cette vue est celle du tampon fourni par l’appelant.

| État | valide | donnees | longueur |
| --- | --- | --- | --- |
| Rejet | faux | NULL | 0 |
| Paquet valide sans charge | vrai | NULL | 0 |
| Charge présente | vrai | Adresse après l’en-tête | Longueur IPv4 moins en-tête |

~~~c
struct uklean_charge c = uklean_charge(paquet, taille);
if (c.valide && indice < c.longueur)
    traiter(c.donnees[indice]);
~~~

Utiliser un indice non signé. Les octets de bourrage ne font jamais partie
de la vue. L’indice zéro désigne le début du fragment courant. Pour obtenir
sa position dans les données réassemblées, ajouter `uklean_fragment(...).position`.

Le théorème Lean `indiceCharge` borne les deux positions. Le harnais CBMC
compare le pointeur et la longueur au décodage de référence et vérifie
un indice symbolique. Les tests natifs couvrent les en-têtes de 20, 24 et
60 octets. Un test négatif décale volontairement la vue d’un octet et
exige un échec. Le [diagramme UML](charge.puml) résume les trois sorties.

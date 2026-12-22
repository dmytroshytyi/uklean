<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Mesurer les réponses de l’atelier

uklean | Auteur — Dmytro Shytyi

Le script compare le statut affiché par la page avec une annotation d’inférence
en langue naturelle (NLI). Une prémisse est suivie d’une hypothèse transformée
en question. La mesure porte sur l’interface avant toute exécution de Lean.

## Deux corpus indépendants du cahier

Les deux fiches de `ukr-detect` indiquent la licence `openrail++`. Les fichiers
restent locaux. Voir [Dementieva, Khylenko et Groh, COLING 2025](https://aclanthology.org/2025.coling-main.97/).

- [Ukrainien semi-naturel](https://huggingface.co/datasets/ukr-detect/ukr-nli-dataset-seminatural/tree/8f3c9fa32cb66ae590aecf2554932906d4401876).
  Télécharger [test.tsv](https://huggingface.co/datasets/ukr-detect/ukr-nli-dataset-seminatural/resolve/8f3c9fa32cb66ae590aecf2554932906d4401876/test.tsv)
  dans `build/test.tsv`. Le lot contient 959 paires, dont 848 textes distincts.
- [SNLI traduit en ukrainien par NLLB](https://huggingface.co/datasets/ukr-detect/ukr-nli-dataset-translated-stanford/tree/fbdef06c1959acc5e298d9458f7ee2349df483f8).
  Télécharger la [validation](https://huggingface.co/datasets/ukr-detect/ukr-nli-dataset-translated-stanford/resolve/fbdef06c1959acc5e298d9458f7ee2349df483f8/data/validation-00000-of-00001.parquet)
  dans `build/validation.parquet`. Le lot contient 9 842 paires et 9 836 textes
  distincts. Trois textes identiques reçoivent des annotations divergentes.

## Reproduire la mesure

Exécuter depuis la racine du dépôt avec Python 3.10 ou plus récent. La conversion
Parquet requiert DuckDB. Si Chromium est déjà installé, définir `CHROMIUM` avec
le chemin de son exécutable et omettre la deuxième commande.

```sh
python3 -m pip install playwright==1.62.0 duckdb==1.4.3
python3 -m playwright install chromium
python3 - <<'PY'
import duckdb
with duckdb.connect(config={"threads": 1}) as db, open("build/validation.tsv", "wb") as sortie:
    lignes = db.execute("SELECT labels, premise, hypothesis FROM read_parquet('build/validation.parquet')")
    for classe, p, h in lignes.fetchall():
        sortie.write(f"{classe}\t{p}\t{h}\n".encode())
PY
sha256sum build/test.tsv build/validation.parquet build/validation.tsv
python3 scripts/mesurer.py build/test.tsv
python3 scripts/mesurer.py build/validation.tsv
```

| Fichier | SHA-256 |
| --- | --- |
| `test.tsv` | `25acee839ac603be095405b3c0a58b9def2a93d572794274b874f9a4f4818c49` |
| `validation.parquet` | `3a534640885295581fe5497addd44b8271e6a7a236617712eba4a5ef412100fb` |
| `validation.tsv` | `c99cc078cf9e984b26eecf5176810bbd016a1d7e62bf9980874ef7f21f2305b7` |

## Lire le rapport JSON

La ponctuation finale est remplacée pour former `prémisse. Чи hypothèse?`.
Le script conserve la casse et évite de répéter `Чи`. Il accepte aussi un TSV
sans en-tête contenant le numéro à partir de 1, le statut et le texte préparé.

Chromium charge `demo/Atelier.html` ou la page indiquée par `--page`, hors ligne,
en mode `#libre`. Le cahier est retiré de la copie en mémoire. Seuls les textes
sont transmis à la page. Le script compare le statut proposé au résultat affiché
et donne les empreintes des fichiers, des textes et des réponses.

Le tableau `attendu_obtenu` présente les références en lignes et les réponses en
colonnes. La classe 0 indique une implication (`affirmé`), la classe 2 une
contradiction (`nié`) et la classe 1 une hypothèse neutre (`ouvert`). Un refus
reste un refus. Le bilan `complet` conserve toutes les lignes. Le bilan
`distinct` retient la première occurrence de chaque texte.

`exact` compte aussi les accords neutres. Un statut ouvert peut signaler une
analyse incomplète. `couverture` mesure la part de réponses oui ou non et
`precision` la part correcte parmi elles, ou `null` si aucune n’est émise.
Ces indicateurs mesurent l’accord avec le corpus. Ils ne donnent aucun taux
de réussite des preuves formelles.

## Mesures du 21 décembre 2026

La commande `make test-epreuves` charge les [72 cas de développement](../tests/epreuve53.tsv)
et les [100 cas de contrôle](../tests/epreuve54.tsv). Ces jeux rédigés pour
le projet contiennent également des conflits. Les 100 références ont été
fixées avant la modification de la grammaire. Le test affiche les désaccords
par catégorie et échoue si Lean ne reproduit pas les statuts du navigateur.
Une exécution réussie peut donc encore contenir des erreurs linguistiques.

| Version de la page | Développement | Contrôle | Oui ou non corrects sur le contrôle | Réponses ouvertes erronées |
| --- | ---: | ---: | ---: | ---: |
| Avant les règles à plusieurs conditions, dépôt e7299ab | 44/72 | 49/100 | 17/18 | 50 |
| Règles à plusieurs conditions, dépôt 7eaa542 | 49/72 | 55/100 | 22/23 | 44 |
| Index étendu aux rôles grammaticaux, PR 54 | 71/72 | 67/100 | 30/31 | 32 |

La dernière ligne correspond à la page d’empreinte SHA-256
`fa34a3d6e3d01c668bbef21ada0d996b8b837e70a578fc08c30b9ad937c29a30`.
La forme « рації » a été lue au pluriel. Dans une négation qui visait le
singulier, la réponse a donc omis un conflit.

| Corpus externe | Paires | Accords dont neutres | Accords neutres | Oui ou non corrects | Couverture |
| --- | ---: | ---: | ---: | ---: | ---: |
| Ukrainien semi-naturel | 959 | 287 | 285 | 2/2 | 0,209 % |
| SNLI traduit | 9 842 | 3 184 | 3 166 | 18/19 | 0,193 % |

Les corpus externes comprennent des intentions, des relations implicites et
des descriptions du monde. Acheter un billet rend une présence plausible.
Cette présence ne découle pas de la seule transaction. Une règle de passage
demande une hypothèse supplémentaire. Les deux taux de couverture sont
faibles. Ils interdisent de conclure à une compréhension générale de la prose.

## Quantités, groupes et actions

Le test utilise Chromium et le champ « Власний текст » hors ligne. La copie
en mémoire ne contient pas le cahier de réponses. La page reçoit uniquement
la colonne du texte. Le programme de contrôle compare ensuite la valeur
affichée et la sortie de Lean à la référence du fichier. Une fraction est
comparée exactement, sans arrondi.

Les jeux ont été écrits pour le projet. Un résultat obtenu après analyse des
erreurs sert à surveiller les régressions. Il ne mesure plus la capacité de
répondre à une question inédite.

| Jeu | PR 54 | Premier essai de la version en cours sur le jeu inédit | Après correction |
| --- | ---: | ---: | ---: |
| [Développement](../tests/epreuve56.tsv) | 28/75 | Développement | 75/75 |
| [Première réserve](../tests/reserve56.tsv) | 21/60 | 39/60 | 60/60 |
| [Opérations combinées](../tests/temoin56.tsv) | 22/45 | 21/45 | 45/45 |
| [Dernier contrôle](../tests/controle56.tsv) | 12/30 | 22/30 | 30/30 |
| [Variantes générées](../tests/variantes_scenes.py) | Non mesuré | 165/180 | 180/180 |

Le premier passage du dernier contrôle a donné 18 nombres exacts, 4 cas
indéterminés reconnus, 6 réponses manquantes et 2 nombres erronés.
Un total omettait des boutons sans quantité. L’autre omettait des cartes
déjà présentes sur un tableau. Ces deux erreurs ont motivé le contrôle
des lots non quantifiés. Les 30 cas sont depuis intégrés aux régressions.

Le jeu combiné comprend des versements successifs sans indication du stock
initial. Pour ces énoncés, la référence suppose le récipient vide. Les
résultats qui dépendent de cette convention sont conditionnels. Pour les
groupes, les activités énumérées sont supposées réparties entre groupes
distincts en l’absence de reprise.

Les 390 cas de régression attendent 288 valeurs et 102 situations sans
réponse numérique unique. Pour ces dernières, une réponse ouverte, un refus
ou deux solutions distinctes sont acceptés. Ce critère vérifie l’absence de
nombre injustifié. Il ne garantit pas la qualité du diagnostic. La série
produit 339 modules Lean, dont les 288 réponses numériques. Les autres cas
sont des refus sans programme.

### Reproduire les mesures

Avec Lean 4.37.1, Python, Playwright et Chromium installés, exécuter les
commandes suivantes depuis la racine du dépôt. La variable CHROMIUM peut
indiquer le chemin de l’exécutable local.

```sh
make test-scenes
git show 56e291b:demo/Atelier.html > build/reference.html
python3 -B tests/scenes.py --jeu controle56 --lean build/reference.html demo/Atelier.html
```

Le contrôle strict échoue en cas d’écart. La commande de comparaison
accepte aussi une ancienne page et affiche les lignes divergentes.
Les premières mesures des versions de travail ci-dessus sont historiques.
Les commandes permettent de comparer les versions conservées par Git.

## Évaluation sur des textes de portée générale

Les mêmes deux corpus NLI ont été relus après intégration du lecteur de
quantités. Cette épreuve mesure la reconnaissance d’une implication ou
d’une contradiction. Les activités et les objets d’un problème arithmétique
représentent une petite partie des relations à reconnaître dans ces corpus.

| Corpus externe | Paires | Accords dont neutres | Oui ou non corrects | Couverture |
| --- | ---: | ---: | ---: | ---: |
| Ukrainien semi-naturel | 959 | 287 | 2/2 | 0,209 % |
| SNLI traduit | 9 842 | 3 190 | 24/25 | 0,254 % |

Sur les 10 801 paires, le lecteur a pris 27 décisions, dont 26 correctes.
Les autres entrées restent ouvertes ou sont refusées. Ces résultats
ne justifient aucune promesse de compréhension universelle.

Empreinte SHA-256 de la page évaluée
`5062ad01447f8e0b51ef75b9ad34ba35a85cf1f992b71e848d2b982e92b6cce9`.

<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Questions en contexte

uklean | Auteur — Dmytro Shytyi

Écrire le récit et les questions directement dans le champ ukrainien, puis
choisir l’analyse du texte. Dans le terminal, enregistrer le texte dans
`recit.txt` et exécuter les deux commandes suivantes.

```sh
build/uklean analyser < recit.txt > build/Recit.lean
lean -DwarningAsError=true build/Recit.lean
```

| Texte | Réponse attendue |
| --- | --- |
| Олена читає книжку. Вона слухає музику. Олена що слухає? | музику |
| Марта малює квітку. Підкажіть, що вона малює? | квітку |
| Петро бачить Марію. Кого бачить Петро? | марію |
| Андрій подарував Олені квітку. Олені що подарував Андрій? | квітку |
| Олена купила машину. Вона нова. Олена нова? | réponse ouverte, préciser le sujet |
| Олена працює. Марія не працює. Олена працює? А Марія? | oui, puis non |
| Іван іде до школи. Куди іде Іван? Де іде Іван? | до школи, puis réponse ouverte |
| Олена дала Марії книжку. Вона співає. Марія співає? | réponse ouverte, prénom à préciser |

La [suite des opérations](lecture-contextuelle.puml) est identique dans
le terminal et dans le module WebAssembly. Le moteur garde le texte
original. Il cherche la place demandée dans les arguments grammaticaux.
Le verbe et les autres compléments doivent correspondre. La question
peut déplacer son mot interrogatif sans changer cette place.

Pour « він » et « вона », le lecteur cherche un seul prénom compatible
dans les phrases précédentes du passage. Il tient aussi compte du
destinataire et de l’objet. Dans une conséquence, la recherche se limite
aux conditions de la même règle. La reprise reste une hypothèse de lecture.
Un prénom absent, un concurrent ou un contexte interrompu peuvent empêcher
la résolution. Si la phrase ne contient pas d'objet direct, un objet
antérieur peut aussi recevoir la propriété ou effectuer l'action. Le lecteur
demande alors une précision. Remplacer le pronom par le nom voulu et relancer.
Une question courte « А Марія? » reprend uniquement une question fermée
simple portant sur un prénom.

Les verbes et noms de ces exemples ne constituent pas une liste de commandes.
Les interrogatifs, les mots grammaticaux et certaines incises restent
définis par la grammaire. Le dictionnaire et les règles délimitent les
lectures possibles. Une citation littérale peut être reconnue sans analyse
de ses rôles. Lean vérifie la déduction relative aux faits encodés.
Il ne certifie ni le référent du pronom ni l’intention du locuteur.

`make test-atelier` rejoue les exemples de `tests/discours.tsv`, permute les
mots et compare des modules natifs et WebAssembly avant leur contrôle par Lean.

## Conserver les précisions

| Texte | Lecture |
| --- | --- |
| Марина купила зелену сукню. Яку сукню вона купила? | зелену сукню |
| Марина купила зелену сукню. Яку сорочку вона купила? | Le texte ne décrit pas une chemise. |
| Червона лампа працює. Резервний насос працює. Яка лампа працює? | червона лампа |
| Резервний насос зупиняє головний двигун. Що зупиняє резервний насос? | Préciser lequel des deux arrête l’autre. |
| Петро працює. Резервний насос працює. Хто працює? Що працює? | петро, puis резервний насос |
| Ірина їде з Києва до Львова. Звідки Ірина їде до Львова? | з києва |
| Якщо червона лампа блимає, резервний насос працює. Червона лампа блимає. Резервний насос працює? | oui |

1. Le premier index conserve l'accord en cas, genre et nombre. Un même octet
   code le rôle et la flexion. Au pluriel, la distinction de genre disparaît.
   L'accusatif masculin et pluriel tient aussi compte de l'animation.
2. Le lecteur garde le nom et ses épithètes ensemble. Le lemme identifie la
   tête du groupe. Sa forme complète distingue deux couleurs, y compris dans
   une règle et dans sa négation. Une question fléchie doit retrouver la tête
   demandée et une précision présente dans le texte.
3. Les lieux utilisent les flexions géographiques de VESUM, distinctes des
   entrées de comptage. Le point de départ et la destination ne se remplacent
   pas. Le lecteur conserve les autres compléments de la question.
4. Dans une question courte sans autre argument, « що » demande un sujet
   identifié comme inanimé. « Хто » exclut ces sujets. Devant un verbe
   accompagné d'un sujet explicite, « що » peut demander l'objet.
5. Une épithète interrogative au nominatif peut sélectionner le sujet.
   Avec deux participants dont chacun peut être sujet ou objet, l’atelier
   demande qui accomplit l’action. Il faut reformuler le texte pour lever
   le doute. Aucune des deux attributions ne devient un fait par défaut.

Le premier index occupe 133 245 247 octets contre 99 465 841 auparavant.
Une reconstruction avec `make` remplace les anciennes données. La page
autonome inclut l'index compressé. Le service doit utiliser la même révision.

## Limites et validation

Le groupe accepte une ou deux épithètes avant un nom, au nominatif ou à
l'accusatif, dans la limite de 63 octets UTF-8. Les noms géographiques
sont des formes simples après préposition. Un homonyme, une tournure
elliptique, un complément absent ou une flexion inconnue peuvent laisser
une question ouverte. Une forme citée mot à mot ne prouve aucun rôle.
L'accord grammatical ne démontre ni l'identité des objets ni le sens
d'un mot dans le monde réel.

Les 50 exemples ajoutés à `tests/discours.tsv` complètent la matrice de
`tests/analyse.js`. Cette matrice combine quatre groupes, quatre sujets,
trois verbes et deux ordres du récit. Chaque récit produit trois questions
positives et deux contrôles négatifs. Ces tests de comportement ne mesurent
pas la précision sur un corpus représentatif.

## Travaux de référence et suites

- [Universal Dependencies pour l'ukrainien](https://universaldependencies.org/uk/)
  décrit les arguments et les cas. [Shvedova et al., 2025](https://aclanthology.org/2025.unlp-1.7/)
  étudient les ambiguïtés de VESUM. La comparaison ci-dessous confronte les
  groupes extraits à des annotations indépendantes de textes ukrainiens.
- [He et al., 2015](https://aclanthology.org/D15-1076/) représentent les
  arguments par des questions et réponses. Ici, une question détermine
  une place dans la proposition. Les autres arguments restent contraints.
- [NER-UK 2.0](https://aclanthology.org/2024.unlp-1.4/) distingue les types
  d'entités. Les lieux composés et les noms d'organisations restent à évaluer.
- [CheckList](https://aclanthology.org/2020.acl-main.442/) distingue tests
  fonctionnels, invariance et changement attendu. Nous changeons l'ordre
  des mots, puis la tête du groupe ou son accord.

## Lire un fragment d'une phrase difficile

La segmentation locale suit l'idée de [Tjong Kim Sang et Buchholz, 2000](https://aclanthology.org/W00-0726/).
Elle s'applique aussi quand le lecteur ne sait pas relier tous les verbes.
Chaque paire contiguë retenue donne deux positions Unicode, le lemme du nom
et les deux cas possibles. La borne finale est exclue. Les deux cas peuvent
rester possibles. La liste `Discours.groupesNominaux` conserve au plus 128
paires sans chevauchement. Elle n'ajoute aucune prémisse au raisonnement.
L'atelier affiche l'extrait du texte original.

Pour reproduire la mesure, utiliser le fichier de test
[UD Ukrainian-IU](https://github.com/UniversalDependencies/UD_Ukrainian-IU/blob/master/uk_iu-ud-test.conllu)
dont la somme SHA-256 est `5538dec31c89b0cd0e5141d8a9c6bdc0099103eab3c5c6b9078ab95e67be1286`.
Le diagnostic prend uniquement le texte de chaque phrase comme entrée du
lecteur. Les annotations servent à comparer les résultats après lecture.

```sh
node tests/groupes-ud.cjs build/uk_iu-ud-test.conllu
```

Sur 898 phrases, 427 paires associent un adjectif immédiatement suivi de
son nom au nominatif ou à l'accusatif par la relation `amod`. Le moteur
propose 379 paires. Parmi elles, 323 correspondent à une référence par la
forme dans la même phrase, le lemme et un cas admis. Le contrôle consomme
chaque correspondance une seule fois. La mesure concerne les groupes,
sans valider les relations de la phrase entière.

## Du groupe au verbe

| Difficulté | Méthode adaptée | Comportement vérifiable |
| --- | --- | --- |
| Plusieurs verbes ou une incise | [Analyse partielle par contraintes](https://aclanthology.org/L10-1569/) et [contraintes locales](https://aclanthology.org/1991.iwpt-1.23/) | Isoler les incises et les propositions coordonnées. Comparer les prédicats du segment et exclure les groupes prépositionnels. |
| Sujet et objet de même forme | [Traits et relations UD](https://universaldependencies.org/uk/) | Combiner cas, nombre et genre au passé. Dans « Високий будинок затулило старе дерево », le neutre de « затулило » sélectionne « старе дерево ». |
| Place de la question | [QA-SRL](https://aclanthology.org/D15-1076/) | Tester quelle place peut être laissée libre en conservant les autres arguments. « Куди йде Олена? » restitue « у нову школу » sans en faire un objet direct. |
| Sujet omis | [Sujets nuls en langues slaves](https://www.cambridge.org/core/books/abs/cambridge-handbook-of-slavic-linguistics/null-subjects/7BF29732A476CCAF1401CBE03B839465) | Dans une phrase libre, rétablir la première ou la deuxième personne du présent ou du futur quand la flexion est unique. « Будуємо новий міст. Що будуємо? » donne « новий міст ». Ne pas deviner la personne au passé. |
| Sujet partagé ou pronominal | [Filtres successifs de coréférence](https://web.stanford.edu/~jurafsky/emnlp10.pdf) | Garder les épithètes lors de la coordination. Pour « він », « вона », « воно », « вони », essayer un unique groupe sujet compatible dans une suite de propositions simples. Avec deux lampes, demander laquelle. |
| Faux succès par mémorisation | [CheckList](https://aclanthology.org/2020.acl-main.442/) | Les 22 nouveaux cas de `tests/discours.tsv` varient l'ordre, la personne, la date et les concurrents. Un autre millésime doit laisser la question ouverte. |

Le lecteur complet conserve les compléments. Un infinitif abrégé en
« -сь » garde sa fonction. Un nombre devant un nom au locatif reste
dans la circonstance. Le lecteur partiel produit séparément
`Discours.dependances`. Chaque entrée contient l'indice du groupe à
partir de zéro, le début et la fin exclusive du verbe en caractères
Unicode, son lemme et un booléen vrai pour le sujet, faux pour l'objet.
Lean contrôle l'existence du groupe, la séparation des intervalles et
la compatibilité du cas. Une hypothèse locale ne fournit ni un fait ni
une transition. Ce contrôle ne garantit pas le choix du verbe.

### Deux verbes dans la même phrase

| Texte | Comportement |
| --- | --- |
| Олена, яка прочитала книжку, намалювала квітку. Що прочитала Олена? Що намалювала Олена? | книжку puis квітку |
| Марта бачить синю сукню, Петро не купує жовту книжку. Що купує Петро? | жовту книжку avec une réponse négative |
| Марія купує колекцію листів. Що купує Марія? | колекцію листів |
| Шановні колеги, прошу народних депутатів голосувати. Кого прошу голосувати? | народних депутатів |
| Петро сказав, що Марія перевіряє нову схему. Що перевіряє Марія? | question ouverte, parole rapportée |
| Марія хоче читати нову книжку. Що читає Марія? | question ouverte, l'intention ne suffit pas |

Le traitement des relatives s'inspire des [dépendances enrichies](https://universaldependencies.org/u/overview/enhanced-syntax.html).
Dans la vue locale, « яка » dépend de « прочитала » et « Олена » de
« намалювала ». Pour le raisonnement, le lecteur rétablit le sujet
commun si la relative est encadrée de deux virgules et suit directement
un sujet identifié. Les deux verbes doivent être conjugués et compatibles
avec le relatif, y compris au passé. Chaque négation garde sa portée.
En cas de doute sur une partie, aucune des deux n'est ajoutée par cette règle.

Deux propositions juxtaposées nécessitent chacune un sujet explicite et un
prédicat autonome. Une adresse initiale formée d'un adjectif et d'un nom
animé au pluriel peut précéder un verbe à la première ou à la deuxième
personne. La personne du verbe donne alors le sujet. Cette règle reprend
la distinction entre adresse et sujet étudiée par [Shvedova, Lukashevskyi
et Rysin](https://aclanthology.org/2025.unlp-1.7/). Un complément au génitif
pluriel sans autre cas retenu peut préciser un nom d'objet inanimé.
Le lecteur conserve le groupe entier pour comparer deux réponses.

### Positions et limites

La liste `Discours.rattachements` décrit aussi les noms isolés et les pronoms.
Chaque entrée indique le début du groupe, le début du nom, la fin commune,
le début et la fin du verbe et la relation. Les cinq positions sont comptées
en caractères Unicode à partir de zéro, bornes finales exclues. Les noms et les
verbes homographes gardent ainsi leur position. Les étiquettes sont `nsubj`
(sujet), `obj` (objet) et `nsubj|obj` (ambiguïté explicite, hors des succès).
Les suggestions sont limitées à 128, avec au plus 48 mots par segment lu.
`Discours.rattachementsTronques` signale une troncature.

La ponctuation, les conjonctions et les flexions VESUM séparent les segments.
Un infinitif peut gouverner un objet postposé pendant que le sujet dépend du
verbe conjugué. Un verbe sans lecture nominale a priorité sur un homographe.
Deux verbes de même rang empêchent un choix arbitraire. Le cas, l'accord et
les autres participants limitent les places disponibles. Une préférence locale
peut se tromper, par exemple avec une ellipse, une liste ou un homonyme.
Lean vérifie l'ordre et la séparation des intervalles. La liste ne participe
à aucune déduction. Seul le traitement complet des propositions peut modifier
le résultat affiché. La preuve reste relative à cette formalisation.

### Mesure sur les deux fichiers de test

Le second fichier est [UD Ukrainian-ParlaMint](https://github.com/UniversalDependencies/UD_Ukrainian-ParlaMint/blob/master/uk_parlamint-ud-test.conllu)
(SHA-256 `fca031d34175de322c45684b1a329b541ef9b153d6fedbc1edef25fe05db1628`).
Utiliser ces commandes avec chacun des deux fichiers.

```sh
corpus=build/uk_iu-ud-test.conllu
node tests/groupes-ud.cjs "$corpus"
node tests/roles-ud.cjs "$corpus"
```

La référence historique retient les paires adjectif et nom décrites plus haut,
avec un nom annoté `nsubj` ou `obj`. La comparaison sur les propositions
complètes vérifie la forme, le lemme et le rôle. La version antérieure est
`6af2ac7`. Les fichiers ont été consultés pendant le développement.

| Corpus | Phrases | Groupes retrouvés | Rôles dans une proposition complète avant puis après |
| --- | ---: | ---: | ---: |
| IU | 898 | 323 / 427 | 2 puis 3 sur 248 |
| ParlaMint | 792 | 201 / 277 | 0 puis 4 sur 131 |

Le second programme compare les positions exactes du nom et du gouverneur,
sans imposer leurs lemmes. Chaque occurrence ne compte qu'une fois pour
chaque mesure. Les colonnes « Rôle » et « Gouverneur » sont indépendantes.
La colonne « Ensemble » impose les deux simultanément. Les gouverneurs
non verbaux restent dans les références. Les ambiguïtés explicites sont
comptées séparément des propositions déterminées.

| Ensemble évalué | Références | Propositions | Rôle | Gouverneur | Ensemble |
| --- | ---: | ---: | ---: | ---: | ---: |
| IU, groupes | 248 | 125 | 105 | 101 | 97 |
| ParlaMint, groupes | 131 | 80 | 68 | 64 | 60 |
| IU, tous les sujets et objets | 1 618 | 1 037 | 721 | 713 | 668 |
| ParlaMint, tous les sujets et objets | 1 153 | 825 | 655 | 625 | 599 |

Pour les groupes, 157 liens sur 205 proposés sont exacts (précision de
76,6 %). Ils couvrent 157 des 379 références (rappel de 41,4 %). Si l'on
exige aussi le lemme, le cas et les positions de la paire dans
`tests/groupes-ud.cjs`, 93 liens sur 120 proposés sont exacts sur IU
et 54 sur 75 sur ParlaMint. Aucune de ces mesures ne représente un taux
de réponses correctes à des questions ouvertes.

La page de référence et la page reconstruite donnent les mêmes 154 résultats
historiques dans `tests/discours.tsv`. Sur les 89 cas supplémentaires,
le nombre de réponses attendues passe de 45 à 89. Sur les 384 variantes
de relatives dans `tests/analyse.js`, il passe de 192 à 384, dont 192 refus
pour désaccord. Il s'agit de tests ciblés de comportement.

Les partitions de développement déjà étudiées pour la première version
des liens donnent les résultats suivants, avec les mêmes commandes.
Les 143 liens exacts sur 183 proposés correspondent à une précision
de 78,1 % et à un rappel de 43,2 % sur 331 références.

| Partition | Phrases | Liens exacts sur les propositions | Rôles en proposition complète avant puis après |
| --- | ---: | ---: | ---: |
| [IU](https://github.com/UniversalDependencies/UD_Ukrainian-IU/blob/master/uk_iu-ud-dev.conllu) | 673 | 88 / 115 | 3 puis 3 sur 202 |
| [ParlaMint](https://github.com/UniversalDependencies/UD_Ukrainian-ParlaMint/blob/master/uk_parlamint-ud-dev.conllu) | 739 | 55 / 68 | 1 puis 3 sur 129 |

### Comparaison externe hors ligne

Le banc accepte un fichier CoNLL-U prédit, par exemple par
[UDPipe 2](https://aclanthology.org/K18-2020/). Conserver le même texte et
le même ordre, une phrase par ligne. Ne fournir au parseur que la sortie
de `--texte`. La commande suivante utilise le [programme UDPipe 1](https://ufal.mff.cuni.cz/udpipe/1/users-manual).
Aucun service distant n'est nécessaire.

```sh
node tests/roles-ud.cjs "$corpus" --texte > build/phrases.txt
udpipe --tokenizer=presegmented --tag --parse "$modele" < build/phrases.txt > build/udpipe.conllu
node tests/roles-ud.cjs "$corpus" --udpipe build/udpipe.conllu
make test-tagtext
python3 -B scripts/confronter.py build/udpipe.conllu --tagtext > build/diagnostic.jsonl
```

Le contrôle externe a utilisé l'API C++ UDPipe 1.2.1devel et le
[modèle Ukrainian-IU 2.5](https://github.com/jwijffels/udpipe.models.ud.2.5/blob/master/inst/udpipe-ud-2.5-191206/ukrainian-iu-ud-2.5-191206.udpipe)
(SHA-256 `ea48223c000cf6b6a33f981fbca63b645fdbc191d76eea0b35df286719d965cd`).
Pour les groupes, il retrouve le rôle et le gouverneur dans 165 cas sur
248 pour IU (250 propositions) et 80 sur 131 pour ParlaMint (175 propositions).
Cette comparaison utilise le même critère de position et de rôle.
Les historiques d'entraînement et les versions des corpus diffèrent.

La cible `test-tagtext` télécharge et vérifie les archives à la première
utilisation. L'option `--tagtext` lance ensuite TagText localement sur
le texte des phrases, sans lui fournir les annotations. On peut remplacer
cette option par le chemin d'un fichier XML produit par TagText avec
`--sentencePerLine --allTokenReadings` pour les mêmes phrases. Chaque
lecture doit réunir le lemme et le cas du nom ou le lemme et la catégorie
du verbe. Une divergence, un trait absent et un découpage incompatible
sont distingués. Le fichier CoNLL-U doit conserver `# text`.
TagText transcrit certaines apostrophes et certains tirets. La comparaison
du XML accepte ces substitutions caractère pour caractère. Les positions
du texte original restent inchangées. Un mot différent interrompt le contrôle.

Sur les sorties UDPipe 1 des fichiers de test, TagText 3.3.10 avec
VESUM 6.8.6 présente des lectures compatibles pour les deux mots de
1 047 liens sur 1 321 pour IU et de 825 sur 993 pour ParlaMint. Le contrôle
porte sur les sujets et objets nominaux ou pronominaux avec gouverneur
verbal. La compatibilité morphologique ne prouve pas le rattachement.
Le test `tests/test_confronter.py` couvre le XML fixe, les divergences et,
avec `--tagtext`, une exécution réelle. UDPipe 2 n'a pas été exécuté.
Les modèles, les sorties et les corpus restent hors de la distribution.

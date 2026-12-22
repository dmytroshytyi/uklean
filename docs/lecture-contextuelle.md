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

Le premier index occupe 133 239 193 octets contre 99 465 841 auparavant.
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

Les 34 exemples ajoutés à `tests/discours.tsv` complètent la matrice de
`tests/analyse.js`. Cette matrice combine quatre groupes, quatre sujets,
trois verbes et deux ordres du récit. Chaque récit produit trois questions
positives et deux contrôles négatifs. Ces tests de comportement ne mesurent
pas la précision sur un corpus représentatif.

## Travaux de référence et suites

- [Universal Dependencies pour l'ukrainien](https://universaldependencies.org/uk/)
  décrit les arguments et les cas. [Shvedova et al., 2025](https://aclanthology.org/2025.unlp-1.7/)
  étudient les ambiguïtés de VESUM. Prochaine mesure utile, confronter les
  groupes extraits à des annotations indépendantes de la parole ukrainienne.
- [He et al., 2015](https://aclanthology.org/D15-1076/) représentent les
  arguments par des questions et réponses. Ici, une question détermine
  une place dans la proposition. Les autres arguments restent contraints.
- [NER-UK 2.0](https://aclanthology.org/2024.unlp-1.4/) distingue les types
  d'entités. Les lieux composés et les noms d'organisations restent à évaluer.
- [CheckList](https://aclanthology.org/2020.acl-main.442/) distingue tests
  fonctionnels, invariance et changement attendu. Nous changeons l'ordre
  des mots, puis la tête du groupe ou son accord.

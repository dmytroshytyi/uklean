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

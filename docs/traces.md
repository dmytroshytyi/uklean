<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Comparer les traces de deux automates

uklean | Auteur — Dmytro Shytyi

```sh
echo 'Старт A. A + X -> B. B + Y -> A. B + Z -> B.' > build/avant.txt
echo 'Старт A. A + X -> B. B + Y -> A.' > build/apres.txt
build/uklean automate comparer build/avant.txt build/apres.txt > build/Ecart.lean
lean build/Ecart.lean
```

La seconde machine accepte moins de suites que la première. Après X,
elle refuse Z. Lean prouve que cette différence existe et qu’aucune
suite plus courte ne la révèle. Le retour de B à A donne une boucle.
La preuve couvre aussi les suites qui la parcourent plusieurs fois.

Une trace est une suite de signaux normalisés avec les valeurs affichées.
Une transition sans affichage porte `none`. Afficher zéro donne `some 0`.
Le nom interne des états et le scénario fourni en exemple ne font pas
partie de la trace. Un renommage des états peut préserver le comportement.
La comparaison utilise les clés des signaux du lecteur C. Utiliser les
mêmes libellés dans les deux textes pour désigner le même événement.

Le programme cherche séparément les suites admises uniquement par chaque
version. Il commence aux deux états initiaux. Pour chaque couple, il
compare les transitions, puis ajoute à la file les couples encore inconnus.
Il traite les couples par distance croissante. La première transition
absente donne une suite de longueur minimale.

Lean vérifie la fermeture des couples atteints et démontre par induction
que chaque suite admise est simulée par l’autre machine. En présence
d’un écart, la fermeture porte sur les suites strictement plus courtes.
La preuve vérifie aussi le témoin lui-même. Une seule inclusion donne
un raffinement strict. Deux inclusions donnent une équivalence. Deux
témoins établissent que les versions sont incomparables.

La preuve porte sur les tables émises par le lecteur C. Le lecteur accepte
64 transitions par machine et des fichiers de moins de 4 096 octets.
Un refus de lecture ou un dépassement du budget Lean interrompt la commande
sans publier de conclusion. Lancer `make test-traces` pour rejouer les cas
de contrôle et les altérations de certificats.

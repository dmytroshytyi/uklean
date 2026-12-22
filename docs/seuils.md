<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Comparer deux barèmes

uklean | Auteur — Dmytro Shytyi

Un barème décrit les valeurs admises pour trois entiers naturels x, y et z.
Dans cet exemple, x est le montant et y le forfait exigé. La première version
impose un forfait de 10 dès 500. La seconde l’impose seulement à partir de 501.

```sh
echo 'Якщо число x не менше за число 500, то число y дорівнює числу 10.' > build/avant.txt
sed 's/500/501/' build/avant.txt > build/apres.txt
build/uklean seuils comparer build/avant.txt build/apres.txt > build/Bareme.lean
lean build/Bareme.lean
```

La seconde version admet x = 500 et y = 0. La première refuse ces valeurs.
La variable z reste libre et son minimum est zéro. Pour x inférieur à 500,
aucune des deux phrases ne fixe le forfait. Pour x supérieur à 500, les
deux exigent 10. Tout triplet admis par la première version satisfait
donc la seconde. La première est un raffinement strict de la seconde.

## Règles admises

Écrire de une à huit phrases ukrainiennes par fichier, une par ligne.
Toutes les lignes doivent être vraies simultanément. Une phrase est une
comparaison ou une implication avec une à trois hypothèses. Chaque
comparaison relie une variable x, y ou z à une constante de 0 à 9 999,
dans l’un ou l’autre ordre. Les [six relations](grammaire.md#comparaisons)
sont disponibles. Les sommes, les comparaisons entre variables, les
lignes vides et les mots inconnus provoquent un refus.

## Parcours dans le graphe

1. Lire les deux fichiers et charger un dictionnaire VESUM commun.
2. Analyser les deux versions avec la grammaire ukrainienne du compilateur.
3. Pour chaque variable, examiner 0, chaque borne k et k + 1. La vérité
   d’une comparaison reste constante entre deux valeurs successives de
   cette liste, extrémité droite exclue. La dernière zone est illimitée.
4. Chercher dans les deux sens le premier désaccord, dans l’ordre x, y, z.
5. Pour chaque sens, Lean prouve l’inclusion sur tous les naturels ou
   vérifie un témoin et sa minimalité. Publier le module après les deux
   preuves. Une limite de ressources interrompt la commande sans verdict.

Les deux inclusions donnent une équivalence. Deux témoins donnent des
versions incomparables. Une seule inclusion établit un raffinement strict.
Les preuves portent sur les prédicats que le lecteur C a extraits.
L’affectation des variables à des montants et le choix des unités restent
à la charge de l’auteur du barème. Lancer `make test-seuils` pour contrôler
les versions, les refus et les altérations de preuve.

<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Choisir le contrôle adapté à un texte

uklean | Auteur — Dmytro Shytyi

Un modèle regroupe les informations utiles au calcul. Pour une règle de
réception, il contient quatre bornes. Pour un automate, il contient un
état initial et des transitions. Pour un problème de dénombrement, il
contient des espèces, des quantités et la grandeur cherchée.

## Premier essai avec la calculatrice

Après la [construction du compilateur](../README.md#premier-essai),
exécuter les deux commandes suivantes.

```sh
printf '%s\n' 'Змоделюй протокол калькулятор. Початковий стан калькулятору 0. У стані 0 після події 1+1 перейти в стан показу відповіді.' > build/texte.txt
build/uklean semantique --auto < build/texte.txt > build/Calcul.lean && lean build/Calcul.lean
```

La machine part de l’état « 0 ». Le signal « 1+1 » déclenche la transition
vers « показу відповіді ». La valeur affichée est **2**. Remplacer le signal
par « 1-1 » donne **0** dans le même état. Le nom de l’état et la valeur
affichée jouent donc deux rôles distincts.

## Architecture des contrôles

![Chemins de vérification du compilateur](verification.svg)

Le graphe est orienté et sans cycle. Chaque flèche indique une dépendance.
Une exécution emprunte seulement les chemins associés à sa commande.
Une réponse à une question devient une entrée de la compilation suivante.
Un automate décrit par le texte peut lui-même comporter des boucles.

| Objectif | Point d’entrée | Résultat contrôlé |
| --- | --- | --- |
| [Préciser une règle IPv4](politiques.md#préciser-une-borne-ambiguë) | `politique question`, `choisir`, `rejouer` | Un paquet minimal sépare les lectures. Le choix reste associé à la phrase. |
| [Documenter un théorème](politiques.md#documenter-un-théorème-lean) | `documenter%` dans Lean | Les phrases ukrainienne, française et anglaise redonnent le même arbre. Sa signification coïncide avec le type du théorème. |
| [Comparer deux versions](traces.md) | `automate comparer` ou `politique comparer` | Chaque sens de l’inclusion reçoit une preuve ou un contre-exemple minimal. |
| [Produire du C17](controle-c.md) | `automate c-verifie`, [`politique livrer`](controle-c.md#livrer-une-révision-du-filtre) | Lean régénère le fichier. CBMC contrôle ses accès mémoire, son arithmétique et son résultat sur la cible étudiée. |
| [Attester une lecture](attestation.md) | `politique attester` | Le certificat relie les octets, quatre analyses VESUM et les bornes au prédicat IPv4. |
| [Vérifier une proposition](proposition-ferme.md) | `ferme verifier` | Le même modèle doit reconstruire la source et le candidat. Lean établit l’unicité du résultat. |
| [Rejouer les étapes proposées](corpus.md#essayer-un-proposeur-externe) | `proposition trace.json` | Le registre reconstruit les étapes depuis les octets. Lean vérifie le calcul. |

## Limites de la preuve

Les règles linguistiques et la correspondance des mots avec le modèle
appartiennent à chaque domaine. Le [miroir lexical](miroir.md) regroupe
les cycles du dictionnaire. Ce regroupement ne fournit aucun axiome.
Une lecture inconnue demande une nouvelle règle et des tests de refus.

Le lecteur de théorèmes couvre un fragment sur les naturels. La comparaison
des automates part des transitions produites en C. Le certificat IPv4
contrôle sa propre grammaire. Il faut encore contrôler la provenance du
dictionnaire, le fichier original et la version du vérificateur.
Une proposition externe doit rester du texte. Exécuter uniquement les
modules produits localement par une version de confiance du compilateur.

Pour déployer un filtre, relancer le contrôle sur le fichier C de la règle
retenue. Respecter le contrat du tampon et les limites du
[contrôle des fragments](controle-c.md#lire-un-fragment-sans-copie).
La [mesure sur le cahier](corpus.md) compte les réponses numériques
retrouvées et indique séparément les refus.

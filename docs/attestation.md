<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Attester une lecture ukrainienne

uklean | Auteur — Dmytro Shytyi

Le contrôle complet relit l’export VESUM vérifié et conserve chaque
octet du fichier. Il accepte la [règle IPv4 canonique](politiques.md),
avec ou sans fin de ligne LF ou CRLF.

```sh
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів.' > build/source.txt
build/uklean politique attester < build/source.txt > build/Attestation.lean
lean -DwarningAsError=true --run build/Attestation.lean build/source.txt
make test-attestation
```

Le lecteur C demande au dictionnaire une analyse unique par rôle.
Lean vérifie la position, la forme, le lemme et les traits ci-dessous.
Les autres mots et les quatre nombres relèvent de la grammaire.

| Mot | Lemme | Rôle |
| --- | --- | --- |
| Прийняти | прийняти | Verbe perfectif à l’infinitif |
| пакет | пакет | Objet à l’accusatif |
| довжина | довжина | Sujet au nominatif |
| байтів | байт | Unité au génitif pluriel |

Le théorème `interpretation` relie la lecture au prédicat d’acceptation
pour tout TTL et toute longueur. Le test modifie successivement un cas,
un lemme, une position et la fin de ligne. Chaque modification est refusée.

La table linguistique constitue une hypothèse explicite. Le noyau vérifie
la dérivation à partir de cette table. Le contrôle de provenance de VESUM
et la comparaison du fichier sur disque restent des opérations externes.
Générer le module avec la version contrôlée du dépôt. Un fichier Lean
fourni par un tiers peut exécuter des commandes.

## Contrôler un certificat transmis par un tiers

La commande suivante produit un document UTF-8. Il contient la version du
format, la fin de ligne, les trois phrases et les quatre rôles lexicaux.

```sh
build/uklean politique certificat < build/source.txt > build/certificat.txt
```

Le destinataire possède son propre original. Depuis une copie de confiance
du dépôt, il construit le vérificateur puis lui indique les deux fichiers.
Il peut effectuer ce contrôle sans le compilateur C ni l’export VESUM.

```sh
make -B build/ControleDonnees.lean
UKLEAN_ORIGINAL=build/source.txt UKLEAN_CERTIFICAT=build/certificat.txt \
  lean -DwarningAsError=true build/ControleDonnees.lean
```

Le vérificateur refuse les fichiers vides ou de 2 048 octets et plus.
Il transforme chaque octet en un entier littéral. Les noms de fichiers
et les textes reçus restent hors du code Lean. Le noyau vérifie les
preuves de lecture, de traduction et d’égalité intégrale du certificat.
Le théorème `VerificationIndependante.conforme` relie ces résultats au
prédicat pour tout TTL et toute longueur. Vérifier le code de sortie de
Lean. Un certificat modifié doit provoquer un échec.

La lecture des fichiers, le passage aux littéraux et les quatre entrées
de référence restent à contrôler. Ce protocole ne certifie ni l’auteur
du document ni la provenance du dictionnaire.

## Vérifier aussi la demande qui précède une proposition

Une phrase contrôlée peut être correcte en elle-même et différer de la demande.
La commande `politique garantir` vérifie les deux textes. Elle accepte une
règle ukrainienne canonique ou la construction suivante, avec « Пропусти »
ou « Прийняти ». La langue du candidat est l’ukrainien contrôlé.

~~~sh
printf '%s\n' 'Пропусти пакет IPv4, якщо TTL > 1 і довжина від 20 до 1500 байтів включно.' > build/demande.txt
build/uklean politique proposer < build/demande.txt > build/candidat.txt
build/uklean politique garantir build/demande.txt build/candidat.txt > build/Accord.lean
lean --run build/Accord.lean build/demande.txt build/candidat.txt
~~~

Le [lecteur Lean](../politique/AccordSource.lean) analyse la demande
directement sur les octets. Il transforme la comparaison stricte du TTL en
borne inférieure et contrôle les limites des deux champs. Il relit aussi
la proposition avec l’attestation VESUM. Le théorème `memeSens` établit
l’équivalence pour tout TTL et toute longueur. Une borne modifiée, une
condition inconnue ou des octets supplémentaires provoquent un refus.

### Relire une décision

Sans « включно », une borne supérieure qui autorise deux intervalles
non vides demande une décision. Le témoin minimal est le premier TTL
admis et la longueur contestée. Le théorème `Accord.distinction` le
démontre pour toute règle de cette forme. Lean reconstruit le reçu entier
à partir de la consigne et des deux arbres. Il accepte la réponse
seulement si le candidat correspond à la branche choisie.

~~~sh
sed 's/ включно//g' build/demande.txt > build/ambigu.txt
build/uklean politique choisir non < build/ambigu.txt > build/decision.txt
sed 's/1500/1499/' build/candidat.txt > build/exclu.txt
build/uklean politique garantir build/ambigu.txt build/exclu.txt build/decision.txt > build/Accord.lean
lean --run build/Accord.lean build/ambigu.txt build/exclu.txt build/decision.txt
~~~

Le [parcours UML](accord-source.puml) sépare les trois entrées.
Le reçu conserve la ligne de la demande sans sa fin de ligne de transport.
Le module vérifie ensuite chaque fichier complet, fins de ligne comprises.
Un reçu exprime une décision modifiable, sans attester l’identité du lecteur.
Le proposeur peut être externe. Les textes et les reçus sont traités comme
des données. Conserver un générateur de confiance pour le module Lean.
Lancer `make test-accord` pour vérifier les refus.

### Contrôler deux réponses indépendantes

La construction « Прийми пакет IPv4 з TTL від … до … та довжиною від … до … байтів. »
demande si la longueur maximale est comprise, puis si le TTL maximal
est compris. Chaque intervalle doit contenir au moins deux valeurs.
Les intervalles de la phrase canonique restent fermés.

~~~sh
printf '%s\n' 'Прийми пакет IPv4 з TTL від 2 до 10 та довжиною від 20 до 1500 байтів.' > build/deux.txt
build/uklean politique choisir oui,non < build/deux.txt > build/deux.choix
printf '%s\n' 'Прийняти пакет IPv4, якщо TTL від 2 до 9 і довжина від 20 до 1500 байтів.' > build/lu.txt
build/uklean politique garantir build/deux.txt build/lu.txt build/deux.choix > build/Accord.lean
~~~

| Question | TTL | Longueur | Réponse | Plafond retenu |
| --- | ---: | ---: | --- | ---: |
| Accepter cette longueur ? | 2 | 1 500 | oui | 1 500 octets |
| Accepter ce TTL ? | 10 | 20 | non | 9 |

Lean reconstruit les quatre propositions et les deux témoins du reçu.
Le théorème `independance` établit que chaque témoin ne dépend que de
sa propre réponse. Les théorèmes `distinction` et `premierTTL` justifient
le premier écart dans l’ordre TTL puis longueur. Une réponse manquante
ou une proposition qui contredit l’un des choix interrompt le contrôle.

## Vérifier sans exécuter le compilateur

Pour contrôler une proposition reçue, partir de sa propre copie du dépôt
et des fichiers de données. Le vérificateur suivant ne lance ni le
compilateur C ni un module Lean remis par l’auteur de la proposition.

~~~sh
make -B build/ControleAccord.lean
UKLEAN_DEMANDE=build/ambigu.txt UKLEAN_CANDIDAT=build/exclu.txt \
  UKLEAN_DECISION=build/decision.txt lean -DwarningAsError=true build/ControleAccord.lean
~~~

Pour la première demande avec « включно », retirer la variable de décision.

~~~sh
unset UKLEAN_DECISION
UKLEAN_DEMANDE=build/demande.txt UKLEAN_CANDIDAT=build/candidat.txt \
  lean -DwarningAsError=true build/ControleAccord.lean
~~~

Le [lecteur d’octets](../politique/LireOctets.lean) construit uniquement
des listes d’entiers à partir des fichiers de 1 à 2 047 octets. Seule
l’absence du chemin de décision représente une liste vide. Le
[contrôle](../politique/ControleAccord.lean) exige l’analyse complète
de la proposition, vérifie les trois langues et le littéral Lean,
puis réutilise la preuve d’accord sur la demande initiale.

Le [diagramme UML](controle-accord.puml) sépare les données externes du
vérificateur local. Le noyau vérifie les preuves sur les octets lus.
Il reste à faire confiance à la lecture des fichiers, à la grammaire de
référence et aux quatre entrées lexicales fixées par le projet. Un
fichier de décision correct ne prouve pas l’identité de son auteur.

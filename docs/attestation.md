<!-- Author : Dmytro Shytyi , date 21:12:2026 -->
# Attester une lecture ukrainienne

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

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

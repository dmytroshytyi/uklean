<!-- Author : Dmytro Shytyi , date 20:12:2026 -->
# Sources et droits des tiers

Les liens Git fixent les révisions. Chaque projet garde sa propre licence. Les répertoires tiers restent séparés du code C de uklean.

| Source | Révision | Usage | Conditions à consulter |
| --- | --- | --- | --- |
| [dict_uk](https://github.com/brown-uk/dict_uk/tree/fbf4caee38bc5995bb599731942ebeac8d2cd78f) | v6.8.6 | Export obligatoire pour chaque triplet | [Données CC BY-NC-SA 4.0 et logiciels GPL-3.0 ou ultérieure](https://github.com/brown-uk/dict_uk/blob/fbf4caee38bc5995bb599731942ebeac8d2cd78f/README.md#license) |
| [nlp_uk](https://github.com/brown-uk/nlp_uk/tree/56aa437e6f38cd9b6730d8ab4c289f79121b8b9a) | 56aa437 | Référence pour TagText, sans exécution ni liaison | [GPL version 3](https://github.com/brown-uk/nlp_uk/blob/56aa437e6f38cd9b6730d8ab4c289f79121b8b9a/LICENSE) |
| [Lean 4](https://github.com/leanprover/lean4/tree/6be762c4573d467cf3159beda61a8e74cc269a36) | v4.37.1 | Processus externe obligatoire pour valider un module | [Apache-2.0](https://github.com/leanprover/lean4/blob/v4.37.1/LICENSE) et [composants tiers](https://github.com/leanprover/lean4/blob/v4.37.1/LICENSES) |
| [Mathlib](https://github.com/leanprover-community/mathlib4/tree/58f6e1abecd1dd1ec62c854c5c1d0aa266502bcf) | v4.37.1 | Référence pour les extensions mathématiques. Les preuves actuelles importent seulement Std | [Apache-2.0](https://github.com/leanprover-community/mathlib4/blob/v4.37.1/LICENSE) |

Sous Linux, uklean utilise la bibliothèque système [OpenSSL 3](https://www.openssl.org/source/license.html) pour calculer l'empreinte SHA-256. Cette dépendance de construction utilise la licence Apache-2.0.

Le programme exige l'export complet pour l'analyse des phrases. La commande miroir lit un graphe fourni directement. Les données de VESUM sont attribuées à Andriy Rysin, Vasyl Starko et l'équipe BrUK. Consulter les [conditions CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/) et obtenir les droits nécessaires pour un usage commercial de ces données. Examiner également les licences avant de redistribuer une archive contenant des sous-modules.

La mise à jour d'une source exige un nouveau contrôle de sa licence et de sa révision. Pour Lean et VESUM, mettre aussi à jour les empreintes des scripts et relancer tous les tests.

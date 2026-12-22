<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Protection des données du portail uklean

Auteur — Dmytro Shytyi

Périmètre envisagé en France et dans l’Union européenne. L’ouverture reste
suspendue jusqu’à la revue de l’exploitant. Les tests vérifient des contrôles
techniques. La qualification juridique dépend des finalités, du public,
des contrats et de l’hébergement effectivement retenus.

## Décision à consigner hors du dépôt public

1. Identifier le responsable, le territoire, les publics et le statut de
   l’éditeur. Recenser dans le registre les finalités, destinataires, durées,
   mesures de sécurité, transferts et droits. Dater et faire valider la revue.
   Évaluer le risque pour les personnes et la nécessité d’une AIPD avant le
   lancement. En cas de risque élevé, la réaliser préalablement.
2. Pour **chaque** contrôle, préciser le risque concret, les preuves, la
   base juridique et les solutions moins intrusives. Comparer notamment
   GitHub seul avec le cumul GitHub, LinkedIn et téléphone. Mesurer l’exclusion
   des personnes sans ces comptes et les risques de rapprochement. Documenter
   séparément le nom, le reçu et la comparaison facultative. Si la nécessité
   ou la proportionnalité du cumul ne peut être démontrée, garder le portail
   fermé et revoir les exigences avec le responsable.
3. En cas d’intérêt légitime, documenter sa réalité, la nécessité et la mise
   en balance avec les droits et les attentes raisonnables. Une condition
   écrite dans la déclaration ne prouve pas une nécessité contractuelle.
   Ne pas utiliser la signature comme consentement général. Si un traitement
   facultatif nécessite un consentement, le recueillir séparément et prévoir
   son retrait avant d’activer ce traitement. L’entrée du nom est déclarative.
   L’authentification LinkedIn ne certifie pas l’identité civile.
4. Cartographier hébergeur, base, proxy, GitHub, LinkedIn, Telegram et
   recherche Google facultative. Vérifier leurs rôles, conditions, éventuels
   sous-traitants, contrats au titre de l’article 28, lieux d’administration
   et accès à distance. Pour chaque transfert hors EEE, vérifier le mécanisme
   applicable, ses conditions, les garanties et leur consultation. Une région
   de stockage européenne ne suffit pas à elle seule. Ne pas déduire la
   conformité d’une offre gratuite ou d’un compte personnel.
5. Contrôler les mentions légales et le droit de réponse selon le statut de
   l’éditeur. Vérifier licences et obligations tierces avant diffusion.
   La déclaration ne remplace ni `LICENSE` ni `NOTICE`. L’offre de téléchargement
   ne modifie pas les droits déjà accordés sur des copies diffusées.

## Renseigner la notice avant ouverture

Les paramètres suivants sont du texte public, à fournir dans la langue du
visiteur, ici en ukrainien. Les conserver dans la configuration du serveur.
Ne jamais y placer de secret ni reprendre les exemples fictifs des tests.

| Paramètre | Contenu attendu |
| --- | --- |
| `RESPONSABLE` | Identité, pays, coordonnées, représentant et délégué à la protection des données le cas échéant |
| `CONTACT_RGPD` | Adresse surveillée pour les demandes privées |
| `BASE_RGPD` | Finalité, base et justification pour chaque opération, intérêts poursuivis, traitement facultatif et retrait éventuel |
| `HEBERGEMENT` | Destinataires, hébergeurs, localisation, journaux, traceurs externes et durées des sauvegardes |
| `TRANSFERTS` | Pays, décisions ou garanties applicables et moyen d’en obtenir copie |
| `MENTIONS_LEGALES` | Mentions imposées à l’éditeur, à la publication et à l’hébergeur selon la situation |

L’exploitant met `VALIDATION_RGPD` à `revue-v1` uniquement après cette
revue, puis vérifie la page `/confidentialite` sans compte et sans cookie.
La présence des champs ne valide pas leur contenu. Retirer cette valeur
pendant toute nouvelle revue et vérifier les changements des fournisseurs.
La vitrine publique doit proposer le lien avant la première redirection.

## Contrôles d’exploitation et droits

- Avant migration, suspendre les nouvelles inscriptions, vérifier le sort des
  anciennes preuves et appliquer `portail/schema.sql`. La purge supprime aussi
  les lignes expirées de la version précédente. Tester sur une base fictive.
  Le serveur Linux effectue la purge au démarrage puis toutes les heures.
  Sur Workers, vérifier la tâche horaire et attendre son premier succès.
  L’absence de purge depuis 75 minutes bloque les débuts, retours OAuth et
  signatures. Une requête de visiteur ne doit jamais tenir lieu de minuterie.
  Surveiller la date dans `entretien`, alerter et rétablir la tâche en cas
  d’échec. La limite de 75 minutes est une marge technique.
- Vérifier les durées sur des données fictives. Une inscription incomplète
  expire 15 minutes après GitHub. Une signature donne une heure d’accès et
  aucune archive permanente. La purge horaire peut donc laisser une ligne
  expirée jusqu’au passage suivant. La sortie et l’effacement suppriment la
  ligne immédiatement. Distinguer les copies téléchargées par la personne.
- Définir les droits d’administration et protéger les clés séparément.
  Désactiver les journaux contenant corps, paramètres d’URL, cookies, codes
  et en-têtes. Contrôler aussi les traces réseau et les sauvegardes chez
  l’hébergeur. Documenter leur rotation et empêcher la réapparition de
  données effacées après restauration. Tester la reprise avant réouverture.
- Tester `GET /mes-donnees.json` et `POST /effacer` depuis la session.
  Vérifier le refus d’un accès tiers et la révocation de Git. La copie
  technique complète le canal privé. Après expiration, traiter les demandes
  par ce canal, y compris rectification, opposition, limitation et contestation
  d’un refus. Vérifier l’identité de façon proportionnée en cas de doute
  raisonnable. Ne pas demander de mot de passe ni de justificatif systématique.
  Répondre sous un mois, sauf prolongation motivée et annoncée dans ce
  premier mois, pour deux mois supplémentaires au maximum. Documenter la
  réponse et informer les destinataires concernés lorsque requis.
- Documenter les incidents, limiter leurs effets et évaluer le risque.
  En cas de risque, notifier l’autorité compétente sans retard injustifié,
  si possible dans les 72 heures après en avoir pris connaissance. En cas de
  risque élevé, informer aussi les personnes sans retard injustifié sous
  réserve des exceptions applicables.

## Sources de référence

- [Principes et bases légales, articles 5 et 6](https://www.cnil.fr/fr/reglement-europeen-protection-donnees/chapitre2)
- [Information et droits, articles 12 à 22](https://www.cnil.fr/fr/reglement-europeen-protection-donnees/chapitre3)
- [Responsabilité, sécurité et analyse d’impact](https://www.cnil.fr/fr/reglement-europeen-protection-donnees/chapitre4)
- [Transferts internationaux](https://www.cnil.fr/fr/reglement-europeen-protection-donnees/chapitre5)
- [Intérêt légitime et mise en balance](https://www.cnil.fr/fr/les-bases-legales/interet-legitime)
- [Loi Informatique et Libertés, notamment articles 82 et 85](https://www.cnil.fr/fr/le-cadre-national/la-loi-informatique-et-libertes)
- [LCEN, article 1-1](https://www.legifrance.gouv.fr/codes/article_lc/LEGIARTI000049568614)
- [Licence Apache 2.0](https://www.apache.org/licenses/LICENSE-2.0)

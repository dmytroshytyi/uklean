<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Реєстрація та завантаження uklean

Автор uklean — Dmytro Shytyi

**Стан впровадження.** Портал ще не активовано. Поки репозиторій публічний,
GitHub дозволяє клонувати код і отримувати файли напряму. Посилання на форму
з’явиться в публічному README після підключення сервісів і перевірки доступу.
Не надсилайте особисті дані через Issues або pull requests.

1. Увійдіть через GitHub. Потрібна підтверджена основна адреса електронної пошти.
2. У Telegram Login дозвольте передати підтверджений номер телефону.
3. Перевірте дані, введіть ім’я та прізвище, підтвердьте згоду й підпишіть декларацію.
4. Завантажте ZIP із гілки main, програму для Linux x86-64 або скопіюйте команду Git.
   Тимчасовий пароль вставляйте лише у відповідь на запит Git.
   На цій же сторінці можна зберегти свою підписану декларацію з датою й номером.

> Я зобов’язуюся використовувати проєкт uklean, його код і результати виключно в позитивних цілях. Я не використовуватиму їх для завдання шкоди людям, порушення їхніх прав або пошкодження чужих систем.

Доступ відкривається автоматично на одну годину. Вихід закриває сесію
для нових завантажень і запитів Git. Повторна реєстрація доступна кожному.
Підпис складається з введеного імені та явної згоди. Ім’я вказує користувач.
Документи, КЕП і контроль SIM-картки через нове SMS не перевіряються.

## Exploitation

Le compilateur C17 et Lean restent hors du circuit d’inscription. Le portail
fonctionne sur Cloudflare Workers avec une base D1, dans les limites des
[quotas Workers](https://developers.cloudflare.com/workers/platform/limits/)
et [D1](https://developers.cloudflare.com/d1/platform/pricing/). Le domaine
workers.dev évite l’achat d’un domaine. Les visiteurs ont besoin de GitHub
et Telegram. Aucun SMS payant ni service de courrier n’est nécessaire.

GitHub gère la visibilité par dépôt. Une branche de présentation dans un
dépôt public laisserait l’historique récupérable. La [séquence UML](inscription.puml)
sépare deux dépôts. La vitrine reçoit uniquement trois README. Les sources,
l’historique, les branches, les tags et les publications restent ensemble
dans le dépôt privé. Le portail ne donne aucun rôle de collaborateur.
Le clonage expose l’historique Git accessible au compte de lecture. En vérifier
le contenu avant la mise en service. Les copies et forks publics existants
restent hors du contrôle du portail. Les licences restent inchangées.

## Déployer sans changer la visibilité

Depuis la racine, utiliser Node.js 24 et Git. Le test utilise SQLite en mémoire,
des fournisseurs simulés, des signatures de test et un vrai clone Git local.

~~~sh
make test-portail
cd portail
npx wrangler@4 login
npx wrangler@4 d1 create uklean
cp wrangler.exemple.toml wrangler.toml
~~~

Utiliser un nouveau Worker dédié. Choisir le sous-domaine dans Workers & Pages.
Renseigner `database_id` et `ORIGINE` dans `wrangler.toml`, par exemple
`https://uklean.exemple.workers.dev` sans barre finale. Pendant la recette
avec le dépôt actuel, régler `SOURCE = "uklean"`. Le fichier local est ignoré par Git.

1. Créer une [application OAuth GitHub](https://github.com/settings/applications/new).
   Indiquer l’origine du portail et le rappel `/retour/github` sur cette origine.
   Reporter le Client ID dans `GH_ID`. Le portail demande uniquement `user:email`
   et exige l’[adresse principale vérifiée](https://docs.github.com/en/rest/users/emails#list-email-addresses-for-the-authenticated-user).
2. Configurer [Telegram Login](https://core.telegram.org/bots/telegram-login)
   dans BotFather. Ajouter l’origine et l’URL complète du rappel `/retour/telegram`.
   Choisir RS256 et reporter le Client ID dans `TG_ID` entre guillemets.
   Utiliser le secret de connexion OIDC, distinct du jeton du bot. Les seules
   permissions demandées sont `openid phone`.
3. Créer un [jeton GitHub à portée fine](https://github.com/settings/personal-access-tokens/new)
   restreint au seul dépôt source, avec `Contents: Read-only` et les métadonnées
   obligatoires. Prévoir son renouvellement avant expiration. Ne donner aucun
   droit d’administration ou d’écriture.

Dans `portail/`, appliquer le schéma et déployer. Le service reste fermé
tant qu’un secret manque. Saisir les trois secrets dans les invites de Wrangler.
Pour la clé de chiffrement, générer 32 octets aléatoires encodés en base64url
sans remplissage. Garder une copie dans un coffre privé. Ne jamais déposer
ces valeurs dans Git, une commande enregistrée en clair ou un journal de CI.

~~~sh
npx wrangler@4 d1 execute uklean --remote --file=schema.sql
npx wrangler@4 deploy
npx wrangler@4 secret put GH_SECRET
npx wrangler@4 secret put TG_SECRET
npx wrangler@4 secret put GH_LECTURE
node -e "console.log(require('node:crypto').randomBytes(32).toString('base64url'))"
npx wrangler@4 secret put CLE
~~~

## Vérifier et basculer

1. Avant tout changement de visibilité, ouvrir le portail dans une fenêtre
   privée. Vérifier les refus anonymes sur `/uklean.zip`, `/uklean-linux-x86_64`
   et `/uklean.git/info/refs?service=git-upload-pack`. Vérifier les deux
   connexions, signer, tester un vrai clone et comparer l’empreinte du
   [binaire](distribution.md). Tester le refus de `git push` et la fermeture.
2. Depuis la racine, générer la vitrine avec la véritable origine.
   `node portail/vitrine.mjs https://uklean.exemple.workers.dev` crée un
   nouveau répertoire `build/vitrine` et refuse un répertoire existant.
   Relire les trois fichiers puis créer un dépôt public **neuf** sous un
   nom temporaire avec ces seuls fichiers et un historique indépendant.
   Aucun miroir du dépôt source ne doit être publié.
3. Une fois la recette réussie, examiner les [effets du passage en privé](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/managing-repository-settings/setting-repository-visibility).
   Rendre le dépôt d’origine privé puis le renommer `uklean-source`.
   Dans `portail/wrangler.toml`, rétablir `SOURCE = "uklean-source"` et
   relancer `npx wrangler@4 deploy` depuis `portail/`. Vérifier la portée
   du jeton après le renommage, puis refaire les tests sur la source privée.
4. Renommer la vitrine publique `uklean`. Cette réutilisation volontaire du nom
   [interrompt les anciennes redirections](https://docs.github.com/en/repositories/creating-and-managing-repositories/renaming-a-repository).
   Mettre à jour les remotes des mainteneurs, les liens de démonstration et
   les intégrations. Les démos hébergées à partir des sources ne pourront
   plus être chargées publiquement. Utiliser l’atelier local après inscription.
5. Contrôler sans session que la vitrine ne contient que les README dans
   toutes ses révisions et que les URL directes de la source privée, du ZIP,
   de la publication et de Git refusent l’accès. Retirer les avis transitoires
   des documents privés après ce contrôle.

## Conservation des données

La session de préparation expire au bout de 15 minutes. Un enregistrement signé
contient le nom déclaré, les identifiants des comptes, les contacts, les dates,
le texte et son empreinte SHA-256. Le contenu est chiffré par AES-GCM.
La base indexe des empreintes distinctes pour le navigateur et Git.
Les jetons OAuth des visiteurs ne sont pas enregistrés. La tâche horaire
efface les inscriptions expirées sans signature et les reçus de plus de
90 jours. Les sauvegardes du fournisseur suivent leur propre calendrier.
Valider la durée, la notice et le canal privé de contact de l’exploitant
avant ouverture. L’opérateur peut révoquer un reçu en mettant `fin` à 0
dans `inscription` pour le numéro `recu` concerné. Une modification du texte
de la déclaration invalide les anciennes sessions.

Les deux téléchargements passent par le portail en flux continu. Le ZIP
GitHub ne contient pas les sous-modules. Pour inclure les dépendances,
utiliser le clone récursif. Pour changer le binaire, mettre à jour ensemble
la version de `portail/distribution.mjs`, le contrôle dans `install-service.sh`,
le test du service et les empreintes documentées.

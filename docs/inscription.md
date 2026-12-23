<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Реєстрація та завантаження uklean

Автор uklean — Dmytro Shytyi

**Стан впровадження.** Портал ще не активовано. Поки репозиторій публічний,
GitHub дозволяє клонувати код і отримувати файли напряму. Посилання на форму
з’явиться в публічному README після підключення сервісів і перевірки доступу.
Не надсилайте особисті дані через Issues або pull requests.

Перед входом прочитайте повідомлення про обробку даних. Пошта та номер
перевіряються без запису їхніх значень у базу. Під час сеансу доступні
завантаження ваших даних у JSON та видалення запису. Вихід теж видаляє
запис із робочої бази. Збережіть свою декларацію до виходу.

1. Увійдіть через GitHub. Потрібна підтверджена основна адреса електронної пошти.
2. Увійдіть у LinkedIn. Цей крок обов’язковий. Додатково можна порівняти
   посилання на профіль LinkedIn із публічними посиланнями вашого GitHub.
   Пошук Google запускається лише після натискання кнопки. Відсутність
   збігу, помилка чи пропуск звірки не обмежують доступ.
3. У Telegram Login дозвольте передати підтверджений номер телефону.
4. Перевірте дані, введіть ім’я та прізвище, підтвердьте згоду й підпишіть декларацію.
5. Завантажте ZIP із гілки main, програму для Linux x86-64 або скопіюйте команду Git.
   Тимчасовий пароль вставляйте лише у відповідь на запит Git.
   На цій же сторінці можна зберегти свою підписану декларацію з датою й номером.

> Я зобов’язуюся використовувати проєкт uklean, його код і результати виключно в позитивних цілях. Я не використовуватиму їх для завдання шкоди людям, порушення їхніх прав або пошкодження чужих систем.

Доступ відкривається автоматично на одну годину. Вихід закриває сесію
для нових завантажень і запитів Git. Повторна реєстрація доступна кожному.
Підпис складається з введеного імені та явної згоди. Ім’я вказує користувач.
Документи, КЕП і контроль SIM-картки через нове SMS не перевіряються.

## Exploitation

Avant toute collecte, suivre la [fiche de protection des données](confidentialite.md).
Compléter les champs publics et documenter la décision avant activation.
Appliquer le schéma à jour qui crée aussi la table `entretien`.
Une purge périodique réussie doit précéder la première inscription.

Le compilateur C17 et Lean restent hors du circuit d’inscription. Le portail
peut fonctionner directement sur Linux avec SQLite, sans compte Cloudflare,
sans Wrangler et sans dépendance npm. Il fonctionne aussi sur Cloudflare
Workers avec une base D1, dans les limites des
[quotas Workers](https://developers.cloudflare.com/workers/platform/limits/)
et [D1](https://developers.cloudflare.com/d1/platform/pricing/). Le domaine
workers.dev évite l’achat d’un domaine. Les visiteurs ont besoin de GitHub,
LinkedIn et Telegram. Aucun SMS payant ni service de courrier n’est nécessaire.

GitHub gère la visibilité par dépôt. Une branche de présentation dans un
dépôt public laisserait l’historique récupérable. La [séquence UML](inscription.puml)
sépare deux dépôts. La vitrine reçoit uniquement trois README et une page HTML statique. Les sources,
l’historique, les branches, les tags et les publications restent ensemble
dans le dépôt privé. Le portail ne donne aucun rôle de collaborateur.
Le clonage expose l’historique Git accessible au compte de lecture. En vérifier
le contenu avant la mise en service. Les copies et forks publics existants
restent hors du contrôle du portail. Les licences restent inchangées.

## Vérifier la vitrine et les formulaires

Le [workflow Portail uklean](../.github/workflows/portail.yml) lance Chrome sur
un serveur HTTPS local avec des comptes et fichiers fictifs. Il vérifie les
cinq écrans à 360 et 1280 pixels, la signature, les téléchargements et le
refus après déconnexion. Les appels aux fournisseurs sont simulés. Le test
ne requiert aucun secret et ne valide pas les comptes de production.

GitHub Actions conserve pendant sept jours les captures dans `uklean-chrome`
et les quatre fichiers de présentation dans `uklean-vitrine`. Par défaut,
`node portail/vitrine.mjs --apercu` crée `build/vitrine-apercu` sans lien
d’inscription. Pour préparer les liens après vérification du portail, lancer
le workflow manuellement avec son origine HTTPS dans le champ `origine`.
Le workflow ne publie rien sur Pages et ne modifie aucun droit d’accès.

L’archive séparée `uklean-worker` contient le module autonome `worker.mjs`,
le schéma D1 et la configuration d’exemple, sans secret. Miniflare teste
ce module avec une base D1 locale, depuis le refus anonyme jusqu’à la
création et la purge d’une inscription fictive. Pour déployer cette archive,
utiliser son répertoire extrait à la place du dossier `portail/` dans la
procédure suivante. Vérifier la révision source du workflow avant utilisation.

Pour reproduire le test avec Chrome et OpenSSL installés, exécuter la commande
d’installation de Playwright Core du workflow depuis la racine, puis
`UKLEAN_CHROME=1 node --test tests/portail.mjs`.

## Héberger le portail sur Linux

Le [paquet autonome et son assistant local](activation.md) permettent une installation
sans connexion à ChatGPT ou Cloudflare. Pour construire et vérifier le paquet,
exécuter `node portail/assembler.mjs uklean-access.mjs` puis `node uklean-access.mjs --test`.
La procédure manuelle ci-dessous reste disponible.

Utiliser Node.js 24 à jour, installé dans `/usr/local/bin` ou `/usr/bin`,
un serveur Linux avec systemd et un domaine HTTPS sous votre contrôle.
Le service écoute seulement sur `127.0.0.1:8787`. Il ne demande aucun
compte chez un hébergeur. Il faut configurer les applications des fournisseurs
d’identité et le jeton de lecture GitHub décrits plus bas.

1. Tester puis installer les modules. Remplacer le domaine par le vôtre.

~~~sh
make test-portail
sudo install -d -m 755 /opt/uklean-portail
sudo install -m 644 portail/*.mjs portail/schema.sql /opt/uklean-portail/
sudo install -m 644 portail/uklean-portail.service /etc/systemd/system/
sudo node /opt/uklean-portail/serveur.mjs --preparer /etc/uklean-portail.env https://uklean.exemple.fr
~~~

2. La préparation affiche les URL de rappel et crée un fichier privé
   avec une clé aléatoire. Elle refuse de remplacer un fichier existant.
   Compléter la notice, les identifiants et les secrets avec `sudoedit /etc/uklean-portail.env`.
   Utiliser les paramètres des fournisseurs indiqués ci-dessous. Conserver
   `SOURCE=uklean` pendant la recette. Garder la clé hors du dépôt et des
   sauvegardes de la base. Sa perte empêche de relire les reçus.
3. Démarrer le service. Un paramètre absent ou un fichier de configuration
   lisible par d’autres utilisateurs empêche le démarrage.

~~~sh
sudo systemctl daemon-reload
sudo systemctl enable --now uklean-portail.service
sudo systemctl status uklean-portail.service
~~~

4. Configurer votre frontal HTTPS en conservant l’en-tête Host. Ne pas
   journaliser les URL de retour, les cookies ou l’en-tête Authorization.
   Exemple pour un site [Caddy](https://caddyserver.com/docs/automatic-https)
   sur ce même serveur, avec le DNS configuré et les ports 80 et 443 ouverts.

~~~caddyfile
uklean.exemple.fr {
    reverse_proxy 127.0.0.1:8787
}
~~~

5. Tester le portail avant d’annoncer le lien. Générer les quatre fichiers
   publics avec `node portail/vitrine.mjs --serveur https://uklean.exemple.fr`.
   Pour un changement de dépôt, adapter `SOURCE` dans le fichier privé puis
   exécuter `sudo systemctl restart uklean-portail`. Le service conserve
   les inscriptions dans `/var/lib/uklean-portail/portail.sqlite` et purge
   les enregistrements expirés au démarrage puis toutes les heures.

## Hébergement facultatif sur Cloudflare

Depuis la racine, utiliser Node.js 24 et Git. Le test utilise SQLite en mémoire
et sur disque, des fournisseurs simulés, des signatures de test et un vrai clone Git local.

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

## Paramètres des fournisseurs

1. Créer une [application OAuth GitHub](https://github.com/settings/applications/new).
   Indiquer l’origine du portail et le rappel `/retour/github` sur cette origine.
   Reporter le Client ID dans `GH_ID`. Le portail demande uniquement `user:email`
   et exige l’[adresse principale vérifiée](https://docs.github.com/en/rest/users/emails#list-email-addresses-for-the-authenticated-user).
2. Activer [Sign In with LinkedIn using OpenID Connect](https://learn.microsoft.com/en-us/linkedin/consumer/integrations/self-serve/sign-in-with-linkedin-v2)
   dans le portail développeur LinkedIn, ajouter le rappel complet `/retour/linkedin`
   et placer le Client ID dans `LI_ID`. Le serveur demande `openid profile`
   et lit `sub` via UserInfo. Il ignore les autres attributs. L’identifiant
   atteste la connexion au compte, sans certifier le nom ni l’URL saisie.
3. Configurer [Telegram Login](https://core.telegram.org/bots/telegram-login)
   dans BotFather. Ajouter l’origine et l’URL complète du rappel `/retour/telegram`.
   Choisir RS256 et reporter le Client ID dans `TG_ID` entre guillemets.
   Utiliser le secret de connexion OIDC, distinct du jeton du bot. Les seules
   permissions demandées sont `openid phone`.
4. Créer un [jeton GitHub à portée fine](https://github.com/settings/personal-access-tokens/new)
   restreint au seul dépôt source, avec `Contents: Read-only` et les métadonnées
   obligatoires. Prévoir son renouvellement avant expiration. Ne donner aucun
   droit d’administration ou d’écriture.

## Finaliser uniquement le déploiement Cloudflare

Dans `portail/`, appliquer le schéma et déployer. Le service reste fermé
tant qu’un secret manque. Saisir les quatre secrets dans les invites de Wrangler.
Pour la clé de chiffrement, générer 32 octets aléatoires encodés en base64url
sans remplissage. Garder une copie dans un coffre privé. Ne jamais déposer
ces valeurs dans Git, une commande enregistrée en clair ou un journal de CI.

~~~sh
npx wrangler@4 d1 execute uklean --remote --file=schema.sql
npx wrangler@4 deploy
npx wrangler@4 secret put GH_SECRET
npx wrangler@4 secret put LI_SECRET
npx wrangler@4 secret put TG_SECRET
npx wrangler@4 secret put GH_LECTURE
node -e "console.log(require('node:crypto').randomBytes(32).toString('base64url'))"
npx wrangler@4 secret put CLE
~~~

## Vérifier et basculer

1. Avant tout changement de visibilité, ouvrir le portail dans une fenêtre
   privée. Vérifier les refus anonymes sur `/uklean.zip`, `/uklean-linux-x86_64`
   et `/uklean.git/info/refs?service=git-upload-pack`. Vérifier les trois
   connexions, signer, tester un vrai clone et comparer l’empreinte du
   [binaire](distribution.md). Tester le refus de `git push` et la fermeture.
2. Depuis la racine, générer la vitrine avec la véritable origine. Pour
   le serveur Linux, utiliser la commande avec `--serveur`. Pour Cloudflare,
   `node portail/vitrine.mjs https://uklean.exemple.workers.dev` crée un
   nouveau répertoire `build/vitrine` et refuse un répertoire existant.
   Relire les quatre fichiers puis créer un dépôt public **neuf** sous un
   nom temporaire avec ces seuls fichiers et un historique indépendant.
   Pour GitHub Pages, choisir la branche principale de cette vitrine et
   son dossier `/docs`. La page `docs/index.html` présente la déclaration
   et ouvre le portail HTTPS. Aucun secret, formulaire de connexion ou
   traitement serveur ne réside dans cette page. La génération peut se
   faire dans le dépôt privé. La publication depuis la vitrine publique
   est compatible avec [GitHub Free](https://docs.github.com/en/pages/getting-started-with-github-pages/what-is-github-pages).
   Aucun miroir du dépôt source ne doit être publié.
3. Une fois la recette réussie, examiner les [effets du passage en privé](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/managing-repository-settings/setting-repository-visibility).
   Rendre le dépôt d’origine privé puis le renommer `uklean-source`.
   Sur Linux, appliquer la procédure ci-dessus. Sur Cloudflare, dans `portail/wrangler.toml`, rétablir `SOURCE = "uklean-source"` et
   relancer `npx wrangler@4 deploy` depuis `portail/`. Vérifier la portée
   du jeton après le renommage, puis refaire les tests sur la source privée.
4. Renommer la vitrine publique `uklean`. Cette réutilisation volontaire du nom
   [interrompt les anciennes redirections](https://docs.github.com/en/repositories/creating-and-managing-repositories/renaming-a-repository).
   Mettre à jour les remotes des mainteneurs, les liens de démonstration et
   les intégrations. Les démos hébergées à partir des sources ne pourront
   plus être chargées publiquement. Utiliser l’atelier local après inscription.
5. Contrôler sans session que la vitrine ne contient que les README et la page statique dans
   toutes ses révisions et que les URL directes de la source privée, du ZIP,
   de la publication et de Git refusent l’accès. Retirer les avis transitoires
   des documents privés après ce contrôle.

## Comparaison facultative

Le serveur compare le chemin du profil LinkedIn avec les [liens publics du compte GitHub](https://docs.github.com/en/rest/users/social-accounts#list-social-accounts-for-a-user)
authentifié. Il ne consulte jamais l’URL saisie et ne conserve ni le lien
ni le résultat. Il ignore les paramètres de suivi et les fragments.
Un clic distinct ouvre une recherche Google dans le navigateur du visiteur
avec le seul chemin canonique du profil. Aucune requête automatique ni analyse
de la page de résultats. L’affichage éventuel d’un aperçu IA dépend de Google.

## Conservation des données

Le profil chiffré contient le compte GitHub, les heures des vérifications et,
après signature, le nom, le texte et les références du reçu. Aucun jeton OAuth,
numéro, courriel ou identifiant LinkedIn ou Telegram n'y est conservé.
La base indexe séparément les empreintes des secrets du navigateur et de Git.
Les droits expirent après 15 minutes de préparation ou une heure après signature.
La sortie ou la suppression efface la ligne. Le traitement horaire supprime
les lignes périmées, même sans visite. Une modification de la notice ou du
texte de la déclaration invalide les autorisations précédentes.
Les sauvegardes et journaux sont à encadrer séparément.

Les deux téléchargements passent par le portail en flux continu. Le ZIP
GitHub ne contient pas les sous-modules. Pour inclure les dépendances,
utiliser le clone récursif. Pour changer le binaire, mettre à jour ensemble
la version de `portail/distribution.mjs`, le contrôle dans `install-service.sh`,
le test du service et les empreintes documentées.

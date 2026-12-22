<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
# Lancer le portail uklean sur son serveur

Auteur — Dmytro Shytyi

Utiliser Linux et une version maintenue de Node.js disposant de SQLite et de
`import.meta.main` (22.18+ sur la branche 22, ou 24.2+). Git et OpenSSL sont
également nécessaires pour les tests. Aucune installation npm, aucun compte
ChatGPT et aucun compte Cloudflare ne sont requis pour ce déploiement.
L’exploitant doit contrôler un domaine HTTPS et les applications d’identité.

## Démarrage

Depuis un dossier contenant le fichier distribué, exécuter les commandes
suivantes sous un compte dédié sans droits d’administration.

~~~sh
node uklean-access.mjs --test
node uklean-access.mjs
~~~

Au premier lancement, ouvrir sur cette machine le lien privé que le terminal
affiche. Il est valable 15 minutes. Sur un serveur distant, utiliser un tunnel
SSH vers le même port local. Garder la même adresse avec 127.0.0.1 et le
fragment du lien. Ne pas exposer ce port ni partager ce lien. La configuration
n’est jamais servie par le domaine public.

1. Indiquer l’origine HTTPS du serveur, sans chemin ni port personnalisé.
   Sélectionner uklean pendant la recette ou uklean-source pour le dépôt déplacé.
   Garder le dépôt public tant que la recette complète n’a pas réussi.
2. Enregistrer les trois URL de rappel affichées dans GitHub OAuth Apps,
   LinkedIn OpenID Connect et Telegram Login. Utiliser RS256 pour Telegram.
   Créer un jeton GitHub limité au seul dépôt avec Contents en lecture seule.
   Ne jamais transmettre de secret dans un chat, une capture ou un argument.
3. Vérifier la nécessité des trois contrôles et les autres éléments de la
   notice avec le responsable de traitement. La fiche de revue se trouve
   dans le formulaire. Laisser le portail fermé si cette revue est incomplète.
4. Le formulaire enregistre les paramètres dans acces.json avec le mode 0600,
   démarre le portail et se ferme. La base SQLite et ce fichier restent dans
   ~/.local/state/uklean-portail (mode 0700) ou le dossier UKLEAN_HOME.
   Exclure ce dossier de Git. Protéger les sauvegardes. Pour changer les
   paramètres, arrêter le service, modifier ce fichier sur le serveur et
   relancer. Garder la valeur CLE générée par le serveur.

## HTTPS

Le mode par défaut écoute uniquement sur 127.0.0.1:8787 et écrit un Caddyfile
s’il n’existe pas. Faire pointer le DNS vers la machine et réserver les ports
80 et 443 pour le frontal. Avec Caddy déjà installé et autorisé à écouter sur
ces ports, lancer dans un autre terminal sous le même compte, après vérification
du fichier et en l’absence d’un autre frontal sur le domaine.

~~~sh
caddy run --config "${UKLEAN_HOME:-$HOME/.local/state/uklean-portail}/Caddyfile"
~~~

Un frontal existant peut acheminer les requêtes vers 127.0.0.1:8787 en
conservant Host, Origin et Authorization. Désactiver la journalisation des
paramètres, des cookies et des secrets. Prévoir des flux Git et ZIP longs.
Garder le port du formulaire de configuration inaccessible depuis Internet.
En cas de changement de domaine, réviser aussi le frontal et les trois rappels.

Pour terminer TLS dans Node avec un certificat existant, définir UKLEAN_CERT
(chaîne complète PEM) et UKLEAN_KEY (clé privée PEM) avant le lancement.
Le service doit pouvoir écouter sur TCP 443 IPv4. Redémarrer après rotation
du certificat. Ne pas exécuter le serveur en root.

## Vérification et exploitation

~~~sh
node uklean-access.mjs --check
~~~

Cette commande vérifie l’adresse en HTTPS, la notice, le refus anonyme des
trois modes de distribution et la destination initiale GitHub. Elle ne suit
aucune redirection, ne teste pas les secrets et ne valide pas le dépôt privé.
Tester dans un navigateur séparé les trois connexions, la signature, les
archives, le clone, la suppression et la révocation. Un dépôt GitHub encore
public reste directement clonable. Une fois la migration contrôlée, vérifier
le refus des accès directs au code privé et aux releases.

Pour le démarrage sans assistant après configuration, exécuter sous le
même compte avec la même valeur de UKLEAN_HOME et un superviseur de service.

~~~sh
node uklean-access.mjs --serve
~~~

Le nettoyage se fait au démarrage puis toutes les heures, même sans visite.
Le service enregistre uniquement les heures de confirmation, le compte GitHub
et les données du reçu, pour la durée de la session. Le test intégré utilise
des comptes simulés et un dépôt Git local temporaire. Il n’existe aucune
option de simulation permettant de télécharger le vrai code.

## Construction depuis le dépôt

~~~sh
node portail/assembler.mjs uklean-access.mjs
node uklean-access.mjs --license
~~~

La construction repose sur une liste explicite de fichiers. Le résultat
n’inclut aucun fichier de configuration local. Utiliser un chemin de sortie
inexistant. Les sources, la licence et les mentions sont dans le paquet.

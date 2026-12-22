// Author : Dmytro Shytyi , date 22:12:2026
// Produire une vitrine sans historique et sans copier le dépôt source.
import {mkdirSync, writeFileSync, readFileSync} from "node:fs";
import {declaration, style} from "./page.mjs";
import {origineValide} from "./origine.mjs";

const autonome = process.argv[2] === "--serveur";
const origine = process.argv[autonome ? 3 : 2];
const apercu = !autonome && origine === "--apercu";
if (!apercu && (!origineValide(origine) || (!autonome && !/^https:\/\/uklean\.[a-z0-9-]+\.workers\.dev$/.test(origine))))
  throw new Error("Indiquer l’origine HTTPS du portail. Pour un domaine personnel, préciser --serveur.");
const dossier = apercu ? "build/vitrine-apercu" : "build/vitrine";
mkdirSync("build", {recursive: true});
mkdirSync(dossier);
const avertissement = {
  "README.md": "Aperçu de la page d’accès. Les inscriptions sont désactivées dans cet aperçu.",
  "README.uk.md": "Попередній перегляд. Реєстрацію в цьому зразку вимкнено.",
  "README.en.md": "Access page preview. Registration is disabled in this preview."
};
const langues = [
  ["README.md", "S’inscrire et télécharger uklean",
    "Confirmez votre adresse avec GitHub, connectez-vous à LinkedIn puis confirmez votre numéro avec Telegram. Signez la déclaration d’usage exclusivement positif avec votre nom complet. L’accès est automatique, sans approbation manuelle.",
    "Le portail propose le clonage Git en lecture seule, une archive ZIP et le binaire Linux x86-64. Le bouton Code de cette page ne récupère que la présentation publique.",
    "Déclaration à signer en ukrainien", "Auteur"],
  ["README.uk.md", "Зареєструватися й завантажити uklean",
    "Підтвердьте пошту через GitHub, увійдіть у LinkedIn і підтвердьте номер через Telegram. Підпишіть декларацію своїм повним ім’ям. Доступ відкриється автоматично для кожного, хто виконає ці кроки.",
    "На порталі можна клонувати код для читання, завантажити ZIP-архів або програму для Linux x86-64. Кнопка Code на цій сторінці завантажує лише публічний опис.",
    "Декларація про використання", "Автор"],
  ["README.en.md", "Register and download uklean",
    "Confirm your email with GitHub, sign in with LinkedIn and confirm your phone number through Telegram. Sign the declaration of exclusively positive use with your full name. Access is automatic for everyone who completes these steps.",
    "The portal offers read-only Git cloning, a ZIP archive and the Linux x86-64 binary. The Code button on this page downloads only the public overview.",
    "Declaration to sign in Ukrainian", "Author"]
];

for (const [fichier, titre, invitation, contenu, sousTitre, auteur] of langues) {
  const source = readFileSync(fichier, "utf8");
  const resume = source.split("\n# uklean\n\n")[1]?.split("\n\n")[0];
  if (!resume || /[[\]<>`]|https?:/.test(resume)) throw new Error("Vérifier le résumé public.");
  const confidentialite = {"README.md": "Confidentialité et mentions légales",
    "README.uk.md": "Приватність і правова інформація", "README.en.md": "Privacy and legal information"};
  const lignes = [
    "<!-- Author : Dmytro Shytyi , date 22:12:2026 -->",
    "[Українська](README.uk.md) | [Français](README.md) | [English](README.en.md)",
    "# uklean", resume, auteur + " — Dmytro Shytyi",
    apercu ? "**" + avertissement[fichier] + "**" : "## [" + titre + "](" + origine + "/)\n\n[" + confidentialite[fichier] + "](" + origine + "/confidentialite)",
    invitation, contenu, "## " + sousTitre, "> " + declaration + "\n"
  ];
  writeFileSync(dossier + "/" + fichier, lignes.join("\n\n"), {flag: "wx"});
}

// GitHub Pages sert ce fichier seul. L'authentification reste sur le portail.
mkdirSync(dossier + "/docs");
writeFileSync(dossier + "/docs/index.html", `<!-- Author : Dmytro Shytyi , date 22:12:2026 -->
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="author" content="Dmytro Shytyi">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="referrer" content="no-referrer">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<title>uklean · Доступ до проєкту</title><style>${style}</style>
<main><header>uklean<a href="https://github.com/dmytroshytyi/uklean">README на GitHub</a></header>
<h1>Доступ до проєкту</h1>
<p>uklean аналізує український текст і перевіряє формальні твердження за допомогою Lean 4.</p>
<p>${langues[1][2]}</p>
<h2>Декларація про використання</h2><blockquote>${declaration}</blockquote>
${apercu ? '<p role="status"><strong>' + avertissement["README.uk.md"] + '</strong></p>'
    : '<a class="action" href="' + origine + '/">Перейти до реєстрації</a><p><a href="' + origine + '/confidentialite">Приватність і правова інформація</a></p>'}
<p>Після підписання можна клонувати код для читання, завантажити ZIP-архів або програму для Linux x86-64.</p>
<footer>uklean | Автор — Dmytro Shytyi</footer></main></html>
`, {flag: "wx"});

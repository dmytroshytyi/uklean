// Author : Dmytro Shytyi , date 22:12:2026
// Produire une vitrine sans historique et sans copier le dépôt source.
import {mkdirSync, writeFileSync, readFileSync} from "node:fs";
import {declaration} from "./page.mjs";

const origine = process.argv[2];
if (!/^https:\/\/uklean\.[a-z0-9-]+\.workers\.dev$/.test(origine))
  throw new Error("Indiquer l’origine HTTPS du portail uklean sur workers.dev, sans barre finale.");
const dossier = "build/vitrine";
mkdirSync("build", {recursive: true});
mkdirSync(dossier);
const langues = [
  ["README.md", "S’inscrire et télécharger uklean",
    "Confirmez votre adresse avec GitHub et votre numéro de téléphone avec Telegram. Signez la déclaration d’usage exclusivement positif avec votre nom complet. L’accès est automatique, sans approbation manuelle.",
    "Le portail propose le clonage Git en lecture seule, une archive ZIP et le binaire Linux x86-64. Le bouton Code de cette page ne récupère que la présentation publique.",
    "Déclaration à signer en ukrainien"],
  ["README.uk.md", "Зареєструватися й завантажити uklean",
    "Підтвердьте пошту через GitHub, а мобільний номер через Telegram. Підпишіть декларацію своїм повним ім’ям. Доступ відкриється автоматично для кожного, хто виконає ці кроки.",
    "На порталі можна клонувати код для читання, завантажити ZIP-архів або програму для Linux x86-64. Кнопка Code на цій сторінці завантажує лише публічний опис.",
    "Декларація про використання"],
  ["README.en.md", "Register and download uklean",
    "Confirm your email with GitHub and your phone number with Telegram. Sign the declaration of exclusively positive use with your full name. Access is automatic for everyone who completes these steps.",
    "The portal offers read-only Git cloning, a ZIP archive and the Linux x86-64 binary. The Code button on this page downloads only the public overview.",
    "Declaration to sign in Ukrainian"]
];

for (const [fichier, titre, invitation, contenu, sousTitre] of langues) {
  const source = readFileSync(fichier, "utf8");
  const resume = source.split("\n# uklean\n\n")[1]?.split("\n\n")[0];
  if (!resume || /[[\]<>`]|https?:/.test(resume)) throw new Error("Vérifier le résumé public.");
  const lignes = [
    "<!-- Author : Dmytro Shytyi , date 22:12:2026 -->",
    "[Українська](README.uk.md) | [Français](README.md) | [English](README.en.md)",
    "# uklean", resume, "## [" + titre + "](" + origine + "/)", invitation, contenu,
    "## " + sousTitre, "> " + declaration, "Dmytro Shytyi · uklean\n"
  ];
  writeFileSync(dossier + "/" + fichier, lignes.join("\n\n"), {flag: "wx"});
}

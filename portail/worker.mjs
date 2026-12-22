// Author : Dmytro Shytyi , date 22:12:2026
import {depart, retour, ouvrir, sceller, empreinte, hasard, Refus, exiger} from "./identite.mjs";
import {git, fichier, fichiers, lireMotDePasse, reponse} from "./distribution.mjs";
import {comparer} from "./linkedin.mjs";
import {page, erreur, declaration} from "./page.mjs";

const session = "__Host-uklean", parcours = "__Host-parcours";
const duree = 3600, attente = 900, conservation = 90 * 86400;
const motDePasse = jeton => empreinte("git/" + jeton);

function lireCookie(requete, nom) {
  const valeurs = (requete.headers.get("Cookie") || "").split(/;\s*/);
  const valeur = valeurs.find(c => c.startsWith(nom + "="))?.slice(nom.length + 1);
  return /^[\w-]{43}$/.test(valeur ?? "") ? valeur : "";
}

function rediriger(url, nom, valeur, validite) {
  const r = reponse(null, 303, {Location: url});
  r.headers.append("Set-Cookie",
    `${nom}=${valeur}; Path=/; Secure; HttpOnly; SameSite=Lax; Max-Age=${validite}`);
  if (nom === session)
    r.headers.append("Set-Cookie", parcours + "=; Path=/; Secure; HttpOnly; SameSite=Lax; Max-Age=0");
  return r;
}

function unique(resultat) {
  exiger(resultat.meta.changes === 1, "Цей крок уже завершений або час вичерпано.");
}

async function formulaire(requete) {
  const taille = Number(requete.headers.get("Content-Length"));
  exiger(taille > 0 && taille <= 4096 &&
    requete.headers.get("Content-Type")?.split(";")[0] === "application/x-www-form-urlencoded");
  return new URLSearchParams(await requete.text());
}

async function signer(env, requete, ligne, id, jeton, version, t) {
  exiger(ligne?.etape === 3, "Підтвердьте пошту, обліковий запис LinkedIn та мобільний номер.");
  const champs = await formulaire(requete);
  exiger(champs.get("version") === version && champs.get("accord") === "oui",
    "Прочитайте та прийміть чинну декларацію.");
  const nom = (champs.get("nom") || "").normalize("NFC").trim().replace(/\s+/gu, " ");
  exiger(nom.length >= 2 && nom.length <= 120 && /^\p{L}[\p{L}\p{M} ’ʼ'.·-]*$/u.test(nom),
    "Уведіть своє повне ім’я для підпису.");
  const p = await ouvrir(env.CLE, ligne.profil);
  exiger(p.id === id && p.github && p.email && p.linkedin && p.telegram && p.numero);
  const recu = crypto.randomUUID();
  const profil = await sceller(env.CLE, {...p, nom, declaration, version, recu, signe: t});
  const git = await empreinte(await motDePasse(jeton));
  // Une seule écriture atomique conserve la signature et ouvre les deux accès.
  unique(await env.DB.prepare(`UPDATE inscription SET etape=4,profil=?,fin=?,purge=?,git=?,recu=?
    WHERE id=? AND etape=3 AND fin>? AND version=?`)
    .bind(profil, t+duree, t+conservation, git, recu, id, t, version).run());
  return rediriger("/", session, jeton, duree);
}

async function traiter(requete, env) {
  const url = new URL(requete.url);
  if (!env.DB || ![env.GH_ID, env.GH_SECRET, env.LI_ID, env.LI_SECRET, env.TG_ID, env.TG_SECRET, env.GH_LECTURE, env.CLE].every(Boolean)
      || !/^[\w-]{43}$/.test(env.CLE) || url.origin !== env.ORIGINE || url.protocol !== "https:")
    return erreur("Сервіс реєстрації ще не налаштовано.", 503);
  const chemin = url.pathname, methode = requete.method;
  const t = Math.floor(Date.now()/1000);
  const version = await empreinte(declaration);
  if (chemin.startsWith("/uklean.git/")) {
    const mot = lireMotDePasse(requete);
    if (!mot || !await env.DB.prepare(`SELECT 1 FROM inscription WHERE git=? AND etape=4
      AND fin>? AND version=?`).bind(await empreinte(mot), t, version).first())
      return reponse("Потрібен тимчасовий пароль.", 401, {"WWW-Authenticate": 'Basic realm="uklean"'});
    return git(env, url, requete);
  }

  if (methode === "POST") exiger(requete.headers.get("Origin") === env.ORIGINE);
  const jeton = lireCookie(requete, session);
  const id = jeton && await empreinte(jeton);
  const ligne = id ? await env.DB.prepare(`SELECT etape,fin,profil,recu FROM inscription
    WHERE id=? AND fin>? AND version=?`).bind(id, t, version).first() : null;

  if (methode === "GET" && fichiers.has(chemin)) {
    exiger(ligne?.etape === 4, "Спочатку зареєструйтеся й підпишіть декларацію.");
    return fichier(env, chemin);
  }
  if (methode === "GET" && chemin === "/declaration.txt") {
    exiger(ligne?.etape === 4);
    const p = await ouvrir(env.CLE, ligne.profil);
    exiger(p.id === id && p.recu === ligne.recu && p.version === version);
    const document = ["uklean · Декларація про використання", "Автор програми uklean — Dmytro Shytyi", "", p.declaration, "",
      "Підпис  " + p.nom, "GitHub  @" + p.compte, "LinkedIn  " + p.linkedin, "Пошта  " + p.email, "Телефон  " + p.numero,
      "Час  " + new Date(p.signe * 1000).toISOString(), "Номер  " + p.recu,
      "SHA-256 (base64url)  " + p.version, ""].join("\n");
    return reponse(document, 200, {"Content-Type": "text/plain; charset=utf-8",
      "Content-Disposition": 'attachment; filename="uklean-declaration.txt"'});
  }
  if (methode === "POST" && chemin === "/sortir") {
    if (id) await env.DB.prepare("UPDATE inscription SET fin=0 WHERE id=?").bind(id).run();
    return rediriger("/", session, "", 0);
  }
  if (methode === "POST" && chemin === "/comparer") {
    exiger(ligne?.etape === 2);
    const p = await ouvrir(env.CLE, ligne.profil);
    exiger(p.id === id);
    const champs = await formulaire(requete);
    const comparaison = await comparer(p.compte, champs.get("profil"));
    return page(env.ORIGINE, version, 2, {...p, comparaison});
  }
  if (methode === "POST" && chemin === "/signer")
    return signer(env, requete, ligne, id, jeton, version, t);

  const route = /^\/(entree|retour)\/(github|linkedin|telegram)$/.exec(chemin);
  if (route) {
    const service = route[2];
    const etape = {github: 0, linkedin: 1, telegram: 2}[service];
    exiger((ligne?.etape ?? 0) === etape,
      "Перевірте поточний етап реєстрації.");
    if (route[1] === "entree" && methode === "POST") {
      const verifier = hasard();
      return rediriger(await depart(env, service, jeton, verifier), parcours, verifier, 600);
    }
    exiger(route[1] === "retour" && methode === "GET");
    const donnees = await retour(env, service, jeton, lireCookie(requete, parcours), url.searchParams, t);
    if (service === "github") {
      const nouveau = hasard(), cle = await empreinte(nouveau);
      const profil = await sceller(env.CLE, {...donnees, id: cle, courrielConfirme: t});
      await env.DB.prepare(`INSERT INTO inscription(id,etape,version,fin,purge,profil)
                            VALUES (?,1,?,?,?,?)`).bind(cle, version, t+attente, t+attente, profil).run();
      return rediriger("/", session, nouveau, attente);
    }
    const p = await ouvrir(env.CLE, ligne.profil);
    exiger(p.id === id);
    const date = service === "linkedin" ? "linkedinConfirme" : "numeroConfirme";
    const profil = await sceller(env.CLE, {...p, ...donnees, [date]: t});
    unique(await env.DB.prepare(`UPDATE inscription SET etape=etape+1,profil=?
      WHERE id=? AND etape=? AND fin>? AND version=?`).bind(profil, id, etape, t, version).run());
    return rediriger("/", parcours, "", 0);
  }
  if (methode === "GET" && chemin === "/") {
    if (!ligne) return page(env.ORIGINE, version);
    if (ligne.etape === 4) return page(env.ORIGINE, version, 4, {},
      {fin: ligne.fin, mot: await motDePasse(jeton), recu: ligne.recu});
    return page(env.ORIGINE, version, ligne.etape, await ouvrir(env.CLE, ligne.profil));
  }
  return reponse("Сторінку не знайдено.", 404);
}

export default {
  async fetch(requete, env) {
    try {
      return await traiter(requete, env);
    } catch (e) {
      if (e instanceof Refus) return erreur(e.message, 403);
      return erreur("Сервіс тимчасово недоступний. Спробуйте пізніше.", 503);
    }
  },
  async scheduled(_evenement, env) {
    await env.DB.prepare("DELETE FROM inscription WHERE purge<=?")
      .bind(Math.floor(Date.now()/1000)).run();
  }
};

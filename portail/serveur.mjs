// Author : Dmytro Shytyi , date 22:12:2026
// Point d'entrée Linux. Le frontal HTTPS doit transmettre l'hôte d'origine.
import {createServer} from "node:http";
import {DatabaseSync} from "node:sqlite";
import {readFileSync, statSync, writeFileSync} from "node:fs";
import {parseEnv} from "node:util";
import {pipeline} from "node:stream/promises";
import service from "./worker.mjs";
import {champsPublics, noticePrete} from "./confidentialite.mjs";
import {hasard} from "./identite.mjs";
import {origineValide} from "./origine.mjs";

export function baseLocale(fichier) {
  const sql = new DatabaseSync(fichier, {timeout: 3000});
  sql.exec("PRAGMA secure_delete=ON");
  sql.exec(readFileSync(new URL("./schema.sql", import.meta.url), "utf8"));
  return {
    prepare(texte) {
      const requete = sql.prepare(texte);
      return {bind: (...params) => ({
        first: () => requete.get(...params),
        run: () => ({meta: requete.run(...params)})
      })};
    },
    close: () => sql.close()
  };
}

export function serveurLocal(env) {
  const hote = new URL(env.ORIGINE).host;
  return createServer({headersTimeout: 10000, requestTimeout: 60000}, async (req, res) => {
    try {
      if (req.headers.host !== hote || !/^\/(?![\/\\])/.test(req.url)) return res.writeHead(400).end();
      if (req.method !== "GET" && req.method !== "POST") return res.writeHead(405).end();
      const requete = new Request(env.ORIGINE + req.url, {
        method: req.method, headers: req.headers, duplex: "half",
        body: req.method === "POST" ? req : null
      });
      const resultat = await service.fetch(requete, env);
      const entetes = Object.fromEntries(resultat.headers);
      if (resultat.headers.has("Set-Cookie")) entetes["set-cookie"] = resultat.headers.getSetCookie();
      res.writeHead(resultat.status, entetes);
      if (resultat.body) await pipeline(resultat.body, res);
      else res.end();
    } catch {
      // Ne pas inscrire d'URL de rappel, d'en-tête ou de contact dans le journal.
      if (res.headersSent) res.destroy();
      else res.writeHead(503, {"Cache-Control": "no-store"}).end();
    }
  });
}

export function configurer(fichier, origine) {
  if (!origineValide(origine)) throw new Error("Indiquer une origine HTTPS sans barre finale.");
  const lignes = ["# uklean | Auteur — Dmytro Shytyi", "ORIGINE=" + origine, "SOURCE=uklean",
    "CLE=" + hasard(), "GH_ID=", "GH_SECRET=", "LI_ID=", "LI_SECRET=", "TG_ID=", "TG_SECRET=", "GH_LECTURE=",
    ...champsPublics.map(nom => nom + "="), "VALIDATION_RGPD=", ""];
  writeFileSync(fichier, lignes.join("\n"), {mode: 0o600, flag: "wx"});
  for (const nom of ["github", "linkedin", "telegram"]) console.log(origine + "/retour/" + nom);
}

export function configuration(fichier) {
  const info = statSync(fichier);
  if (!info.isFile() || (info.mode & 0o077)) throw new Error("Protéger la configuration avec chmod 600.");
  const env = parseEnv(readFileSync(fichier, "utf8"));
  if (!origineValide(env.ORIGINE) || !["uklean", "uklean-source"].includes(env.SOURCE))
    throw new Error("Vérifier ORIGINE et SOURCE.");
  for (const cle of ["GH_ID", "GH_SECRET", "LI_ID", "LI_SECRET", "TG_ID", "TG_SECRET", "GH_LECTURE"])
    if (!env[cle]?.trim()) throw new Error("Paramètre manquant : " + cle);
  if (!/^[\w-]{43}$/.test(env.CLE) || !/^\d+$/.test(env.TG_ID))
    throw new Error("Vérifier CLE et TG_ID.");
  if (!noticePrete(env)) throw new Error("Compléter la notice et la revue RGPD.");
  return env;
}

export async function demarrer(env, fichier, port = 8787) {
  const DB = baseLocale(fichier);
  const ressources = {...env, DB};
  const purger = () => service.scheduled(null, ressources);
  const serveur = serveurLocal(ressources);
  try {
    await purger();
    await new Promise((ok, erreur) => {
      serveur.once("error", erreur);
      serveur.listen(port, "127.0.0.1", ok);
    });
  } catch (e) {
    DB.close();
    throw e;
  }
  const tache = setInterval(() => purger().catch(() => {
    console.error("Échec du nettoyage horaire des inscriptions.");
  }), 3600000);
  serveur.once("close", () => { clearInterval(tache); DB.close(); });
  return serveur;
}

if (import.meta.main) {
  process.umask(0o077);
  const [commande, fichier, argument] = process.argv.slice(2);
  console.log("uklean | Auteur — Dmytro Shytyi");
  if (commande === "--preparer" && fichier && argument) configurer(fichier, argument);
  else if (commande === "--servir" && fichier && argument) {
    const serveur = await demarrer(configuration(fichier), argument);
    for (const signal of ["SIGINT", "SIGTERM"]) process.once(signal, () => serveur.close());
    console.log("Portail en écoute sur 127.0.0.1:8787.");
  } else {
    console.error("Usage : node serveur.mjs --preparer fichier.env https://portail.exemple.fr | --servir fichier.env base.sqlite");
    process.exitCode = 1;
  }
}

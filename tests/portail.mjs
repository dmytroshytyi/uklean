// Author : Dmytro Shytyi , date 22:12:2026
// Les services externes sont simulés. Le client et le serveur Git sont réels.
import assert from "node:assert/strict";
import {DatabaseSync} from "node:sqlite";
import {request} from "node:http";
import {execFile, execFileSync} from "node:child_process";
import {readFileSync, mkdtempSync, rmSync, writeFileSync, copyFileSync, readdirSync, chmodSync, statSync} from "node:fs";
import {tmpdir} from "node:os";
import {join} from "node:path";
import {promisify} from "node:util";
import {generateKeyPairSync, sign} from "node:crypto";
import {test} from "node:test";
import {noticeTest} from "./portail-notice.mjs";
import service from "../portail/worker.mjs";
import {empreinte, hasard, ouvrir} from "../portail/identite.mjs";
import {profilLinkedIn} from "../portail/linkedin.mjs";
import {declaration} from "../portail/page.mjs";
import {configuration, demarrer, serveurLocal} from "../portail/serveur.mjs";

const origine = "https://uklean.example";
const {privateKey, publicKey} = generateKeyPairSync("rsa", {modulusLength: 2048});
const cle = {...publicKey.export({format: "jwk"}), alg: "RS256", kid: "local"};
const encoder = o => Buffer.from(JSON.stringify(o)).toString("base64url");
const maintenant = Math.floor(Date.now()/1000);
const binaire = "/uklean-linux-x86_64";
const infos = "/uklean.git/info/refs?service=git-upload-pack";

function contexte(t, site = origine) {
  const sql = new DatabaseSync(":memory:");
  sql.exec(readFileSync("portail/schema.sql", "utf8"));
  t.after(() => sql.close());
  const DB = {prepare: s => ({bind: (...params) => ({
    first: () => sql.prepare(s).get(...params),
    run: () => ({meta: sql.prepare(s).run(...params)})
  })})};
  sql.prepare("INSERT INTO entretien VALUES ('inscription',?)").run(maintenant);
  const env = {...noticeTest, DB, ORIGINE: site, GH_ID: "gh", GH_SECRET: hasard(), LI_ID: "li", LI_SECRET: hasard(), TG_ID: "42",
    TG_SECRET: hasard(), CLE: hasard(), GH_LECTURE: hasard()};
  const cookies = new Map();
  const options = {membre: "li-123", liens: [], verifie: true, erreurs: [], claims: {}, git: null};
  const profil = {iss: "https://oauth.telegram.org", aud: "42", sub: "7", phone_number: "380500000001", phone_number_verified: true,
    exp: maintenant+3600, iat: maintenant};
  async function fournisseur(url, {headers, body, method, redirect}) {
    assert.equal(redirect, "manual");
    const {hostname, pathname} = new URL(url);
    if (url === "https://github.com/login/oauth/access_token") {
      assert.equal(body.get("client_secret"), env.GH_SECRET);
      assert.equal(await empreinte(body.get("code_verifier")), options.defi);
      return Response.json({access_token: "visiteur"});
    }
    if (url === "https://www.linkedin.com/oauth/v2/accessToken") {
      assert.equal(body.get("client_id"), "li");
      assert.equal(body.get("client_secret"), env.LI_SECRET);
      assert.equal(body.get("redirect_uri"), site + "/retour/linkedin");
      assert.equal(body.get("grant_type"), "authorization_code");
      return Response.json({access_token: "membre"});
    }
    if (url === "https://api.linkedin.com/v2/userinfo") {
      assert.equal(headers.Authorization, "Bearer membre");
      return Response.json({sub: options.membre});
    }
    if (url === "https://api.github.com/users/test-uklean/social_accounts") {
      assert.equal(headers.Authorization, undefined);
      assert.equal(body, undefined);
      return options.liens ? Response.json(options.liens) : new Response(null, {status: 429});
    }
    if (url === "https://oauth.telegram.org/token") {
      assert.equal(headers.Authorization, "Basic " + btoa("42:" + env.TG_SECRET));
      assert.equal(await empreinte(body.get("code_verifier")), options.defi);
      const texte = encoder({alg: "RS256", kid: cle.kid}) + "." + encoder({...profil, ...options.claims});
      const signature = sign("sha256", Buffer.from(texte), privateKey).toString("base64url");
      return Response.json({id_token: texte + "." + (options.faux ? "AAAA" : signature)});
    }
    if (url === "https://oauth.telegram.org/.well-known/jwks.json") return Response.json({keys: [cle]});
    if (hostname === "api.github.com" && pathname.startsWith("/user")) {
      assert.equal(headers.Authorization, "Bearer visiteur");
      return Response.json(pathname === "/user" ? {id: 55, login: "test-uklean"}
        : [{email: "a@example.org", primary: true, verified: options.verifie}]);
    }
    assert.equal(headers.Cookie, undefined);
    if (hostname === "github.com") {
      assert.equal(headers.Authorization, "Basic " + btoa("x-access-token:" + env.GH_LECTURE));
      return options.git(url, headers, method, body);
    }
    if (hostname === "api.github.com") {
      assert.equal(headers.Authorization, "Bearer " + env.GH_LECTURE);
      const chemin = "/repos/dmytroshytyi/uklean-source";
      if (pathname === chemin + "/releases/tags/v0.1.1")
        return Response.json({assets: [{id: 6, state: "uploaded", name: binaire.slice(1)}]});
      assert.ok([chemin + "/releases/assets/6", chemin + "/zipball/main"].includes(pathname));
      const hote = pathname.endsWith("main") ? "codeload.github.com" : "release-assets.githubusercontent.com";
      return Response.redirect("https://" + (options.intrus || hote) + "/prive");
    }
    assert.ok(["codeload.github.com", "release-assets.githubusercontent.com"].includes(hostname));
    assert.equal(headers.Authorization, undefined);
    return new Response(hostname.startsWith("codeload") ? "ZIP" : "ELF");
  }
  t.mock.method(globalThis, "fetch", async (...args) => {
    try { return await fournisseur(...args); }
    catch (e) { options.erreurs.push(e); throw e; }
  });
  t.after(() => assert.deepEqual(options.erreurs, []));
  async function appel(chemin, champs, entetes = {}) {
    const headers = {Cookie: [...cookies].map(([k,v]) => k+"="+v).join("; "), ...entetes};
    const body = champs && new URLSearchParams(champs).toString();
    if (champs) {
      headers.Origin ??= origine;
      headers["Content-Type"] = "application/x-www-form-urlencoded";
      headers["Content-Length"] = String(body.length);
    }
    const r = options.transport ? await options.transport(chemin, headers, body) : await service.fetch(new Request(origine + chemin, {
      method: champs ? "POST" : "GET", headers, body}), env);
    assert.match(r.headers.get("Cache-Control"), /no-store/);
    for (const c of r.headers.getSetCookie()) {
      assert.match(c, /Secure; HttpOnly; SameSite=Lax/);
      const [k,v] = c.split(";")[0].split("=");
      if (v) cookies.set(k,v);
      else cookies.delete(k);
    }
    return r;
  }
  async function identite(nom, valide = true) {
    const r = await appel("/entree/" + nom, {});
    assert.equal(r.status, 303);
    const params = new URL(r.headers.get("Location")).searchParams;
    assert.equal(params.get("scope"), {github: "user:email", linkedin: "openid profile", telegram: "openid phone"}[nom]);
    assert.equal(params.get("redirect_uri"), origine + "/retour/" + nom);
    if (nom !== "linkedin") assert.equal(params.get("code_challenge_method"), "S256");
    options.defi = params.get("code_challenge");
    const etat = valide ? params.get("state") : "autre";
    return (await appel("/retour/" + nom + "?code=code&state=" + etat)).status;
  }
  return {sql, env, appel, identite, options, cookies};
}

const accord = {version: await empreinte(declaration), nom: "Марія Коваль", accord: "oui"};

test("Aucune autorisation par défaut, même en cas de configuration absente", async t => {
  const {appel, env} = contexte(t);
  const accueil = await appel("/");
  assert.match(await accueil.text(), /Увійти через GitHub/);
  assert.equal(accueil.headers.get("Referrer-Policy"), "same-origin");
  assert.equal((await appel("/entree/github", {}, {Origin: "null"})).status, 403);
  assert.equal((await appel(infos)).status, 401);
  assert.equal((await appel("/entree/github", {}, {Origin: "https://autre.example"})).status, 403);
  for (const url of [binaire, "/uklean.zip", "/declaration.txt", "/retour/telegram?code=x"])
    assert.equal((await appel(url)).status, 403);
  assert.equal((await appel("/signer", accord)).status, 403);
  delete env.GH_LECTURE;
  assert.equal((await appel("/")).status, 503);
});

test("Courriel, liaison au navigateur, signature Telegram et numéro obligatoires", async t => {
  const {appel, identite, options} = contexte(t);
  assert.equal(await identite("github", false), 403);
  options.verifie = false;
  assert.equal(await identite("github"), 403);
  options.verifie = true;
  assert.equal(await identite("github"), 303);
  assert.equal((await appel("/signer", accord)).status, 403);
  assert.equal((await appel("/entree/telegram", {})).status, 403);
  assert.equal((await appel("/comparer", {profil: "test"})).status, 403);
  assert.equal(await identite("linkedin", false), 403);
  options.membre = "";
  assert.equal(await identite("linkedin"), 403);
  options.membre = "li-123";
  assert.equal(await identite("linkedin"), 303);
  assert.equal((await appel("/signer", accord)).status, 403);
  assert.equal(await identite("telegram", false), 403);
  options.faux = true;
  assert.equal(await identite("telegram"), 403);
  options.faux = false;
  for (const claims of [{iss: "autre"}, {aud: "43"}, {exp: 1}, {phone_number: undefined},
      {phone_number_verified: false}, {phone_number_verified: undefined}, {phone_number_verified: "true"},
      {iat: maintenant+800}]) {
    options.claims = claims;
    assert.equal(await identite("telegram"), 403);
  }
  assert.equal((await appel("/uklean.zip")).status, 403);
});

async function inscrire(ctx) {
  const {appel, identite} = ctx;
  assert.equal(await identite("github"), 303);
  assert.equal(await identite("linkedin"), 303);
  assert.equal(await identite("telegram"), 303);
  assert.match(await (await appel("/")).text(), /Декларація про використання/);
  assert.equal((await appel("/uklean.zip")).status, 403);
  for (const faute of [{version: "ancienne"}, {nom: " "}, {accord: "non"}, {nom: "<script>"}])
    assert.equal((await appel("/signer", {...accord, ...faute})).status, 403);
  const essais = await Promise.all([appel("/signer", accord), appel("/signer", accord)]);
  assert.deepEqual(essais.map(r => r.status).sort(), [303, 403]);
  const html = await (await appel("/")).text();
  assert.ok(html.includes("Автор — Dmytro Shytyi"));
  assert.ok(!html.includes(ctx.env.GH_LECTURE));
  const mot = /<pre>([\w-]{43})<\/pre>/.exec(html)[1];
  return "Basic " + btoa("uklean:" + mot);
}

test("Preuve chiffrée, archives sans fuite de jeton, expiration, purge et déconnexion", async t => {
  const ctx = contexte(t);
  const {appel, env, sql, options} = ctx;
  const Authorization = await inscrire(ctx);
  const ligne = sql.prepare("SELECT * FROM inscription").get();
  assert.ok(!JSON.stringify(ligne).includes("380500000001"));
  const preuve = await ouvrir(env.CLE, ligne.profil);
  assert.equal(preuve.nom, accord.nom);
  assert.ok(preuve.linkedinConfirme && preuve.courrielConfirme && preuve.numeroConfirme);
  for (const champ of ["email", "numero", "telegram", "linkedin", "github"]) assert.ok(!(champ in preuve));
  assert.equal(ligne.purge, ligne.fin);
  assert.equal(ligne.fin, preuve.signe + 3600);
  assert.equal(preuve.declaration, declaration);
  assert.equal(preuve.recu, ligne.recu);
  const recu = await (await appel("/declaration.txt")).text();
  assert.ok(recu.includes("Автор програми uklean — Dmytro Shytyi"));
  for (const valeur of [accord.nom, declaration, accord.version, ligne.recu]) assert.ok(recu.includes(valeur));
  assert.equal((await appel("/declaration.txt", undefined, {Cookie: ""})).status, 403);
  for (const [url, type] of [["/uklean.zip","ZIP"], [binaire,"ELF"]]) {
    const r = await appel(url);
    assert.equal(r.status, 200);
    assert.equal(r.headers.get("Location"), null);
    assert.equal(await r.text(), type);
  }
  options.intrus = "autre.example";
  assert.equal((await appel("/uklean.zip")).status, 502);
  sql.exec("UPDATE inscription SET fin=1");
  assert.equal((await appel(binaire)).status, 403);
  assert.equal((await appel(infos, undefined, {Authorization})).status, 401);
  sql.prepare("UPDATE inscription SET fin=?").run(ligne.fin);
  await appel("/sortir", {});
  assert.equal((await appel(infos, undefined, {Authorization})).status, 401);
  assert.equal(sql.prepare("SELECT count(*) n FROM inscription").get().n, 0);
});

test("Notice préalable, maintenance et tâche de purge obligatoire", async t => {
  const {appel, env, sql, identite} = contexte(t);
  env.RESPONSABLE = "<b>Essai</b>";
  const notice = await appel("/confidentialite");
  assert.equal(notice.status, 200);
  assert.equal(notice.headers.has("Set-Cookie"), false);
  const html = await notice.text();
  assert.ok(html.includes("&lt;b&gt;Essai&lt;/b&gt;") && html.includes("mailto:droits@example.org"));
  assert.ok(html.includes("CNIL") && !html.includes(env.CLE));
  for (const cle of Object.keys(noticeTest)) {
    const avant = env[cle];
    env[cle] = "";
    assert.equal((await appel("/entree/github", {})).status, 503);
    assert.equal((await appel("/retour/github?code=essai")).status, 503);
    env[cle] = avant;
  }
  env.CONTACT_RGPD = "x?body=bonjour@example.org";
  assert.equal((await appel("/")).status, 503);
  env.CONTACT_RGPD = noticeTest.CONTACT_RGPD;
  sql.exec("UPDATE entretien SET derniere_purge=1");
  assert.equal((await appel("/entree/github", {})).status, 503);
  sql.exec("DELETE FROM entretien");
  assert.equal((await appel("/entree/github", {})).status, 503);
  await service.scheduled(null, env);
  assert.equal(await identite("github"), 303);
  const ligne = sql.prepare("SELECT * FROM inscription").get();
  const profil = await ouvrir(env.CLE, ligne.profil);
  assert.deepEqual(Object.keys(profil).sort(), ["compte","courrielConfirme","id"]);
  assert.equal(ligne.fin, profil.courrielConfirme + 900);
  assert.equal(ligne.purge, ligne.fin);
  assert.equal((await (await appel("/mes-donnees.json")).json()).step, 1);
  sql.exec("UPDATE inscription SET fin=1");
  assert.equal((await appel("/mes-donnees.json")).status, 403);
  await service.scheduled(null, env);
  assert.equal(sql.prepare("SELECT count(*) n FROM inscription").get().n, 0);
});

test("Copie limitée à la session, effacement et révocation immédiate du clone", async t => {
  const ctx = contexte(t);
  const {appel, env, sql, cookies} = ctx;
  const Authorization = await inscrire(ctx);
  const ancien = [...cookies].map(([k,v]) => k+"="+v).join("; ");
  const ligne = sql.prepare("SELECT * FROM inscription").get();
  assert.equal((await appel("/mes-donnees.json", undefined, {Cookie:""})).status, 403);
  const reponse = await appel("/mes-donnees.json");
  assert.match(reponse.headers.get("Content-Disposition"), /attachment/);
  const copie = await reponse.text();
  for (const valeur of [ligne.git, ligne.id, ligne.profil, env.CLE, env.GH_LECTURE, "li-123", "380500000001", "a@example.org"])
    assert.ok(!copie.includes(valeur));
  assert.equal(JSON.parse(copie).name, accord.nom);
  assert.equal(JSON.parse(copie).receipt, ligne.recu);
  assert.equal((await appel("/effacer", {}, {Origin:"https://autre.example"})).status, 403);
  assert.equal((await appel("/effacer")).status, 404);
  assert.equal((await appel("/uklean.zip")).status, 200);
  env.BASE_RGPD += " révisée";
  assert.equal((await appel("/uklean.zip")).status, 403);
  assert.equal((await appel("/mes-donnees.json")).status, 200);
  delete env.GH_SECRET;
  assert.equal((await appel("/effacer", {})).status, 303);
  assert.equal(cookies.size, 0);
  env.GH_SECRET = hasard();
  env.BASE_RGPD = noticeTest.BASE_RGPD;
  assert.equal((await appel(infos, undefined, {Authorization})).status, 401);
  assert.equal((await appel("/mes-donnees.json", undefined, {Cookie: ancien})).status, 403);
  assert.equal(sql.prepare("SELECT count(*) n FROM inscription").get().n, 0);
});

test("Clone Git réel en lecture seule, sans accès anonyme ni écriture", async t => {
  const ctx = contexte(t);
  const authorization = await inscrire(ctx);
  const racine = mkdtempSync(join(tmpdir(), "uklean-git-"));
  t.after(() => rmSync(racine, {recursive: true, force: true}));
  const env = {...process.env, GIT_TERMINAL_PROMPT: "0", NO_PROXY: "127.0.0.1", no_proxy: "127.0.0.1",
    GIT_CONFIG_GLOBAL: "/dev/null", GIT_CONFIG_NOSYSTEM: "1"};
  const executer = (...args) => promisify(execFile)("git", args, {cwd: racine, env, timeout: 10000});
  const depot = join(racine, "uklean.git");
  await executer("init", "--initial-branch=main", "source");
  writeFileSync(join(racine, "source", "exemple"), "uklean");
  await executer("-C", "source", "add", "exemple");
  await executer("-C", "source", "-c", "user.name=Test", "-c", "user.email=test@example.org",
    "commit", "-m", "Dépôt temporaire");
  await executer("clone", "--bare", "source", depot);

  ctx.options.git = async (url, headers, method, body) => {
    const cible = new URL(url);
    const prefixe = "/dmytroshytyi/uklean-source.git/";
    assert.ok(cible.pathname.startsWith(prefixe));
    const input = body ? Buffer.from(await new Response(body).arrayBuffer()) : Buffer.alloc(0);
    const retour = execFileSync("git", ["http-backend"], {input, env: {...env, GIT_PROJECT_ROOT: racine,
      GIT_HTTP_EXPORT_ALL: "1", REQUEST_METHOD: method, QUERY_STRING: cible.search.slice(1),
      PATH_INFO: cible.pathname.replace(prefixe, "/uklean.git/"), HTTP_GIT_PROTOCOL: headers["Git-Protocol"] || "",
      CONTENT_TYPE: headers["Content-Type"] || "", CONTENT_LENGTH: String(input.length)}});
    const position = retour.indexOf("\r\n\r\n");
    const type = /Content-Type: ([^\r\n]+)/i.exec(retour.subarray(0,position).toString())[1];
    return new Response(retour.subarray(position+4), {headers: {"Content-Type": type}});
  };
  const serveur = serveurLocal(ctx.env);
  await new Promise(ok => serveur.listen(0, "127.0.0.1", ok));
  t.after(() => serveur.close());
  const url = "http://127.0.0.1:" + serveur.address().port + "/uklean.git";
  await assert.rejects(executer("ls-remote", url));
  const authentifie = (...args) => executer("-c", "http.extraHeader=Host: uklean.example",
    "-c", "http.extraHeader=Authorization: " + authorization, ...args);
  await authentifie("clone", url, "copie");
  assert.equal(readFileSync(join(racine, "copie", "exemple"), "utf8"), "uklean");
  await assert.rejects(authentifie("-C", "copie", "push", "origin", "HEAD:refs/heads/interdit"));
  await ctx.appel("/sortir", {});
  await assert.rejects(authentifie("ls-remote", url));
});

test("Serveur autonome, cookies distincts, reprise SQLite et purge après redémarrage", async t => {
  const dossier = mkdtempSync(join(tmpdir(), "uklean-portail-"));
  const parametres = join(dossier, "acces.env"), fichier = join(dossier, "base.sqlite");
  let serveur;
  const fermer = () => new Promise(ok => serveur.close(ok));
  t.after(async () => {
    if (serveur?.listening) await fermer();
    rmSync(dossier, {recursive: true, force: true});
  });
  const preparer = () => execFileSync(process.execPath, ["portail/serveur.mjs", "--preparer", parametres, origine],
    {encoding: "utf8", stdio: "pipe"});
  const rappels = preparer();
  const modele = readFileSync(parametres, "utf8");
  assert.ok(rappels.includes(origine + "/retour/linkedin"));
  assert.ok(!rappels.includes(modele.match(/CLE=(\S+)/)[1]));
  assert.equal(statSync(parametres).mode & 0o777, 0o600);
  assert.throws(preparer);
  assert.equal(readFileSync(parametres, "utf8"), modele);
  assert.throws(() => configuration(parametres), /GH_ID/);
  const ctx = contexte(t);
  const {DB, ...valeurs} = ctx.env;
  const texte = Object.entries({...valeurs, SOURCE: "uklean-source"}).map(([k, v]) => k + "=" + v).join("\n");
  writeFileSync(parametres, texte);
  chmodSync(parametres, 0o644);
  assert.throws(() => configuration(parametres), /chmod/);
  chmodSync(parametres, 0o600);
  for (const nom of ["GH_ID", "GH_SECRET", "LI_ID", "LI_SECRET", "TG_ID", "TG_SECRET", "GH_LECTURE", "CLE"]) {
    writeFileSync(parametres, texte.replace(new RegExp("^" + nom + "=.*$", "m"), nom + "="));
    assert.throws(() => configuration(parametres));
  }
  writeFileSync(parametres, texte);
  const lancer = () => demarrer(configuration(parametres), fichier, 0);
  serveur = await lancer();
  assert.equal(serveur.address().address, "127.0.0.1");
  ctx.options.transport = (path, headers, body) => new Promise((ok, erreur) => {
    const requete = request({hostname: "127.0.0.1", port: serveur.address().port, path,
      method: body === undefined ? "GET" : "POST", headers: {Host: "uklean.example", ...headers}}, r => {
      const entetes = new Headers();
      for (let i = 0; i < r.rawHeaders.length; i += 2) entetes.append(r.rawHeaders[i], r.rawHeaders[i+1]);
      ok(new Response(r, {status: r.statusCode, headers: entetes}));
    });
    requete.once("error", erreur);
    requete.end(body);
  });
  assert.equal((await ctx.options.transport("/", {Host: "autre.example"})).status, 400);
  assert.equal((await ctx.appel("/uklean.zip")).status, 403);
  assert.equal(await ctx.identite("github"), 303);
  assert.equal((await ctx.appel("/signer", accord)).status, 403);
  assert.equal(await ctx.identite("linkedin"), 303);
  assert.equal((await ctx.appel("/signer", accord)).status, 403);
  ctx.options.claims = {phone_number_verified: false};
  assert.equal(await ctx.identite("telegram"), 403);
  assert.equal((await ctx.appel("/uklean.zip")).status, 403);
  assert.equal((await ctx.appel("/sortir", {})).status, 303);
  ctx.options.claims = {};
  const Authorization = await inscrire(ctx);
  assert.ok(!ctx.cookies.has("__Host-parcours") && ctx.cookies.has("__Host-uklean"));
  await fermer();
  const avant = readFileSync(fichier);
  for (const valeur of [ctx.env.CLE, "a@example.org", "380500000001", accord.nom])
    assert.ok(!avant.includes(valeur));
  serveur = await lancer();
  assert.equal(await (await ctx.appel("/uklean.zip")).text(), "ZIP");
  assert.ok((await (await ctx.appel("/declaration.txt")).text()).includes(accord.nom));
  assert.equal((await ctx.appel("/sortir", {})).status, 303);
  assert.equal((await ctx.appel(infos, undefined, {Authorization})).status, 401);
  await fermer();
  const stockage = new DatabaseSync(fichier);
  try {
    assert.equal(stockage.prepare("SELECT count(*) n FROM inscription").get().n, 0);
    stockage.exec("INSERT INTO inscription VALUES('inacheve',1,'ancienne',1,1,'chiffre',NULL,NULL)");
    serveur = await lancer();
    assert.equal(stockage.prepare("SELECT count(*) n FROM inscription").get().n, 0);
  } finally { stockage.close(); }
});

test("LinkedIn obligatoire, comparaison facultative et recherche déclenchée par le visiteur", async t => {
  const {appel, identite, options, sql} = contexte(t);
  assert.equal(await identite("github"), 303);
  assert.match(await (await appel("/")).text(), /Увійти через LinkedIn/);
  assert.equal((await appel("/signer", {...accord, linkedin: "inventé"})).status, 403);
  assert.equal(await identite("linkedin"), 303);
  const inscription = () => sql.prepare("SELECT * FROM inscription").get();
  const avant = inscription();
  const profil = "https://fr.linkedin.com/in/Olena-Test/?trk=prive#info";
  const comparer = async () => (await appel("/comparer", {profil, compte: "autre"})).text();
  for (const url of ["https://linkedin.com.example/in/test", "https://linkedin.com@exemple.org/in/test",
    "https://linkedin.com/in/a%2Fb", "https://linkedin.com/company/test", "javascript:void(0)",
    "https://www.linkedin.com/in/%22onclick", "https://linkedin.com/in/%zz"]) {
    assert.equal(profilLinkedIn(url), null);
  }
  const refus = await (await appel("/comparer", {profil: "https://exemple.org/"})).text();
  assert.match(refus, /Укажіть адресу/);
  assert.doesNotMatch(refus, /google\.com/);
  options.liens = [{url: "https://www.linkedin.com/in/olena-test"}];
  const present = await comparer();
  assert.match(present, /Таке посилання є/);
  assert.match(present, /action="https:\/\/www\.google\.com\/search" method="get"/);
  assert.match(present, /value="site:linkedin.com\/in\/olena-test"/);
  assert.doesNotMatch(present, /trk=|#info|a@example.org/);
  options.liens = [{url: "https://linkedin.com/in/olena-test-2"}];
  assert.match(await comparer(), /такого посилання не знайдено/);
  options.liens = null;
  assert.match(await comparer(), /GitHub зараз не відповідає/);
  assert.deepEqual(inscription(), avant);
  assert.equal(await identite("telegram"), 303);
  assert.equal((await appel("/signer", accord)).status, 303);
  assert.equal((await appel("/uklean.zip")).status, 200);
});

test("La vitrine Pages ne publie que les trois README et une page sans identifiants", t => {
  const cwd = mkdtempSync(join(tmpdir(), "uklean-pages-"));
  t.after(() => rmSync(cwd, {recursive: true, force: true}));
  const fichiers = ["README.md", "README.uk.md", "README.en.md"];
  for (const nom of fichiers) copyFileSync(nom, join(cwd, nom));
  const cle = hasard();
  const script = join(process.cwd(), "portail/vitrine.mjs");
  const produire = (...args) => execFileSync(process.execPath, [script, ...args],
    {cwd, env: {...process.env, LI_SECRET: cle}, stdio: "pipe"});
  assert.throws(() => produire("https://uklean.demo.workers.dev@exemple.org"));
  for (const url of ["https://nom@autre.fr", "http://uklean.exemple.fr", "https://uklean.exemple.fr/",
    "https://uklean.exemple.fr:4040", "https://a.org#url", "https://a.org\n", "https://a.org?x"])
    assert.throws(() => produire("--serveur", url));
  const adresse = "https://uklean.demo.workers.dev";
  produire("--apercu");
  const apercu = join(cwd, "build/vitrine-apercu");
  assert.deepEqual(readdirSync(apercu).sort(), [...fichiers, "docs"].sort());
  assert.deepEqual(readdirSync(join(apercu, "docs")), ["index.html"]);
  for (const fichier of [...fichiers, "docs/index.html"]) {
    const s = readFileSync(join(apercu, fichier), "utf8");
    assert.match(s, /вимкнено|désactivées|disabled/);
    assert.ok(s.includes(declaration) && !s.includes(cle));
    assert.doesNotMatch(s, /<form|<script|workers\.dev|--apercu|uklean-source|\.git\b/);
  }
  produire(adresse);
  assert.throws(() => produire(adresse));
  const dossier = join(cwd, "build/vitrine");
  assert.deepEqual(readdirSync(dossier).sort(), [...fichiers, "docs"].sort());
  assert.deepEqual(readdirSync(join(dossier, "docs")), ["index.html"]);
  for (const fichier of [...fichiers, "docs/index.html"]) {
    const s = readFileSync(join(dossier, fichier), "utf8");
    assert.match(s, /(?:Auteur|Автор|Author) — Dmytro Shytyi/);
    assert.ok(s.includes(adresse) && s.includes(declaration) && s.includes("LinkedIn"));
    assert.ok(!s.includes(cle));
    assert.doesNotMatch(s, /<form|<script|\/releases\/|uklean-source|\.git\b/);
  }
  rmSync(dossier, {recursive: true});
  produire("--serveur", "https://uklean.exemple.fr");
  assert.ok(readFileSync(join(dossier, "docs/index.html"), "utf8").includes('href="https://uklean.exemple.fr/"'));
});

if (process.env.UKLEAN_CHROME === "1") {
  const {verifierNavigateur} = await import("./portail-navigation.mjs");
  test("Parcours dans Chrome sur téléphone et ordinateur", t => verifierNavigateur(t, contexte));
}

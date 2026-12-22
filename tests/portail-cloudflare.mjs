// Author : Dmytro Shytyi , date 22:12:2026
// Vérifier le fichier à déployer dans le moteur local de Cloudflare, sans compte.
import {test} from "node:test";
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {Miniflare, Response} from "miniflare";
import {noticeTest} from "./portail-notice.mjs";
import {hasard, ouvrir} from "../portail/identite.mjs";

test("Worker autonome et D1 local, du refus anonyme au retour GitHub", async t => {
  const origine = "https://uklean.example.workers.dev";
  const cle = hasard();
  const appels = [];
  let redirection = true;
  function simuler(req) {
    appels.push(req.url);
    switch (req.url) {
    case "https://github.com/login/oauth/access_token":
      if (redirection) return Response.redirect("https://autre.example/", 307);
      return Response.json({access_token: "essai"});
    case "https://api.github.com/user":
      return Response.json({id: 55, login: "essai"});
    case "https://api.github.com/user/emails?per_page=100":
      return Response.json([{email: "essai@example.org", primary: true, verified: true}]);
    default:
      return new Response(null, {status: 403});
    }
  }
  const valeurs = {
    ...noticeTest, ORIGINE: origine, SOURCE: "uklean", CLE: cle, GH_LECTURE: hasard(),
    GH_ID: "gh", GH_SECRET: hasard(), LI_ID: "li", LI_SECRET: hasard(), TG_ID: "42", TG_SECRET: hasard()
  };
  const env = {DB: {type: "d1", id: "uklean"}};
  for (const [nom, value] of Object.entries(valeurs)) env[nom] = {type: "text", value};
  const contents = readFileSync("build/cloudflare/worker.mjs", "utf8");
  const mf = new Miniflare({workers: [{
    config: {
      name: "uklean", compatibilityDate: "2026-06-01", env,
      manifest: {mainModule: "worker.mjs", modules: {"worker.mjs": {type: "esm", contents}}}
    },
    dev: {outboundService: {type: "fetcher", handler: simuler}}
  }]});
  t.after(() => mf.dispose());
  const db = await mf.getD1Database("DB");
  const schema = readFileSync("build/cloudflare/schema.sql", "utf8");
  for (const sql of schema.split(";").map(s => s.trim()).filter(Boolean)) await db.prepare(sql).run();
  const requete = (chemin, options = {}) => mf.dispatchFetch(origine + chemin, {redirect: "manual", ...options});
  assert.equal((await requete("/")).status, 200);
  assert.equal((await requete("/uklean.zip")).status, 403);
  assert.equal((await requete("/uklean-linux-x86_64")).status, 403);
  assert.equal((await requete("/uklean.git/info/refs?service=git-upload-pack")).status, 401);
  assert.deepEqual(appels, []);
  assert.equal((await requete("/entree/github", {method:"POST", headers:{Origin: origine}})).status, 503);
  const service = await mf.getWorker();
  await service.scheduled({cron: "17 * * * *"});
  const depart = await requete("/entree/github", {method: "POST", headers: {Origin: origine}});
  assert.equal(depart.status, 303);
  const url = new URL(depart.headers.get("Location"));
  assert.equal(url.origin, "https://github.com");
  const etat = url.searchParams.get("state");
  const cookie = depart.headers.get("Set-Cookie").split(";")[0];
  const rappeler = code => requete("/retour/github?code=" + code + "&state=" + etat, {headers: {Cookie: cookie}});
  assert.equal((await rappeler("redirection")).status, 403);
  assert.deepEqual(appels, ["https://github.com/login/oauth/access_token"]);
  assert.equal(await db.prepare("SELECT COUNT(*) AS n FROM inscription").first("n"), 0);
  appels.length = 0;
  redirection = false;
  const retour = await rappeler("essai");
  assert.equal(retour.status, 303);
  assert.equal(appels.length, 3);
  const ligne = await db.prepare("SELECT etape, profil FROM inscription").first();
  assert.equal(ligne.etape, 1);
  assert.doesNotMatch(ligne.profil, /essai@example\.org/);
  const profil = await ouvrir(cle, ligne.profil);
  assert.equal(profil.compte, "essai");
  assert.ok(!("email" in profil));
  await db.prepare("UPDATE inscription SET purge=0").run();
  await service.scheduled({cron: "17 * * * *"});
  assert.equal(await db.prepare("SELECT COUNT(*) AS n FROM inscription").first("n"), 0);
});

// Author : Dmytro Shytyi , date 22:12:2026
// Le navigateur utilise le vrai portail avec les mêmes doublures que les tests Node.
import assert from "node:assert/strict";
import {createServer} from "node:https";
import {execFileSync} from "node:child_process";
import {mkdtempSync, readFileSync, rmSync, mkdirSync} from "node:fs";
import {join} from "node:path";
import {tmpdir} from "node:os";
import {once} from "node:events";
import {chromium} from "playwright-core";
import service from "../portail/worker.mjs";
import "./activation.mjs";
import {declaration} from "../portail/page.mjs";

const fournisseurs = {
  "/entree/github": "https://github.com/login/oauth/authorize",
  "/entree/linkedin": "https://www.linkedin.com/oauth/v2/authorization",
  "/entree/telegram": "https://oauth.telegram.org/auth"
};

async function serveurLocal(t, contexte) {
  const dossier = mkdtempSync(join(tmpdir(), "uklean-chrome-"));
  t.after(() => rmSync(dossier, {recursive: true, force: true}));
  const key = join(dossier, "cle.pem"), cert = join(dossier, "cert.pem");
  execFileSync("openssl", ["req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "1",
    "-subj", "/CN=localhost", "-keyout", key, "-out", cert], {stdio: "ignore"});
  const serveur = createServer({key: readFileSync(key), cert: readFileSync(cert)});
  serveur.listen(0, "127.0.0.1");
  await once(serveur, "listening");
  t.after(() => { serveur.close(); serveur.closeAllConnections(); });
  const origine = "https://127.0.0.1:" + serveur.address().port;
  const {env, options} = contexte(t, origine);
  serveur.on("request", async (req, res) => {
    try {
      if (req.url === "/favicon.ico") return res.writeHead(204).end();
      const requete = new Request(origine + req.url, {headers: req.headers, method: req.method,
        body: req.method === "POST" ? req : null, duplex: "half"});
      const resultat = await service.fetch(requete, env);
      const entetes = Object.fromEntries(resultat.headers);
      if (resultat.headers.has("Set-Cookie")) entetes["set-cookie"] = resultat.headers.getSetCookie();
      if (Object.hasOwn(fournisseurs, req.url) && resultat.status === 303) {
        // Simuler le retour du fournisseur sans y envoyer de requête.
        const url = new URL(entetes.location);
        assert.equal(url.origin + url.pathname, fournisseurs[req.url]);
        const rappel = new URL(url.searchParams.get("redirect_uri"));
        assert.equal(rappel.href, origine + req.url.replace("/entree/", "/retour/"));
        options.defi = url.searchParams.get("code_challenge");
        rappel.searchParams.set("state", url.searchParams.get("state"));
        rappel.searchParams.set("code", "essai");
        entetes.location = rappel.href;
      }
      res.writeHead(resultat.status, entetes);
      res.end(Buffer.from(await resultat.arrayBuffer()));
    } catch (e) {
      options.erreurs.push(e);
      res.writeHead(500).end();
    }
  });
  return origine;
}

export async function verifierNavigateur(t, contexte) {
  const origine = await serveurLocal(t, contexte);
  const navigateur = await chromium.launch({channel: "chrome"});
  t.after(() => navigateur.close());
  mkdirSync("build/apercus", {recursive: true});
  for (const width of [360, 1280]) {
    const page = await navigateur.newPage({viewport: {width, height: 800}, ignoreHTTPSErrors: true});
    page.setDefaultTimeout(7500);
    const externes = [];
    await page.route("**/*", route => {
      if (new URL(route.request().url()).origin === origine) return route.continue();
      externes.push(new URL(route.request().url()).origin);
      return route.abort();
    });
    async function ecran(numero, nom) {
      await page.locator('[aria-current="step"]').filter({hasText: nom}).waitFor();
      assert.equal(await page.locator('[aria-current="step"]').innerText(), nom);
      assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
      assert.match(await page.locator("header").innerText(), /Dmytro Shytyi/);
      if (numero < 5) assert.equal(await page.locator('a[href="/uklean.zip"]').count(), 0);
      await page.screenshot({path: `build/apercus/${width}-${numero}.png`, fullPage: true, maskColor: "#e5e5e5",
        mask: [page.locator("main > p").filter({hasText: /@|Номер підписаної/})]});
    }
    const cliquer = name => page.getByRole("button", {name, exact: true}).click();
    await page.goto(origine + "/");
    await ecran(1, "GitHub");
    await page.locator("main > p a[href='/confidentialite']").click();
    await page.getByText("Захист персональних даних", {exact: true}).waitFor();
    assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
    await page.locator("header a").click();
    await cliquer("Увійти через GitHub");
    await ecran(2, "LinkedIn");
    await cliquer("Увійти через LinkedIn");
    await ecran(3, "Телефон");
    if (width === 360) {
      await page.getByText("Звірити профіль LinkedIn (необов’язково)").click();
      await page.getByLabel("Посилання на LinkedIn").fill("https://www.linkedin.com/in/uklean-test?trk=prive");
      await cliquer("Звірити з GitHub");
      await page.getByRole("status").waitFor();
      assert.equal(await page.locator('input[name="q"]').inputValue(), "site:linkedin.com/in/uklean-test");
    }
    await cliquer("Підтвердити через Telegram");
    await ecran(4, "Підпис");
    assert.equal(await page.locator("blockquote").innerText(), declaration);
    const formulaire = page.locator('form[action="/signer"]');
    assert.equal(await formulaire.evaluate(f => f.checkValidity()), false);
    await page.locator("#nom").fill("Тестовий Користувач");
    await cliquer("Підписати й отримати доступ");
    assert.equal(await formulaire.evaluate(f => f.checkValidity()), false);
    await page.getByRole("checkbox").check();
    await cliquer("Підписати й отримати доступ");
    await ecran(5, "Доступ");
    for (const [chemin, attendu] of [["uklean.zip", "ZIP"], ["uklean-linux-x86_64", "ELF"],
        ["declaration.txt", declaration]]) {
      const [copie] = await Promise.all([page.waitForEvent("download"), page.locator(`a[href="/${chemin}"]`).click()]);
      assert.ok(readFileSync(await copie.path(), "utf8").includes(attendu));
    }
    if (width === 360) {
      await page.getByText("Мої дані та видалення", {exact:true}).click();
      const [copie] = await Promise.all([page.waitForEvent("download"), page.locator('a[href="/mes-donnees.json"]').click()]);
      assert.equal(JSON.parse(readFileSync(await copie.path(), "utf8")).step, 4);
      await cliquer("Видалити мій запис і вийти");
    } else await cliquer("Вийти");
    await page.getByRole("button", {name: "Увійти через GitHub"}).waitFor();
    assert.equal((await page.goto(origine + "/uklean.zip")).status(), 403);
    assert.deepEqual(externes, []);
    await page.context().close();
  }
}

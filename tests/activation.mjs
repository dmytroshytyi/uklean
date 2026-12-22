// Author : Dmytro Shytyi , date 22:12:2026
import {test} from "node:test";
import assert from "node:assert/strict";
import {mkdtempSync,rmSync,statSync,readFileSync,chmodSync,existsSync} from "node:fs";
import {createInterface} from "node:readline";
import {once} from "node:events";
import {spawn,execFileSync} from "node:child_process";
import {join} from "node:path";
import {tmpdir} from "node:os";
import {request} from "node:https";
import {noticeTest} from "./portail-notice.mjs";
import {hasard} from "../portail/identite.mjs";
import {preparer,publier,lire} from "../portail/activation.mjs";

function dossier(t) {
  const d=mkdtempSync(join(tmpdir(),"uklean-activation-"));
  t.after(()=>rmSync(d,{recursive:true,force:true}));
  return d;
}
const donnees={...noticeTest,SOURCE:"uklean",ORIGINE:"https://uklean.example",
  GH_ID:"essai",GH_SECRET:hasard(),TG_ID:"100",TG_SECRET:hasard(),LI_ID:"essai",LI_SECRET:hasard(),GH_LECTURE:hasard()};

test("Assistant local, contrôle de l’origine, configuration privée et usage unique",async t=>{
  const d=dossier(t);
  let charge;
  const {serveur,origine,cle}=await preparer(d,async p=>{charge=p;});
  t.after(()=>serveur.close());
  const get=path=>fetch(origine+path);
  const post=(champs,token=cle,source=origine)=>fetch(origine+"/setup",{method:"POST",
    headers:{"Content-Type":"application/json","X-Setup":token,Origin:source},body:JSON.stringify(champs)});
  const r=await get("/");
  const page=await r.text();
  assert.ok(page.includes("Доступ до uklean")&&!page.includes(cle)&&!page.includes("NONCE_ICI"));
  assert.match(r.headers.get("content-security-policy"),/form-action 'none'/);
  assert.equal((await get("/acces.json")).status,404);
  assert.equal((await post(donnees,"invalide")).status,403);
  assert.equal((await post(donnees,cle,"https://uklean.example")).status,403);
  for(const p of [{TG_ID:"abc"},{VALIDATION_RGPD:""},{ORIGINE:"http://exemple.net"},{LI_SECRET:""},{CONTACT_RGPD:"x"}])
    assert.equal((await post({...donnees,...p})).status,400);
  const fichier=join(d,"acces.json");
  assert.ok(!existsSync(fichier));
  assert.equal((await post({...donnees,CLE:"interdit",autre:"interdit"})).status,200);
  assert.ok(!serveur.listening);
  assert.equal(statSync(fichier).mode&0o777,0o600);
  assert.ok(charge.CLE.length===43&&!charge.autre);
  assert.deepEqual(lire(d),charge);
  chmodSync(fichier,0o644);
  assert.throws(()=>lire(d));
});

test("Échec du premier démarrage sans laisser une configuration inutilisable",async t=>{
  const d=dossier(t);
  const {serveur,origine,cle}=await preparer(d,async()=>{throw new Error("essai")});
  t.after(()=>serveur.close());
  const r=await fetch(origine+"/setup",{method:"POST",headers:{"Content-Type":"application/json",
    "X-Setup":cle,Origin:origine},body:JSON.stringify(donnees)});
  assert.equal(r.status,503);
  assert.equal(existsSync(join(d,"acces.json")),false);
});

test("HTTPS réel sur boucle locale avec autorité d’essai, refus et premier départ",async t=>{
  const d=dossier(t),certificat=join(d,"cert.pem"),secret=join(d,"key.pem");
  execFileSync("openssl",["req","-x509","-newkey","rsa:2048","-nodes","-days","1","-subj","/CN=uklean.example",
    "-addext","subjectAltName=DNS:uklean.example","-keyout",secret,"-out",certificat],{stdio:"pipe"});
  const cert=readFileSync(certificat);
  const app=await publier({...donnees,CLE:hasard()},d,{cert,key:readFileSync(secret),port:0,host:"127.0.0.1"},0);
  t.after(()=>app.fermer());
  const appel=(path,method="GET")=>new Promise((resolve,reject)=>{
    const req=request({host:"127.0.0.1",port:app.publicTls.address().port,path,method,
      servername:"uklean.example",ca:cert,headers:{Host:"uklean.example",Origin:donnees.ORIGINE}},r=>{
        r.resume();r.on("end",()=>resolve(r));
      });
    req.on("error",reject);req.end();
  });
  assert.equal((await appel("/")).statusCode,200);
  assert.equal((await appel("/setup","POST")).statusCode,404);
  assert.equal((await appel("/uklean.zip")).statusCode,403);
  assert.equal((await appel("/uklean.git/info/refs?service=git-upload-pack")).statusCode,401);
  const retour=await appel("/entree/github","POST");
  assert.equal(retour.statusCode,303);
  const redirection=new URL(retour.headers.location);
  assert.equal(redirection.origin,"https://github.com");
  assert.equal(redirection.searchParams.get("redirect_uri"),donnees.ORIGINE+"/retour/github");
});

if (process.env.UKLEAN_CHROME==="1") {
  const {chromium}=await import("playwright-core");
  test("Activation dans Chrome sur téléphone et ordinateur, sans envoi externe", async t=>{
    const navigateur=await chromium.launch({channel:"chrome"});
    t.after(()=>navigateur.close());
    for (const width of [360,1280]) {
      const d=dossier(t);
      const {serveur,origine,cle}=await preparer(d,async()=>{});
      t.after(()=>serveur.close());
      const page=await navigateur.newPage({viewport:{width,height:840}});
      page.setDefaultTimeout(7500);
      const externes=[];
      await page.route("**/*",route=>{
        if(new URL(route.request().url()).origin===origine)return route.continue();
        externes.push(new URL(route.request().url()).origin);
        return route.abort();
      });
      const largeur=async()=>assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
      await page.goto(origine+"/#"+cle);
      await page.locator("#host").fill(donnees.ORIGINE);
      await largeur();
      assert.equal(page.url(),origine+"/");
      await page.locator("#go").click();
      for(const nom of ["github","linkedin","telegram"]) {
        assert.equal(await page.locator('[data-slug="'+nom+'"]').innerText(),donnees.ORIGINE+"/retour/"+nom);
      }
      await largeur();
      for(const nom of ["GH_ID","GH_SECRET","TG_ID","TG_SECRET","LI_ID","LI_SECRET","GH_LECTURE"])
        await page.locator("#"+nom).fill(donnees[nom]);
      await page.locator("#go").click();
      await largeur();
      for(const nom of Object.keys(noticeTest).filter(nom=>nom!=="VALIDATION_RGPD"))
        await page.locator("#"+nom).fill(noticeTest[nom]);
      await page.locator("#go").click();
      assert.equal(existsSync(join(d,"acces.json")),false);
      await page.getByRole("checkbox").check();
      await page.locator("#go").click();
      await page.locator("#done").waitFor();
      assert.equal(lire(d).ORIGINE,donnees.ORIGINE);
      assert.deepEqual(externes,[]);
      await page.context().close();
    }
  });
  test("Première configuration du paquet distribué puis redémarrage sans assistant",{timeout:30000},async t=>{
    const d=dossier(t),script=join(d,"uklean-access.mjs");
    execFileSync(process.execPath,["portail/assembler.mjs",script]);
    const env={...process.env};delete env.NODE_TEST_CONTEXT;
    env.UKLEAN_HOME=join(d,"etat");
    delete env.UKLEAN_CERT;
    delete env.UKLEAN_KEY;
    execFileSync(process.execPath,[script,"--test"],{cwd:d,env,stdio:"pipe"});
    const lancer=(...args)=>{
      const p=spawn(process.execPath,[script,...args],{env,cwd:d,stdio:["ignore","pipe","pipe"]});
      t.after(()=>{if(p.exitCode===null)p.kill()});
      return p;
    };
    const premiere=lancer();
    const lignes=createInterface({input:premiere.stdout});
    let lien;
    for await(const ligne of lignes) {
      if(ligne.startsWith("http://127.0.0.1:")) {lien=new URL(ligne);break;}
    }
    assert.ok(lien);
    const r=await fetch(lien.origin+"/setup",{method:"POST",headers:{Origin:lien.origin,
      "X-Setup":lien.hash.slice(1),"Content-Type":"application/json"},body:JSON.stringify(donnees)});
    assert.equal(r.status,200);
    assert.equal(lire(env.UKLEAN_HOME).ORIGINE,donnees.ORIGINE);
    const fin=once(premiere,"exit");
    premiere.kill();
    await fin;
    const seconde=lancer("--serve");
    let pret=false;
    for await(const ligne of createInterface({input:seconde.stdout})) {
      if(ligne.includes("127.0.0.1:8787")) {pret=true;break;}
    }
    assert.ok(pret);
    const arret=once(seconde,"exit");
    seconde.kill();
    await arret;
  });
}

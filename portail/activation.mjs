// Author : Dmytro Shytyi , date 22:12:2026
// Administration locale uniquement. Le portail public ne reçoit aucune route de configuration.
import {createServer} from "node:http";
import {createServer as https} from "node:https";
import {once} from "node:events";
import {existsSync, readFileSync, writeFileSync, lstatSync, mkdirSync, unlinkSync} from "node:fs";
import {homedir} from "node:os";
import {join,resolve} from "node:path";
import {spawnSync} from "node:child_process";
import {fileURLToPath} from "node:url";
import {origineValide} from "./origine.mjs";
import {hasard} from "./identite.mjs";
import {noticePrete, champsPublics} from "./confidentialite.mjs";
import {demarrer} from "./serveur.mjs";

const fournisseurs = ["GH_ID","GH_SECRET","LI_ID","LI_SECRET","TG_ID","TG_SECRET","GH_LECTURE"];
const charger = nom => readFileSync(new URL(nom,import.meta.url),"utf8");
const refuser = message => {throw new Error(message);};
const config = dossier => join(dossier,"acces.json");
const modePrive = {flag:"wx",mode:0o600};
const stop = serveur => new Promise(ok => {
  serveur.close(ok);
  serveur.closeAllConnections();
});

export function verifier(p) {
  if (!p || typeof p !== "object" || !origineValide(p.ORIGINE) ||
      !["uklean","uklean-source"].includes(p.SOURCE)) refuser("Domaine ou dépôt incorrect.");
  if (!fournisseurs.every(n => typeof p[n] === "string" && /^[!-~]{1,4096}$/.test(p[n])) ||
      !/^\d+$/.test(p.TG_ID)) refuser("Identifiants ou secrets incomplets.");
  if (!noticePrete(p)) refuser("Notice ou revue incomplète.");
  return Object.fromEntries([...fournisseurs,...champsPublics,"VALIDATION_RGPD","SOURCE","ORIGINE"].map(n=>[n,p[n]]));
}

export function lire(dossier) {
  const fichier=config(dossier);
  const info=lstatSync(fichier);
  if (!info.isFile() || info.uid!==process.getuid() || (info.mode & 0o077)) refuser("Protéger acces.json avec chmod 600.");
  const env=JSON.parse(readFileSync(fichier,"utf8"));
  if (typeof env.CLE!=="string" || !/^[\w-]{43}$/.test(env.CLE)) refuser("Clé locale invalide.");
  return {...verifier(env),CLE:env.CLE};
}

export async function publier(env,dossier,tls,port=8787) {
  // Le même gestionnaire sert les deux transports. L'interface de préparation est séparée.
  const local=await demarrer(env,join(dossier,"portail.sqlite"),port);
  let publicTls;
  if (tls) {
    try {
      publicTls=https({key:tls.key,cert:tls.cert,minVersion:"TLSv1.2",
        headersTimeout:10000,requestTimeout:60000},local.listeners("request")[0]);
      publicTls.listen(tls.port??443,tls.host??"0.0.0.0");
      await once(publicTls,"listening");
    } catch (e) {
      await stop(local);
      throw e;
    }
  }
  return {local,publicTls,async fermer(){if(publicTls)await stop(publicTls);await stop(local);}};
}

export async function preparer(dossier,lancer) {
  const cle=hasard();
  let origine, occupe=false, termine=false;
  const expiration=Date.now()+900000;
  const serveur=createServer({headersTimeout:8000,requestTimeout:12000},async (req,res)=>{
    const nonce=hasard();
    const envoyer=(code,message,type="text/plain")=>{
      res.writeHead(code,{"Content-Type":type+"; charset=utf-8","Cache-Control":"no-store",
        "Referrer-Policy":"no-referrer","X-Frame-Options":"DENY","X-Content-Type-Options":"nosniff",
        "Content-Security-Policy":"default-src 'none'; script-src 'nonce-"+nonce+"'; style-src 'unsafe-inline'; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'"});
      res.end(message);
    };
    if ("http://"+req.headers.host!==origine || termine || Date.now()>=expiration) return envoyer(403,"");
    if (req.method==="GET" && req.url==="/")
      return envoyer(200,charger("./activation.html").replace("NONCE_ICI",nonce),"text/html");
    if (req.method==="GET" && req.url==="/guide") return envoyer(200,charger("../docs/confidentialite.md"));
    if (req.method!=="POST"||req.url!=="/setup") return envoyer(404,"");
    if (req.headers.origin!==origine || req.headers["x-setup"]!==cle ||
        req.headers["content-type"]!=="application/json") return envoyer(403,"Перевірте одноразову адресу.");
    const longueur=Number(req.headers["content-length"]);
    if (!Number.isSafeInteger(longueur)||longueur<=0||longueur>131072) return envoyer(413,"Перевірте розмір полів.");
    if (occupe || existsSync(config(dossier))) return envoyer(409,"Налаштування вже існують.");
    occupe=true;
    let env;
    try {
      const corps=[];
      for await (const partie of req) corps.push(partie);
      env={...verifier(JSON.parse(Buffer.concat(corps).toString("utf8"))),CLE:hasard()};
    } catch {
      occupe=false;
      return envoyer(400,"Перевірте HTTPS-домен, ключі, числовий Telegram ID та правові відомості.");
    }
    if (Date.now()>=expiration) {
      envoyer(403,"Час дії посилання минув.");
      serveur.close();
      return;
    }
    let cree=false;
    try {
      writeFileSync(config(dossier),JSON.stringify(env,null,2)+"\n",modePrive);
      cree=true;
      await lancer(env);
    } catch {
      if (cree) {try{unlinkSync(config(dossier));}catch{}}
      occupe=false;
      return envoyer(503,"Запуск не вдався. Перевірте порти, права доступу й сертифікат у терміналі.");
    }
    termine=true;
    envoyer(200,"OK");
    serveur.close();
    serveur.closeIdleConnections();
  });
  serveur.listen(0,"127.0.0.1");
  await once(serveur,"listening");
  origine="http://127.0.0.1:"+serveur.address().port;
  const timer=setTimeout(()=>{termine=true;serveur.close();},900000);
  timer.unref();
  serveur.once("close",()=>clearTimeout(timer));
  return {serveur,origine,cle};
}

export async function diagnostic(env) {
  const origine=env.ORIGINE;
  const lireURL=async (chemin,params={})=>fetch(origine+chemin,{redirect:"manual",cache:"no-store",
    signal:AbortSignal.timeout(15000),...params});
  for (const [chemin,code] of [["/",200],["/confidentialite",200],["/uklean.zip",403],
      ["/uklean-linux-x86_64",403],["/uklean.git/info/refs?service=git-upload-pack",401]]) {
    const r=await lireURL(chemin);
    await r.body?.cancel();
    if (r.status!==code) refuser("Échec du contrôle "+chemin+" (HTTP "+r.status+").");
  }
  const depart=await lireURL("/entree/github",{method:"POST",headers:{Origin:origine}});
  const cible=new URL(depart.headers.get("location")||"/",origine);
  if (depart.status!==303 || cible.origin!=="https://github.com" ||
      cible.pathname!=="/login/oauth/authorize" || cible.searchParams.get("client_id")!==env.GH_ID ||
      cible.searchParams.get("redirect_uri")!==origine+"/retour/github") refuser("Départ GitHub indisponible.");
  console.log("HTTPS, notice, refus anonymes et départ GitHub vérifiés. Les trois connexions restent à tester.");
}

export async function main(args) {
  process.umask(0o077);
  const dossier=resolve(process.env.UKLEAN_HOME || join(homedir(),".local","state","uklean-portail"));
  console.log("uklean | Auteur — Dmytro Shytyi");
  if (args[0]==="--test") {
    console.log("Перевірка з тестовими акаунтами. Справжні сервіси входу не викликаються.");
    const env={...process.env};delete env.UKLEAN_CHROME;
    delete env.NODE_TEST_CONTEXT;
    const r=spawnSync(process.execPath,["--test","tests/portail.mjs","tests/activation.mjs"],
      {cwd:fileURLToPath(new URL("../",import.meta.url)),env,stdio:"inherit"});
    if (r.status!==0) refuser("Échec des tests.");
    return;
  }
  if (args[0]==="--license") return console.log(charger("../LICENSE"),charger("../NOTICE"));
  if (args[0]==="--guide") return console.log(charger("../docs/activation.md"));
  if (args.length>1 || (args[0]&&!["--serve","--check"].includes(args[0]))) refuser("Options : --test, --guide, --check, --serve, --license.");
  mkdirSync(dossier,{recursive:true,mode:0o700});
  const info=lstatSync(dossier);
  if (!info.isDirectory()||info.uid!==process.getuid()||(info.mode&0o077)) refuser("Le dossier de configuration doit être privé (0700).");
  if (args[0]==="--check") return diagnostic(lire(dossier));
  const {UKLEAN_CERT:cert,UKLEAN_KEY:key}=process.env;
  if (!!cert!==!!key) refuser("Indiquer UKLEAN_CERT et UKLEAN_KEY ensemble.");
  const tls=cert ? {cert:readFileSync(cert),key:readFileSync(key)} : null;
  const lancer=async env=>{
    const service=await publier(env,dossier,tls);
    if (!tls) {
      const caddy=join(dossier,"Caddyfile");
      try {writeFileSync(caddy,env.ORIGINE+" {\n  reverse_proxy 127.0.0.1:8787\n}\n",modePrive);}
      catch (e) {if(e.code!=="EEXIST")console.error("Vérifier le frontal HTTPS.");}
      console.log("Portail sur 127.0.0.1:8787. Frontal HTTPS requis. Vérifier "+caddy);
    } else console.log("Portail HTTPS en écoute sur le port 443.");
    console.log("Adresse prévue : "+env.ORIGINE+"\nVérifier avec --check puis tester les connexions réelles.");
    for (const sig of ["SIGINT","SIGTERM"]) process.once(sig,()=>void service.fermer());
  };
  if (args[0]==="--serve" || existsSync(config(dossier))) return lancer(lire(dossier));
  const {origine,cle}=await preparer(dossier,lancer);
  console.log("Відкрийте на цьому комп’ютері. Приватне посилання діє 15 хвилин. Не надсилайте його іншим.\n"+origine+"/#"+cle);
}

if (import.meta.main) main(process.argv.slice(2)).catch(e=>{
  console.error("Échec de démarrage ou de vérification.",e.code||"Consulter --guide.");
  process.exitCode=1;
});

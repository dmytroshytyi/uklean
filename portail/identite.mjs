// Author : Dmytro Shytyi , date 22:12:2026
// Trois autorisations distinctes. Les jetons des visiteurs restent dans la requête.
const telegram = "https://oauth.telegram.org";
const octets = texte => new TextEncoder().encode(texte);
const base64 = donnees => btoa(String.fromCharCode(...new Uint8Array(donnees)))
  .replaceAll("+", "-").replaceAll("/", "_").replace(/=+$/, "");
const lire = texte => Uint8Array.from(atob(texte.replaceAll("-", "+").replaceAll("_", "/")),
  c => c.charCodeAt(0));
const objet = texte => JSON.parse(new TextDecoder().decode(lire(texte)));
export const hasard = () => base64(crypto.getRandomValues(new Uint8Array(32)));
export const empreinte = async texte => base64(await crypto.subtle.digest("SHA-256", octets(texte)));

export class Refus extends Error {}

export function exiger(condition, message = "Не вдалося підтвердити дані. Спробуйте ще раз.") {
  if (!condition) throw new Refus(message);
}

export async function sceller(cle, profil) {
  const iv = crypto.getRandomValues(new Uint8Array(12));
  const k = await crypto.subtle.importKey("raw", lire(cle), "AES-GCM", false, ["encrypt"]);
  const contenu = await crypto.subtle.encrypt({name: "AES-GCM", iv}, k, octets(JSON.stringify(profil)));
  return base64(iv) + "." + base64(contenu);
}

export async function ouvrir(cle, texte) {
  const [iv, contenu] = texte.split(".");
  const k = await crypto.subtle.importKey("raw", lire(cle), "AES-GCM", false, ["decrypt"]);
  const clair = await crypto.subtle.decrypt({name: "AES-GCM", iv: lire(iv)}, k, lire(contenu));
  return JSON.parse(new TextDecoder().decode(clair));
}

async function json(url, options = {}) {
  // Ne suivre aucune redirection. Le contrôle de ok rejette notamment les 3xx.
  const reponse = await fetch(url, {...options, redirect: "manual", cache: "no-store",
    headers: {"User-Agent": "uklean-inscription", Accept: "application/json", ...options.headers}});
  exiger(reponse.ok);
  return reponse.json();
}

async function github(jeton) {
  exiger(typeof jeton === "string" && jeton.length > 0);
  const headers = {Authorization: "Bearer " + jeton};
  const utilisateur = await json("https://api.github.com/user", {headers});
  const adresses = await json("https://api.github.com/user/emails?per_page=100", {headers});
  const courriel = adresses.find(a => a.primary === true && a.verified === true);
  exiger(Number.isSafeInteger(utilisateur.id) && utilisateur.id > 0 && utilisateur.login);
  exiger(courriel && typeof courriel.email === "string" && courriel.email.includes("@"),
    "Спочатку підтвердьте основну адресу пошти в налаштуваннях GitHub.");
  return {github: utilisateur.id, compte: utilisateur.login, email: courriel.email};
}

// Seul le fournisseur configuré peut attester le numéro. Aucun champ libre de la
// page ni aucune URL de clé incluse dans le jeton ne peut le remplacer.
async function mobile(jwt, client, maintenant) {
  exiger(typeof jwt === "string" && jwt.length < 16384);
  const morceaux = jwt.split(".");
  exiger(morceaux.length === 3 && morceaux.every(m => /^[\w-]+$/.test(m)));
  const [tete, corps, signature] = morceaux;
  const entete = objet(tete);
  exiger(entete.alg === "RS256" && typeof entete.kid === "string" && !entete.crit);
  const {keys} = await json(telegram + "/.well-known/jwks.json");
  const jwk = keys.find(k => k.kid === entete.kid && k.alg === "RS256" && k.kty === "RSA");
  exiger(jwk);
  const algo = "RSASSA-PKCS1-v1_5";
  const cle = await crypto.subtle.importKey("jwk", jwk, {name: algo, hash: "SHA-256"}, false, ["verify"]);
  exiger(await crypto.subtle.verify(algo, cle, lire(signature), octets(tete + "." + corps)));
  const p = objet(corps);
  exiger(p.iss === telegram && (typeof p.aud === "string" || Number.isSafeInteger(p.aud))
    && String(p.aud) === client && typeof p.sub === "string" && p.sub.length > 0
    && Number.isSafeInteger(p.exp) && p.exp > maintenant && Number.isSafeInteger(p.iat)
    && p.iat >= maintenant - 600 && p.iat <= maintenant + 60
    && (p.nbf === undefined || (Number.isSafeInteger(p.nbf) && p.nbf <= maintenant)));
  exiger(typeof p.phone_number === "string" && /^\+?[1-9]\d{6,14}$/.test(p.phone_number)
    && p.phone_number_verified === true,
    "Дозвольте Telegram підтвердити номер телефону, щоб продовжити.");
  return {telegram: p.sub, numero: "+" + p.phone_number.replace(/^\+/, "")};
}

function parametres(env, service) {
  return {
    client_id: {github: env.GH_ID, telegram: env.TG_ID, linkedin: env.LI_ID}[service],
    redirect_uri: env.ORIGINE + "/retour/" + service
  };
}

const etat = (service, session, verifier) => empreinte([service, session, verifier].join("/"));

export async function depart(env, service, session, verifier) {
  const urls = {github: "https://github.com/login/oauth/authorize",
    linkedin: "https://www.linkedin.com/oauth/v2/authorization", telegram: telegram + "/auth"};
  const scopes = {github: "user:email", linkedin: "openid profile", telegram: "openid phone"};
  const url = new URL(urls[service]);
  const params = new URLSearchParams({...parametres(env, service), response_type: "code",
    scope: scopes[service], state: await etat(service, session, verifier)});
  if (service !== "linkedin") {
    params.set("code_challenge_method", "S256");
    params.set("code_challenge", await empreinte(verifier));
  }
  url.search = params;
  return url.href;
}

export async function retour(env, service, session, verifier, requete, maintenant) {
  const code = requete.get("code");
  exiger(verifier && code && requete.get("state") === await etat(service, session, verifier),
    "Авторизацію скасовано або час вичерпано. Поверніться до реєстрації.");
  if (service === "linkedin") {
    // Le navigateur ne fournit jamais l'identifiant du membre. Seul le serveur
    // interroge UserInfo avec le jeton issu de cet échange de code.
    const reponse = await json("https://www.linkedin.com/oauth/v2/accessToken", {method: "POST",
      body: new URLSearchParams({...parametres(env, service), code,
        grant_type: "authorization_code", client_secret: env.LI_SECRET})});
    exiger(typeof reponse.access_token === "string" && reponse.access_token.length > 0);
    const membre = await json("https://api.linkedin.com/v2/userinfo", {
      headers: {Authorization: "Bearer " + reponse.access_token}});
    exiger(typeof membre.sub === "string" && /^[a-zA-Z0-9._~-]{1,255}$/.test(membre.sub),
      "Не вдалося підтвердити обліковий запис LinkedIn.");
    return {linkedin: membre.sub};
  }
  const params = {...parametres(env, service), code, code_verifier: verifier};
  if (service === "github") {
    const reponse = await json("https://github.com/login/oauth/access_token", {method: "POST",
      body: new URLSearchParams({...params, client_secret: env.GH_SECRET})});
    return github(reponse.access_token);
  }
  const reponse = await json(telegram + "/token", {method: "POST",
    headers: {Authorization: "Basic " + btoa(env.TG_ID + ":" + env.TG_SECRET)},
    body: new URLSearchParams({...params, grant_type: "authorization_code"})});
  return mobile(reponse.id_token, env.TG_ID, maintenant);
}

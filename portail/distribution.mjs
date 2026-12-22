// Author : Dmytro Shytyi , date 22:12:2026
// La destination, les opérations et les en-têtes sont fixés par le serveur.
// L'ancien nom est utilisable pendant la recette qui précède le transfert.
const depot = env => env.SOURCE === "uklean" ? "dmytroshytyi/uklean" : "dmytroshytyi/uklean-source";
const binaire = "uklean-linux-x86_64";
const version = "v0.1.1";
export const fichiers = new Set(["/uklean.zip", "/" + binaire]);

export function reponse(corps, status = 200, entetes = {}) {
  return new Response(corps, {status, headers: {
    "Cache-Control": "private, no-store", "Referrer-Policy": "no-referrer",
    "X-Content-Type-Options": "nosniff", "X-Frame-Options": "DENY",
    "Content-Security-Policy": "default-src 'none'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'",
    ...entetes
  }});
}

const indisponible = () => reponse("Файл тимчасово недоступний.", 502);
const options = {redirect: "manual", cache: "no-store"};
const agent = {"User-Agent": "uklean-distribution"};

export async function fichier(env, chemin) {
  const api = "https://api.github.com/repos/" + depot(env);
  const zip = chemin === "/uklean.zip";
  const headers = {...agent, Authorization: "Bearer " + env.GH_LECTURE};
  let url = api + "/zipball/main";
  if (!zip) {
    const publication = await fetch(api + "/releases/tags/" + version, {...options, headers});
    if (publication.status !== 200) return indisponible();
    const ressource = (await publication.json()).assets.find(a => a.name === binaire && a.state === "uploaded");
    if (!Number.isSafeInteger(ressource?.id)) return indisponible();
    url = api + "/releases/assets/" + ressource.id;
    headers.Accept = "application/octet-stream";
  }
  let r = await fetch(url, {...options, headers});
  // Le lien temporaire reste sur le serveur. Ne jamais transmettre le secret
  // du dépôt lors du second appel, pas même dans une redirection.
  if (r.status === 302) {
    const cible = new URL(r.headers.get("location"));
    const hote = zip ? "codeload.github.com" : "release-assets.githubusercontent.com";
    if (cible.origin !== "https://" + hote || cible.username || cible.password) return indisponible();
    r = await fetch(cible.href, {...options, headers: agent});
  }
  if (r.status !== 200 || !r.body) return indisponible();
  return reponse(r.body, 200, {"Content-Type": zip ? "application/zip" : "application/octet-stream",
    "Content-Disposition": 'attachment; filename="' + (zip ? "uklean.zip" : binaire) + '"'});
}

export function lireMotDePasse(requete) {
  const chaine = requete.headers.get("Authorization") || "";
  if (!/^Basic [A-Za-z0-9+/=]{60,76}$/i.test(chaine)) return "";
  try {
    return /^uklean:([\w-]{43})$/.exec(atob(chaine.slice(6)))?.[1] || "";
  } catch {
    return "";
  }
}

export async function git(env, url, requete) {
  const annonce = requete.method === "GET" && url.pathname === "/uklean.git/info/refs"
    && url.search === "?service=git-upload-pack";
  const lecture = requete.method === "POST" && url.pathname === "/uklean.git/git-upload-pack"
    && !url.search && requete.headers.get("Content-Type") === "application/x-git-upload-pack-request";
  if (!annonce && !lecture) return reponse("Git доступний лише для читання.", 403);
  const headers = {...agent, Authorization: "Basic " + btoa("x-access-token:" + env.GH_LECTURE)};
  if (requete.headers.get("Git-Protocol") === "version=2") headers["Git-Protocol"] = "version=2";
  if (lecture) {
    headers["Content-Type"] = "application/x-git-upload-pack-request";
    if (requete.headers.get("Content-Encoding") === "gzip") headers["Content-Encoding"] = "gzip";
  }
  const route = annonce ? "/info/refs?service=git-upload-pack" : "/git-upload-pack";
  const r = await fetch("https://github.com/" + depot(env) + ".git" + route, {
    ...options, headers, method: requete.method, body: lecture ? requete.body : null, duplex: "half"
  });
  const type = "application/x-git-upload-pack-" + (annonce ? "advertisement" : "result");
  if (r.status !== 200 || r.headers.get("Content-Type") !== type) return indisponible();
  return reponse(r.body, 200, {"Content-Type": type});
}

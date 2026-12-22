// Author : Dmytro Shytyi , date 22:12:2026
// Origine canonique sans chemin, identifiants, port ou paramètres.
export function origineValide(s) {
  if (typeof s !== "string" || s.length > 261 || !s.startsWith("https://")) return false;
  const noms = s.slice(8).split(".");
  return noms.length > 1 && /^[a-z]{2,63}$/.test(noms.at(-1))
    && noms.every(n => /^[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?$/.test(n))
    && URL.canParse(s) && new URL(s).origin === s;
}

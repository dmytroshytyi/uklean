// Author : Dmytro Shytyi , date 22:12:2026
// Ne jamais visiter l'URL saisie. Seule la fiche publique du compte GitHub
// déjà authentifié sert à la comparaison, sans transmettre le profil proposé.
export function profilLinkedIn(valeur) {
  if (typeof valeur !== "string" || valeur.length > 1024) return null;
  const chemin = /^https:\/\/(?:(?:www|[a-z]{2})\.)?linkedin\.com\/in\/([^/?#\\]+)\/?(?:[?#].*)?$/i
    .exec(valeur.trim());
  if (!chemin) return null;
  try {
    const identifiant = decodeURIComponent(chemin[1]).normalize("NFC").toLowerCase();
    if (!/^[\p{L}\p{N}][\p{L}\p{N}\p{M}-]{0,149}$/u.test(identifiant)) return null;
    return "linkedin.com/in/" + identifiant;
  } catch {
    return null;
  }
}

export async function comparer(compte, valeur) {
  const profil = profilLinkedIn(valeur);
  if (!profil) return {etat: "invalide"};
  try {
    const r = await fetch("https://api.github.com/users/" + encodeURIComponent(compte) + "/social_accounts", {
      headers: {"User-Agent": "uklean-inscription", Accept: "application/vnd.github+json"},
      redirect: "manual", cache: "no-store", signal: AbortSignal.timeout(4000)
    });
    if (r.ok) {
      const liens = await r.json();
      if (Array.isArray(liens)) {
        const trouve = liens.some(lien => profilLinkedIn(lien?.url) === profil);
        return {profil, etat: trouve ? "present" : "absent"};
      }
    }
  } catch {
    // Une indisponibilité n'est ni un désaccord ni un motif de refus.
  }
  return {profil, etat: "indisponible"};
}

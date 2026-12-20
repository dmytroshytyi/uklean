// Author : Dmytro Shytyi , date 20:12:2026
// La génération produit une source Lean à vérifier séparément.
let moduleAtelier;
async function compilerRecit(texte, dernier = false, suggestions = false) {
  // Réutiliser la compilation. Chaque demande reçoit sa propre mémoire.
  moduleAtelier ??= WebAssembly.compile(Uint8Array.from(atob("__MODULE_WASM__"), c => c.charCodeAt(0)));
  const decodeur = new TextDecoder("utf-8", {fatal: true});
  let api, diagnostic = "";
  const systeme = {
    fd_close: () => 8,
    fd_seek: () => 8,
    random_get(p, n) {
      crypto.getRandomValues(new Uint8Array(api.memory.buffer, p, n));
      return 0;
    },
    fd_write(fd, p, n, ecrits) {
      if (fd !== 2) return 8;
      const memoire = new DataView(api.memory.buffer);
      let total = 0;
      for (let i = 0; i < n; ++i, p += 8) {
        const debut = memoire.getUint32(p, true);
        const taille = memoire.getUint32(p + 4, true);
        diagnostic += decodeur.decode(new Uint8Array(api.memory.buffer, debut, taille), {stream: true});
        total += taille;
      }
      memoire.setUint32(ecrits, total, true);
      return 0;
    }
  };
  const instance = await WebAssembly.instantiate(await moduleAtelier, {wasi_snapshot_preview1: systeme});
  api = instance.exports;
  api._initialize();
  const donnees = new TextEncoder().encode(texte);
  if (!donnees.length || donnees.length > api.capacite())
    throw Object.assign(new Error("Le récit est vide ou trop long."), {code: 2});
  new Uint8Array(api.memory.buffer, api.saisie(), donnees.length).set(donnees);
  const code = api.generer_source(donnees.length, dernier ? 1 : 0, suggestions ? 1 : 0);
  diagnostic += decodeur.decode();
  diagnostic = diagnostic.replace("Forme absente de VESUM", "Forme absente du lexique embarqué");
  if (code)
    throw Object.assign(new Error(diagnostic.trim() || "Génération impossible."), {code});
  const sortie = new Uint8Array(api.memory.buffer, api.source(), 65536);
  const fin = sortie.indexOf(0);
  if (fin <= 0) throw new Error("Source Lean absente ou incomplète.");
  return decodeur.decode(sortie.subarray(0, fin));
}

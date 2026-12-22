// Author : Dmytro Shytyi , date 21:12:2026
// La génération produit une source Lean à vérifier séparément.
let moteurAtelier;

function octetsAtelier(base64) {
  const contenu = atob(base64);
  const octets = new Uint8Array(contenu.length);
  for (let i = 0; i < contenu.length; ++i) octets[i] = contenu.charCodeAt(i);
  return octets;
}

async function decompresser(base64) {
  const archive = new Blob([octetsAtelier(base64)]);
  const flux = archive.stream().pipeThrough(new DecompressionStream("gzip"));
  return new Uint8Array(await new Response(flux).arrayBuffer());
}

async function chargerLexique(api, verbal) {
  const bloc = await decompresser(verbal ? "__VERBES_GZIP__" : "__NOMS_GZIP__");
  const taille = verbal ? __TAILLE_VERBES__ : __TAILLE_NOMS__;
  const adresse = api.reserver_noms(taille, verbal ? 1 : 0);
  if (!adresse) throw new Error("Mémoire insuffisante pour le lexique.");
  const tsv = new Uint8Array(api.memory.buffer, adresse, taille);
  let lu = 0, ecrit = 0;

  // Réutiliser le début du mot de référence et recopier la nouvelle fin.
  function mot(debut, longueur) {
    const commun = longueur - bloc[lu++];
    if (commun < 0) throw new Error("Préfixe de mot invalide.");
    tsv.copyWithin(ecrit, debut, debut + commun);
    ecrit += commun;
    while (bloc[lu] >= 127) {
      const c = bloc[lu++];
      tsv[ecrit++] = c === 127 ? 39 : c;
    }
  }

  // La forme dépend de la précédente. Le lemme dépend de sa propre forme.
  let precedente = 0, longueur = 0;
  while (lu < bloc.length) {
    const debut = ecrit;
    mot(precedente, longueur);
    precedente = debut;
    longueur = ecrit - debut;
    tsv[ecrit++] = 9;
    mot(debut, longueur);
    tsv[ecrit++] = 9;
    tsv[ecrit++] = bloc[lu++];
    tsv[ecrit++] = 10;
  }
  if (lu !== bloc.length || ecrit !== taille) throw new Error("Index des noms incomplet.");
}

async function initialiserAtelier() {
  let api, diagnostic = "", decodeur = new TextDecoder("utf-8", {fatal: true});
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
  const binaire = await decompresser("__MODULE_WASM__");
  const {instance} = await WebAssembly.instantiate(binaire, {wasi_snapshot_preview1: systeme});
  api = instance.exports;
  api._initialize();
  let noms, verbes;

  // Un appel synchrone possède les tampons jusqu’à la copie de son résultat.
  return async (texte, dernier, suggestions) => {
    // Une relation explicite peut être le premier calcul de la page.
    // Dans ce cas, éviter aussi la décompression des deux index.
    const libre = (suggestions === 7 && /^[ \t\n\r]*Відношення\./u.test(texte)) ||
      (suggestions === 5 && /^\?discours\r?\n[ \t\n\r]*Відношення\./u.test(texte));
    if (!libre) {
      await (noms ??= chargerLexique(api, false));
      if ([4, 5, 6, 7].includes(suggestions)) await (verbes ??= chargerLexique(api, true));
    }
    diagnostic = "";
    decodeur = new TextDecoder("utf-8", {fatal: true});
    const donnees = new TextEncoder().encode(texte);
    if (!donnees.length || donnees.length > api.capacite())
      throw Object.assign(new Error("Le récit est vide ou trop long."), {code: 2});
    new Uint8Array(api.memory.buffer, api.saisie(), donnees.length).set(donnees);
    const code = api.generer_source(donnees.length, dernier ? 1 : 0, Number(suggestions));
    diagnostic += decodeur.decode();
    diagnostic = diagnostic.replace("Forme absente de VESUM", "Forme absente du lexique embarqué");
    if (code)
      throw Object.assign(new Error(diagnostic.trim() || "Génération impossible."), {code});
    const sortie = new Uint8Array(api.memory.buffer, api.source(), 524288);
    const fin = sortie.indexOf(0);
    if (fin <= 0) throw new Error("Source Lean absente ou incomplète.");
    return decodeur.decode(sortie.subarray(0, fin));
  };
}

async function compilerRecit(texte, dernier = false, suggestions = false) {
  // Les appels concurrents attendent la même instance et la même décompression.
  moteurAtelier ??= initialiserAtelier();
  const compiler = await moteurAtelier;
  return compiler(texte, dernier, suggestions);
}

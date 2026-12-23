// Author : Dmytro Shytyi , date 23:12:2026
// Mesure hors ligne. Seule la ligne « # text » est envoyée au lecteur.
"use strict";
const fs = require("node:fs");
const vm = require("node:vm");
const lire = nom => fs.readFileSync(nom, "utf8");
const blocs = texte => texte.trimEnd().split(/\r?\n\r?\n/u);
const phrase = bloc => bloc.match(/^# text = (.+)$/mu)?.[1];
const longueur = s => Array.from(s).length;

// Aligner dans l'ordre. Un second « читає » doit garder sa propre position.
function dependancesUD(bloc, texte) {
  if (phrase(bloc) !== undefined && phrase(bloc) !== texte)
    throw Error("Le texte proposé diffère du texte de référence");
  let reste = texte, position = 0, compose;
  const mots = [null];
  for (const ligne of bloc.split(/\r?\n/u)) {
    if (ligne.startsWith("#")) continue;
    const colonnes = ligne.split("\t");
    const [id, forme, , nature, , traits, tete, relation] = colonnes;
    if (colonnes.length !== 10 || !/^\d+([.-]\d+)?$/.test(id))
      throw Error("Ligne CoNLL-U invalide");
    if (id.includes(".")) continue; // Nœud vide sans forme de surface.
    if (Number(id.split("-")[0]) !== mots.length) throw Error("Numérotation discontinue");
    let plage;
    if (!compose) {
      const suite = reste.trimStart();
      position += longueur(reste.slice(0, reste.length - suite.length));
      if (!suite.startsWith(forme)) throw Error("Forme non alignée à la position " + position);
      const debut = position;
      position += longueur(forme);
      reste = suite.slice(forme.length);
      if (id.includes("-")) {
        compose = {premier:mots.length, dernier:Number(id.split("-")[1]), debut, forme};
        if (compose.dernier <= mots.length) throw Error("Intervalle invalide");
        continue;
      }
      plage = [debut, position];
    }
    if (id.includes("-") || !/^\d+$/.test(tete) || relation === "_" || nature === "_")
      throw Error("Dépendance absente ou invalide");
    mots.push({forme, nature, traits, tete:Number(tete), relation, plage});
    // Pour une contraction opaque, conserver les références au dénominateur
    // sans créditer une position arbitraire à ses composants.
    if (compose && mots.length - 1 === compose.dernier) {
      const groupe = mots.slice(compose.premier);
      if (groupe.map(m => m.forme).join("") === compose.forme) {
        let debut = compose.debut;
        for (const m of groupe) {
          m.plage = [debut, debut + longueur(m.forme)];
          debut = m.plage[1];
        }
      }
      compose = undefined;
    }
  }
  if (reste.trim() || compose) throw Error("Phrase incomplète");
  const arcs = [];
  for (let i = 1; i < mots.length; ++i) {
    const m = mots[i], precedent = mots[i-1], chef = mots[m.tete];
    if (chef === m || (m.relation === "root" ? m.tete !== 0 : !chef)) throw Error("Gouverneur invalide");
    if (m.relation !== "nsubj" && m.relation !== "obj") continue;
    const groupe = m.nature === "NOUN" && /\bCase=(Nom|Acc)\b/u.test(m.traits) &&
      precedent?.nature === "ADJ" && precedent.relation === "amod" && precedent.tete === i;
    arcs.push({nom:m.plage, chef:chef.plage, role:m.relation, groupe});
  }
  return arcs;
}

function dependancesLean(code, taille) {
  const liste = code.match(/^def rattachements : [^\n]*?:=\s*\[([^\]]*)\]/mu)?.[1];
  if (liste === undefined) throw Error("La sortie ne contient pas Discours.rattachements");
  const arcs = [];
  const ligne = /\((\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*"(nsubj|obj|nsubj\|obj)"\)/gu;
  if (liste.replace(ligne, "").replace(/[,\s]/gu, "")) throw Error("Dépendance illisible");
  for (const [,a,b,c,d,e,role] of liste.matchAll(ligne)) {
    if (!(+a <= +b && +b < +c && +c <= taille && +d < +e && +e <= taille))
      throw Error("Position hors du texte");
    arcs.push({nom:[+b,+c], chef:[+d,+e], role, groupe:+a < +b});
  }
  return arcs;
}

const bilan = () => ({references:0, propositions:0, ambigus:0, role:0, gouverneur:0, couple:0});
const meme = (x,y) => Boolean(x && y && x[0] === y[0] && x[1] === y[1]);
function compter(b, references, candidats) {
  const propositions = candidats.filter(p => p.role !== "nsubj|obj");
  b.references += references.length;
  b.propositions += propositions.length;
  b.ambigus += candidats.length - propositions.length;
  // Appariement individuel et indépendant pour chacune des trois mesures.
  for (const cle of ["role", "gouverneur", "couple"]) {
    const disponibles = references.slice();
    for (const p of propositions) {
      const i = disponibles.findIndex(r => meme(r.nom,p.nom) &&
        (cle === "gouverneur" || r.role === p.role) && (cle === "role" || meme(r.chef,p.chef)));
      if (i >= 0) { disponibles.splice(i, 1); ++b[cle]; }
    }
  }
}

function mesures(b) {
  const taux = (n,d) => d ? n/d : null;
  const resultat = {references:b.references, propositions:b.propositions, ambigus:b.ambigus};
  for (const cle of ["role", "gouverneur", "couple"]) {
    const n = b[cle];
    resultat[cle] = {corrects:n, precision:taux(n,b.propositions), rappel:taux(n,b.references)};
  }
  return resultat;
}

function moteur(page) {
  const js = lire(page).split('<script id="moteur">')[1].split("</script>")[0];
  return vm.runInNewContext(js+"\ncompilerRecit", {
    atob, TextEncoder, TextDecoder, Blob, Response, DecompressionStream, crypto:require("node:crypto").webcrypto
  });
}

async function mesurer(fichier, option, fichierExterne) {
  if (!fichier || (option === "--udpipe") !== Boolean(fichierExterne))
    throw Error("Usage : node tests/roles-ud.cjs référence.conllu [page.html | --texte | --udpipe sortie.conllu]");
  const source = lire(fichier), references = blocs(source), textes = references.map(phrase);
  if (textes.some(t => !t)) throw Error("Phrase sans texte");
  if (option === "--texte") return console.log(textes.join("\n"));
  const externe = fichierExterne && lire(fichierExterne);
  if (externe === source) throw Error("La référence ne peut pas servir de prédiction");
  const sorties = fichierExterne && blocs(externe);
  if (sorties && sorties.length !== references.length) throw Error("Nombre de phrases différent");
  const compiler = !sorties && moteur(option || "demo/Atelier.html");
  const tous = bilan(), groupes = bilan();
  for (const [i,texte] of textes.entries()) {
    try {
      const predictions = sorties ? dependancesUD(sorties[i], texte) :
        dependancesLean(await compiler("?discours\n"+texte, false, 5), longueur(texte));
      const attendus = dependancesUD(references[i], texte);
      compter(tous, attendus, predictions);
      compter(groupes, attendus.filter(a => a.groupe), predictions.filter(a => a.groupe));
    } catch (e) { throw Error("Phrase " + (i+1) + " : " + e.message); }
  }
  console.log(JSON.stringify({lecteur:sorties?"externe":"uklean", phrases:textes.length,
    tous:mesures(tous), groupes:mesures(groupes)}));
}
function tester() {
  const assert = require("node:assert/strict");
  // Le premier symbole occupe deux unités UTF-16. Les verbes sont homographes.
  const texte = "𝕏 читає нову газету читає";
  const bloc = [
    "1\t𝕏\t_\tPROPN\t_\t_\t2\tnsubj\t_\t_",
    "2\tчитає\t_\tVERB\t_\t_\t0\troot\t_\t_",
    "3\tнову\t_\tADJ\t_\t_\t4\tamod\t_\t_",
    "4\tгазету\t_\tNOUN\t_\tCase=Acc\t2\tobj\t_\t_",
    "5\tчитає\t_\tVERB\t_\t_\t2\tconj\t_\t_"
  ].join("\n");
  const arcs = dependancesUD(bloc, texte);
  assert.deepEqual(arcs[1], {nom:[13,19], chef:[2,7], role:"obj", groupe:true});
  const lireArcs = s => dependancesLean("def rattachements : List T := [\n" + s + "\n]", longueur(texte));
  const bon = lireArcs('(8, 13, 19, 2, 7, "obj")')[0];
  assert.deepEqual(bon, arcs[1]);
  const b = bilan();
  compter(b, arcs, [bon, bon, ...lireArcs('(0, 0, 1, 2, 7, "nsubj|obj")')]);
  assert.deepEqual(b, {references:2, propositions:2, ambigus:1, role:1, gouverneur:1, couple:1});
  compter(b, arcs, lireArcs('(8, 13, 19, 20, 25, "obj"), (0, 0, 1, 2, 7, "obj")'));
  assert.equal(b.role, 2);
  assert.equal(b.gouverneur, 2);
  assert.deepEqual(mesures(b).couple, {corrects:1, precision:0.25, rappel:0.25});
  assert.throws(() => dependancesUD(bloc, texte + "."));
  assert.throws(() => lireArcs('(0, 0, 1, 2, 99, "obj")'));
  assert.throws(() => dependancesLean("", 0));
  const fusion = "1-2\t𝕏читає\t_\t_\t_\t_\t_\t_\t_\t_\n" + bloc;
  assert.deepEqual(dependancesUD(fusion, texte.replace(" ", ""))[0].chef, [1,6]);
  const opaque = dependancesUD(fusion.replace("𝕏читає","А"), texte.replace("𝕏 читає","А"));
  assert.equal(opaque[0].chef, undefined);
  assert.deepEqual(opaque[1].nom, [7,13]);
}
if (process.argv[2] === "--test") tester();
else mesurer(...process.argv.slice(2)).catch(e => { console.error(e.message); process.exitCode = 1; });

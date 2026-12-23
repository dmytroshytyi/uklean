// Author : Dmytro Shytyi , date 22:12:2026
// Diagnostic facultatif. Seul le texte original est transmis au moteur.
"use strict";
const fs = require("node:fs");
const vm = require("node:vm");
const read = path => fs.readFileSync(path, "utf8");
const page = read(process.argv[3] || "demo/Atelier.html");
const js = page.split('<script id="moteur">')[1].split("</script>")[0];
const compiler = vm.runInNewContext(js+"\ncompilerRecit", {
  atob, TextEncoder, TextDecoder, Blob, Response, DecompressionStream, crypto: require("node:crypto").webcrypto
});
const normaliser = mot => mot.toLowerCase().replace(/[ʼ’]/gu, "'").replace(/\s+/gu, " ");

// Consommer chaque correspondance au plus une fois par phrase.
function prendre(liste, condition) {
  const i = liste.findIndex(condition);
  if (i < 0) return 0;
  liste.splice(i, 1);
  return 1;
}

async function mesurer() {
  const bilan = {phrases:0, references:0, proposes:0, retrouves:0, roles:0, rolesCorrects:0,
    liensProposes:0, rolesLocaux:0, liensCorrects:0};
  for (const bloc of read(process.argv[2]).trim().split(/\r?\n\r?\n/u)) {
    const texte = bloc.match(/^# text = (.+)$/mu)?.[1];
    if (!texte) throw Error("Phrase sans texte");
    const code = await compiler("?discours\n"+texte, false, 5);
    ++bilan.phrases;
    const caracteres = Array.from(texte);
    const groupes = Array.from(code.matchAll(/^  \((\d+), (\d+), "([^"]+)", (true|false), (true|false)\)/gm),
      ([,a,b,lemme,Nom,Acc])=>({a:+a,b:+b,forme:normaliser(caracteres.slice(+a,+b).join("")), lemme, Nom, Acc}));
    bilan.proposes += groupes.length;
    const liens = Array.from(code.matchAll(/^  \((\d+), (\d+), (\d+), "([^"]+)", (true|false)\)/gm),
      ([,g,v,f,verbe,s])=>({...groupes[+g],v:+v,f:+f,verbe,role:s==="true"?"sujet":"objet"}));
    bilan.liensProposes += liens.length;
    const argumentsComplets = [];
    for (const ligne of code.split("\n")) {
      if (!/^  ⟨\d+, \d+, \.\w+, (true|false), (true|false), true, ⟨/.test(ligne)) continue;
      for (const [,role,lemme,forme] of ligne.matchAll(/⟨\.(sujet|objet), "([^"]+)", "([^"]+)", ""⟩/g))
        argumentsComplets.push({role,lemme,forme});
    }
    const mots = bloc.split(/\r?\n/u).filter(l=>/^\d+\t/.test(l)).map(l=>l.split("\t"));
    // Exiger les occurrences exactes du nom et du gouverneur, même si
    // une forme se répète. Une référence non alignée reste au dénominateur.
    let curseur=0;
    const positions=new Map();
    for (const mot of mots) {
      const i=texte.indexOf(mot[1],curseur);
      if (i<0) break;
      const a=Array.from(texte.slice(0,i)).length;
      positions.set(mot[0],{a,b:a+Array.from(mot[1]).length,lemme:normaliser(mot[2])});
      curseur=i+mot[1].length;
    }
    for (let i=1;i<mots.length;++i) {
      const adj=mots[i-1], nom=mots[i], cas=nom[5].match(/\bCase=(Nom|Acc)\b/)?.[1];
      if (!cas || nom[3]!=="NOUN" || adj[3]!=="ADJ" || adj[7]!=="amod" || adj[6]!==nom[0]) continue;
      const forme=normaliser(adj[1]+" "+nom[1]), lemme=normaliser(nom[2]);
      ++bilan.references;
      bilan.retrouves += prendre(groupes, g=>g.forme===forme && g.lemme===lemme && g[cas]==="true");
      const role = nom[7]==="nsubj" ? "sujet" : nom[7]==="obj" ? "objet" : null;
      if (!role) continue;
      ++bilan.roles;
      const v=positions.get(nom[6]);
      const j=liens.findIndex(g=>g.a===positions.get(adj[0])?.a && g.b===positions.get(nom[0])?.b &&
        g.lemme===lemme && g[cas]==="true" && g.role===role);
      if (j>=0) {
        ++bilan.rolesLocaux;
        const [g]=liens.splice(j,1);
        if (v && g.v===v.a && g.f===v.b && g.verbe===v.lemme) ++bilan.liensCorrects;
      }
      bilan.rolesCorrects += prendre(argumentsComplets, a=>a.role===role && a.lemme===lemme &&
        (a.forme===forme || a.forme.endsWith(" "+forme)));
    }
  }
  console.log(JSON.stringify(bilan));
}
mesurer().catch(e=>{ console.error(e.message); process.exitCode=1; });

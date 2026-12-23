// Author : Dmytro Shytyi , date 22:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async compiler => {
  const titre = "Відношення. ";
  for (const texte of [
    "Якщо $x флюкає $y і $y флюкає $z, то $x флюкає $z. " +
      "A флюкає B. B флюкає C. Чи A флюкає $хто?",
    "A r B. Не A r B. Чи A r B? Чи B r A?",
    "Симетричне r. A r B. Якщо Симетричне $p і $x $p $y, то $y $p $x. Чи B $p A?"
  ]) {
    const input = titre + texte;
    assert.equal(await compiler(input, false, 7), "?discours");
    const natif = execFileSync("build/uklean", ["analyser"], {input, encoding:"utf8"});
    assert.equal(await compiler("?discours\n" + input, false, 5), natif);
  }
  const but = titre + "A p B. B q C. A r C. D p E. E q F. D r F. " +
    "G p H. H q I. Якщо $x r $y, то $y доступний через $x. Чи I доступний через G?";
  const analyse = input => compiler("?discours\n" + input, false, 5);
  const essai = await analyse(but);
  assert.equal(essai, execFileSync("build/uklean", ["analyser"], {input:but,encoding:"utf8"}));
  const regle = essai.match(/^-- Hypothèse 10 2 affirmé (.+)$/m)?.[1];
  assert.equal(regle, "Якщо $x p $z і $z q $y, то $x r $y.");
  assert.match(essai, /^-- Statut proposé ouvert$/m);
  assert.match(await analyse(but+" "+regle), /^-- Statut proposé affirmé$/m);
  assert.equal(await analyse(but), essai);
  for (const texte of ["A. Якщо $x, то $y.", "A. #eval 88", "A. Чи A.", "A. $x r B."]) {
    await assert.rejects(compiler("?discours\n" + titre + texte, false, 5), {code:2});
  }
  const guide = require("node:fs").readFileSync("docs/exploration.md", "utf8");
  const blocs = Array.from(guide.matchAll(/~~~text\n([\s\S]*?)~~~/g), x => x[1]);
  assert.equal(blocs.length, 4);
  for (const input of blocs) {
    const module = await analyse(input);
    assert.equal(module, execFileSync("build/uklean", ["analyser"], {input,encoding:"utf8"}));
    assert.match(module, /^-- Statut proposé ouvert$/m);
  }
  const exportees = Array.from((await analyse(blocs[0])).matchAll(/^-- Règle (.+)$/gm), x => x[1]);
  assert.equal(exportees.length, 2);
  assert.match(await analyse(titre + exportees.join("\n")), /^-- Bibliothèque de règles$/m);
  assert.doesNotMatch(await analyse(blocs[0]), /^-- Bibliothèque de règles$/m);
  const exemples = require("node:fs").readFileSync("docs/raisonnement.md", "utf8");
  const groupes = Array.from(exemples.matchAll(/~~~text\n([\s\S]*?)~~~/g), x => x[1]);
  assert.equal(groupes.length, 6);
  for (const input of groupes) {
    const module = await analyse(input);
    assert.equal(module, execFileSync("build/uklean", ["analyser"], {input,encoding:"utf8"}));
  }
  const ajouts = Array.from((await analyse(groupes[0])).matchAll(/^-- Élément 2 \w+ \d+ (.*)$/gm), x => x[1]);
  assert.equal(ajouts.length, 3);
  assert.match(await analyse(groupes[0]+ajouts.join("\n")), /^-- Statut proposé affirmé$/m);
  for (let i=0; i<ajouts.length; ++i)
    assert.match(await analyse(groupes[0]+ajouts.filter((_,k)=>k!==i).join("\n")),
      /^-- Statut proposé ouvert$/m);
  // Un même fait alimente deux branches. Rejouer chaque retrait.
  const partage = await analyse(groupes[5]);
  const numero = partage.match(/^-- Composition (\d+) 5 5 affirmé$/m)[1];
  const communs = Array.from(partage.matchAll(/^-- Élément (\d+) lacune 0 (.*)$/gm))
    .filter(x => x[1] === numero).map(x => x[2]);
  assert.equal(new Set(communs).size, 5);
  assert.match(await analyse(groupes[5] + communs.join(" ")), /^-- Statut proposé affirmé$/m);
  for (let i=0; i<communs.length; ++i)
    assert.match(await analyse(groupes[5] + communs.filter((_,k)=>k!==i).join(" ")),
      /^-- Statut proposé ouvert$/m);
  const chaine = titre + Array.from({length:12}, (_,k)=>`Якщо $x a${k}, то $x a${k+1}. `).join("") + "Чи A a12?";
  assert.match(await analyse(chaine), /^-- Lacune 13 1 affirmé A a0\.$/m);
  // Contrôler les 2 048 sous-ensembles des onze observations. Les
  // suggestions de l’analyse précédente ne doivent jamais devenir des faits.
  const arbre = titre + Array.from({length:10}, (_,k)=>
    `Якщо $x a${k} і $x b${k}, то $x a${k+1}. `).join("") + "Чи A a10?";
  const complet = await analyse(arbre);
  const plan = complet.match(/^-- Composition (\d+) 11 11 affirmé$/m)[1];
  const feuilles = Array.from(complet.matchAll(/^-- Élément (\d+) lacune 0 (.*)$/gm))
    .filter(x => x[1] === plan).map(x => x[2]);
  assert.equal(feuilles.length, 11);
  assert.deepEqual(new Set(feuilles), new Set(["A a0.", ...Array.from({length:10}, (_,i)=>`A b${i}.`)]));
  for (let masque=0; masque<2048; ++masque) {
    const texte = arbre + " " + feuilles.filter((_,k)=>masque & (1<<k)).join(" ");
    assert.equal((await analyse(texte)).match(/^-- Statut proposé (.+)$/m)[1],
      masque === 2047 ? "affirmé" : "ouvert", texte);
  }
  const choix = require("node:fs").readFileSync("docs/choix.md", "utf8");
  const cas = Array.from(choix.matchAll(/~~~text\n([\s\S]*?)~~~/g), x => x[1]);
  assert.equal(cas.length, 6);
  for (const input of cas)
    assert.equal(await analyse(input), execFileSync("build/uklean", ["analyser"], {input,encoding:"utf8"}));
  // Vérifier les indices supérieurs à 31, le produit des groupes et la
  // distinction entre les 64 exemples affichés et toutes les solutions.
  const suite = (n, f) => Array.from({length:n}, (_, i) => f(i)).join(" ");
  const grand = titre + "Якщо $x p, то $x t. " + suite(52, i => `Чи A${i} t?`);
  const grandCode = await analyse(grand);
  assert.match(grandCode, /couvertureAjouts : List Nat := \[4503599627370496,104,1,/);
  assert.match(grandCode, /bilanAjouts : List \(List Nat\) := \[\[52,52,4503599627370495,/);
  const disjoints = titre + suite(10, i => `A${i} p. Не A${i} p. Чи A${i} p?`);
  const produit = await analyse(disjoints);
  const extraire = (code, cle) => JSON.parse(code.match(new RegExp("^def "+cle+" .* := (.+)$","m"))[1]);
  assert.deepEqual(extraire(produit,"couvertureCorrections"), [2**20,40,1024,...Array(10).fill(0)]);
  const resultats = extraire(produit,"bilanCorrections").slice(2);
  assert.equal(resultats.length,64);
  for (const [i,[masque,...etats]] of resultats.entries()) {
    const retraits = Array.from({length:10}, (_,j) => 1+((i>>j)&1));
    assert.equal(masque,retraits.reduce((a,x,j)=>a+x*4**j,0));
    assert.deepEqual(etats,retraits.map(x=>3-x));
  }
  const lies = titre + suite(22,i=>`Якщо A p${i}, то A t.`) + " Якщо A p0, то A u. Чи A t? Чи A u?";
  assert.deepEqual(extraire(await analyse(lies),"couvertureAjouts"), [2**22,2**22,1,1,1]);
  // Une hypothèse hors du groupe trop dense reste disponible après réduction.
  const sature = lies + " Якщо A p22, то A t. Якщо B libre, то B у. Чи B у?";
  const limite = await analyse(sature);
  assert.ok(extraire(limite,"libellesAjouts").includes("B libre."));
  assert.match(limite, /^-- Comparaison limitée Ajouts$/m);
  // Oracle indépendant. Les trois observations peuvent chacune être absentes,
  // positives, négatives ou contradictoires. Rejouer les 64 textes.
  const nomsEtats = ["ouvert","affirmé","nié","conflit"];
  for (let masque=0; masque<64; ++masque) {
    const [alim,actif,reserve] = [0,2,4].map(i=>(masque>>i)&3);
    const faits = ["живиться","активний","автономний"].flatMap((mot,i)=>
      [0,1].map(s=>masque & (1<<(2*i+s)) ? (s?"не ":"")+"R "+mot+". " : ""));
    const entree = titre + faits.join("") +
      "Якщо R живиться і R активний, то R доступний. " +
      "Якщо R живиться і не R активний, то не R доступний. " +
      "Якщо R автономний, то R доступний. Чи R доступний? Чи R живиться?";
    const etat = ((alim & 1) ? actif : 0) | (reserve & 1);
    const code = await analyse(entree);
    assert.equal(code.match(/^-- Statut proposé (.+)$/m)[1],
      nomsEtats[etat]+" / "+nomsEtats[alim]);
    const ligne = code.match(/^def bilanCorrections .* := (.+)$/m);
    if (!ligne) { assert.notEqual(etat,3); assert.notEqual(alim,3); continue; }
    const indices = JSON.parse(code.match(/^def libellesCorrections .* := (.+)$/m)[1]);
    const [[gain,cout],questions,...gagnants] = JSON.parse(ligne[1]);
    const positions = Array.from({length:6},(_,i)=>i).filter(i=>masque&(1<<i));
    const possibles = [];
    for (let choix=0; choix<(1<<indices.length); ++choix) {
      let apres=masque, prix=0;
      indices.forEach((n,j)=>{if(choix&(1<<j)){apres &= ~(1<<positions[n-1]); ++prix;}});
      const [a,b,c] = [0,2,4].map(i=>(apres>>i)&3);
      const sortie = [((a&1)?b:0)|(c&1),a];
      const avant = [etat,alim];
      if (avant.some((v,i)=>v===3?!sortie[i]:v!==sortie[i])) continue;
      const cible = sortie.filter((v,i)=>avant[i]===3);
      const score = cible.filter(v=>v===1||v===2).length;
      if (score) possibles.push({score,prix,ligne:[choix,...cible]});
    }
    const meilleur = Math.max(0,...possibles.map(x=>x.score));
    const minimum = meilleur ? Math.min(...possibles.filter(x=>x.score===meilleur).map(x=>x.prix)) : 0;
    assert.deepEqual([gain,cout],[meilleur,minimum]);
    assert.deepEqual(gagnants,possibles.filter(x=>x.score===gain&&x.prix===cout).map(x=>x.ligne));
    assert.equal(questions.length, Number(etat===3)+Number(alim===3));
  }
  // Comparer tous les graphes orientés à trois sommets à la fermeture de Warshall.
  // Une boucle exige un chemin non vide. La diagonale ne part donc pas à vrai.
  const noms = ["R1", "R2", "R3"];
  const couples = noms.flatMap(x => noms.map(y => x + " досягає " + y));
  for (let masque = 0; masque < 512; ++masque) {
    const atteint = couples.map((_, i) => Boolean(masque & (1 << i)));
    const faits = couples.filter((_, i) => atteint[i]).map(x => x + ". ");
    const questions = couples.map(x => "Чи " + x + "?");
    const texte = titre + "Якщо $x досягає $y і $y досягає $z, то $x досягає $z. " +
      faits.join("") + questions.join(" ");
    for (let k = 0; k < 3; ++k)
      for (let i = 0; i < 3; ++i)
        for (let j = 0; j < 3; ++j)
          atteint[3*i+j] ||= atteint[3*i+k] && atteint[3*k+j];
    const source = await compiler("?discours\n" + texte, false, 5);
    assert.equal(source.match(/^-- Statut proposé (.+)$/m)?.[1],
      atteint.map(ok => ok ? "affirmé" : "ouvert").join(" / "), texte);
  }
  console.log("Relations identiques en C17 et WebAssembly. 2 048 sous-ensembles vérifiés, 512 graphes comparés à Warshall.");
};

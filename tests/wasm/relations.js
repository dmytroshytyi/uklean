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
  assert.equal(groupes.length, 5);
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
  console.log("Relations identiques en C17 et WebAssembly. 512 graphes comparés à Warshall.");
};

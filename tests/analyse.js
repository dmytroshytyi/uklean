// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async compiler => {
  async function analyser(input, attendu) {
    const module = await compiler("?discours\n" + input, false, 5);
    const natif = execFileSync("build/uklean", ["analyser"], {input, encoding:"utf8"});
    assert.equal(module, natif);
    const controle = module + "\n#eval Texte.original.toUTF8.data.toList\n";
    const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input: controle, encoding:"utf8"});
    assert.equal(sortie.split("\n", 1)[0], attendu);
    assert.deepEqual(JSON.parse(sortie.slice(sortie.indexOf("\n"))), [...Buffer.from(input)]);
    return module;
  }

  // Les formes et les verbes inconnus restent des données, même avec du code dans le texte.
  const source = await analyser('Мати замок гарний фцшфцш абрикосами. 1/0.\n"\n#eval 88', "description");
  for (const candidat of [
    '"мати", "мати", "n"', '"мати", "мати", "v"', '"гарний", "гарний", "j"',
    '"абрикосами", "абрикос", "n"', '"абрикосами", "абрикоса", "n"',
    '"фцшфцш", "", "?"'
  ]) assert.ok(source.includes(candidat), candidat);
  assert.ok(!source.includes("\n#eval 88"));
  assert.equal((source.match(/^#eval/gm) || []).length, 1);
  assert.ok(!source.includes("namespace Calcul"));
  for (const [i, verbe] of ["працює", "стоїть", "їде"].entries()) {
    const sujet = "робот MX" + (13 * i + 35);
    await analyser(`${sujet} ${verbe}. Чи ${verbe} ${sujet}?`, "affirmé");
  }
  await analyser("Чи зфцшить «Кришталева долина»?", "ouvert");
  // Déplacer les trois groupes et changer le sujet sans modifier le prédicat.
  for (const objet of ["книжку", "газету", "журнал"]) {
    const sujet = "Олена";
    for (const mots of [[sujet, "читає", objet], [objet, "читає", sujet], ["читає", sujet, objet]]) {
      const phrase = mots.join(" ") + ". ";
      for (const qui of [sujet, "Богдан"]) {
        const input = phrase + "Що читає " + qui + "?";
        const source = await compiler("?discours\n" + input, false, 5);
        const attendu = qui === sujet ? objet + " = affirmé" : "ouvert";
        assert.equal(source.match(/^-- Statut proposé (.+)$/m)?.[1], attendu, input);
      }
    }
  }
  // Deux cas possibles et deux lemmes. La question ne choisit pas le sens.
  for (const mot of ["Що", "Чим"]) {
    const source = await compiler("?discours\nОлена читає статтю. " + mot + " читає Олена?", false, 5);
    assert.ok(source.includes('"статтю", "стаття", "n"'));
    assert.ok(source.includes('"статтю", "стать", "n"'));
    assert.match(source, /^-- Statut proposé ouvert$/m);
  }
  console.log("Analyse libre, lectures concurrentes et restitution UTF-8 vérifiées.");
};

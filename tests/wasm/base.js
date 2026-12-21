// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  const lignes = fs.readFileSync("tests/fractions_liees.tsv", "utf8").split("\n");
  const texte = lignes.find(x => x.includes("своєї землі")).split("\t")[1];
  const lean = input => execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
                                    {input, encoding:"utf8", timeout:90000}).trim();
  for (const [mode, montant] of [["?base", "90\n105"], ["?base oui", "90"], ["?base non", "105"]]) {
    const input = mode + "\n" + texte;
    const source = await compiler(input, false, 5);
    assert.equal(source, execFileSync("build/uklean", ["formule"],
                 {input, encoding:"utf8", timeout:90000, stdio:["pipe","pipe","pipe"]}));
    assert.match(source, /theorem distinction : initiale ≠ solde/);
    assert.equal(source.includes("def solution"), mode !== "?base");
    assert.equal(lean(source), montant);
  }
  for (const entree of [
      "?base oui 90\n" + texte,
      "?base\n" + texte.replace("своєї", "початкової"),
      "?base\n" + texte.replace("1/4", "3/4"),
      "?base\n" + texte.replace("1/4", "0/4"),
      "?base\n" + texte.replace("2 долари", "0 доларів"),
      "?base non\n" + texte.replace("2 долари", "2 гривні"),
      "?composition\n" + texte]) {
    await assert.rejects(compiler(entree, false, 5), {code:2}, entree);
  }
  console.log("Deux bases, deux réponses et sept refus vérifiés.");

  const cas = fs.readFileSync("tests/semaines.tsv", "utf8").trim().split("\n")
                .filter(x => !x.startsWith("#")).map(x => x.split("\t"));
  assert.equal(cas.length, 4);
  const [papier, paie, livraison, location] = cas.map(t => t[2]);
  cas.push(["360", "450", papier.replace("2 блоки", "3 блоки")],
           ["2800", "3500", paie.replace("п’ять", "чотири")],
           ["80", "100", livraison.replace("40 троянд", "45 троянд")],
           ["498", "1245/2", location.replace("10 учнів", "11 учнів")]);
  for (const [a, b, phrase] of cas) {
    for (const [mode, attendu] of [["?semaines", a+"\n"+b], ["?semaines 4", a], ["?semaines 5", b]]) {
      const input = mode+"\n"+phrase;
      const source = await compiler(input, false, 5);
      assert.equal(source, execFileSync("build/uklean", ["formule"],
                   {input, encoding:"utf8", timeout:90000, stdio:["pipe","pipe","pipe"]}));
      assert.match(source, /theorem distinction : quatre ≠ cinq/);
      assert.equal(source.includes("def solution"), mode !== "?semaines");
      assert.equal(lean(source), attendu);
    }
  }
  for (const phrase of [papier, paie, livraison, location])
    await assert.rejects(compiler("?composition\n"+phrase, false, 5), {code:2});
  const refus = [papier.replace("2 блоки", "0 блоків"),
    papier.replace("блоці", "пакеті"), papier.replace("блоці паперу", "блоці картону"),
    papier.replace("щомісяця", "за чотири тижні"), papier.replace("щомісяця", "за місяць (4 тижні)"),
    paie.replace("п’ять", "вісім"), paie.replace("300 доларів", "300 гривень"),
    paie.replace("дуже добре", "не дуже добре"), livraison.replace("40 троянд", "65 троянд"),
    livraison.replace("15 троянд", "15 лілій"), location.replace("3 дні", "8 днів"),
    location.replace("учнів,", "викладачів,"), location.replace("за учня", "за годину")];
  for (const phrase of refus)
    await assert.rejects(compiler("?semaines\n"+phrase, false, 5), {code:2}, phrase);
  for (const mode of ["?semaines 0", "?semaines 4 240", "?semaines 5#eval", "?base oui"])
    await assert.rejects(compiler(mode+"\n"+papier, false, 5), {code:2}, mode);
  console.log("Huit cadences, vingt-quatre modules Lean et vingt-et-un refus vérifiés.");
};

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
};

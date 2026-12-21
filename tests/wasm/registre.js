// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {spawnSync, execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  let n=0, refus=0;
  for (const ligne of fs.readFileSync("tests/registre.tsv","utf8").trimEnd().split("\n")) {
    if (ligne.startsWith("#")) continue;
    const [valeur, texte]=ligne.split("\t");
    const natif=spawnSync("build/uklean",["registre"],{input:texte,encoding:"utf8",timeout:60000});
    const compilerTexte=()=>compiler("?registre\n"+texte,false,5);
    if (valeur==="REFUS") {
      assert.equal(natif.status,2,texte);
      assert.equal(natif.stdout,"",texte);
      await assert.rejects(compilerTexte(),{code:2});
      ++refus;
      continue;
    }
    assert.equal(natif.status,0,texte+natif.stderr);
    const input=await compilerTexte();
    assert.equal(input,natif.stdout,texte);
    assert.match(input,/theorem reponseUnique/);
    const resultat=execFileSync("lean",["--stdin","-DwarningAsError=true"],{input,encoding:"utf8"});
    assert.equal(resultat.trim(),valeur,texte);
    ++n;
  }
  console.log(n,"registres vérifiés dans Lean et",refus,"refus.");
};

// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {spawnSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  let calculs=0, refus=0;
  for(const ligne of fs.readFileSync("tests/donnees.tsv","utf8").trim().split("\n")){
    if(ligne.startsWith("#"))continue;
    const [attendu,texte]=ligne.split("\t");
    const input="?donnees\n"+texte;
    const natif=spawnSync("build/uklean",["formule"],{input,encoding:"utf8",timeout:90000});
    if(attendu==="REFUS"){
      assert.equal(natif.status,2,texte);
      assert.equal(natif.stdout,"");
      await assert.rejects(compiler(input,false,5),{code:2},texte);
      ++refus;
      continue;
    }
    assert.equal(natif.status,0,natif.stderr+texte);
    assert.equal(natif.stderr.trim(),attendu,texte);
    assert.equal(await compiler(texte,false,7),"?donnees",texte);
    const code=await compiler(input,false,5);
    assert.equal(code,natif.stdout);
    assert.match(code,/^theorem resultat : modele solution/m);
    assert(!code.includes("-- Convention scolaire."));
    ++calculs;
  }
  assert(calculs>=39 && refus>=12);
  console.log(calculs,"calculs avec données explicites et",refus,"refus vérifiés.");
};

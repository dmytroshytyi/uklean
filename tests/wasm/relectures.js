// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {spawnSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  const lignes=fs.readFileSync("tests/relectures.tsv","utf8").trim().split("\n");
  let calculs=0, refus=0;
  for(const ligne of lignes){
    if(ligne.startsWith("#"))continue;
    const [a,b,texte]=ligne.split("\t");
    for(const [mode,attendu] of [["?lecture oui",a],["?scolaire",b]]){
      const input=mode+"\n"+texte;
      const natif=spawnSync("build/uklean",["formule"],{input,encoding:"utf8",timeout:90000});
      if(attendu==="REFUS"){
        assert.equal(natif.status,2,input);
        assert.equal(natif.stdout,"");
        await assert.rejects(compiler(input,false,5),{code:2},input);
        ++refus;
        continue;
      }
      assert.equal(natif.status,0,natif.stderr+input);
      assert.equal(natif.stderr.trim(),attendu,input);
      const code=await compiler(input,false,5);
      assert.equal(code,natif.stdout);
      assert.match(code,/^theorem montants : premiere = .+ ∧ seconde = /m);
      assert.equal(code.includes("-- Convention scolaire."),mode==="?scolaire");
      ++calculs;
    }
  }
  assert(calculs>=24 && refus>=12);
  console.log(calculs,"lectures vérifiées dans Lean et",refus,"refus.");
};

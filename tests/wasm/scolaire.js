// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {spawnSync} = require("node:child_process");
const fs = require("node:fs");

const lignes = nom => fs.readFileSync("tests/"+nom+".tsv", "utf8").trim().split("\n")
  .filter(l => !l.startsWith("#")).map(l => l.split("\t"));

module.exports = async function(compiler) {
  // Les mêmes règles doivent suivre les variantes, y compris les fractions.
  const cas = lignes("semaines").map(([quatre,,texte]) => [quatre, texte]);
  const terrain = lignes("fractions_liees").find(([,t]) => t.includes("своєї землі"));
  cas.push(["105", terrain[1]], ...lignes("conditions"));
  const charges = lignes("hypotheses");
  // Les essais sont organisés en deux séries de seize familles.
  const seconde = new Set([0,1,6,9,10,13,15]);
  assert.equal(charges.length, 32);
  charges.forEach(([a,b,t],i) => cas.push([seconde.has(i%16)?b:a,t]));
  const refus = ["?scolaire oui", "?scolaire 42", "?scolaire #eval", "?scolairex"]
    .map(mode => mode+"\n"+charges[0][2]);
  let n=0;
  for(const [attendu,texte] of cas){
    const input="?scolaire\n"+texte;
    if(attendu==="REFUS"){refus.push(input);continue}
    const code=await compiler(input,false,5);
    const natif=spawnSync("build/uklean",["formule"],{input,encoding:"utf8",timeout:90000});
    assert.equal(natif.status,0,natif.stderr);
    assert.equal(code,natif.stdout);
    assert.match(code,/^-- Convention scolaire[.] .+$/m);
    assert.match(code,/^theorem lecture : Registre.solution = Registre\./m);
    assert(!code.includes("Hypothèse acceptée explicitement"));
    assert.equal(natif.stderr.trim(),attendu,texte);
    ++n;
  }
  for(const input of refus){
    await assert.rejects(compiler(input,false,5),{code:2},input);
    const resultat=spawnSync("build/uklean",["formule"],{input,encoding:"utf8",timeout:90000});
    assert.equal(resultat.status,2,input);
    assert.equal(resultat.stdout,"");
  }
  console.log(n,"calculs scolaires vérifiés dans Lean et",refus.length,"refus.");
};

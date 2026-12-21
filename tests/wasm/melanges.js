// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

// La première boisson contient 3/4 d'eau et la seconde 1/3.
// Le contrôle en douzièmes utilise des entiers, même si le résultat est fractionnaire.
module.exports = async function(compiler) {
  let n=0, refus=0;
  const preuves=[];
  for (const a of [12,16]) for (const b of [9,15]) {
    const debut="Я маю "+a+" літрів яблучного напою, який на три чверті складається з води, "+
      "і хочу додати його до "+b+" літрів сливового напою, який на одну третину складається з води. ";
    for (const [mot,perte] of [["один літр",1],["два літри",2]]) {
      const phrase=debut+"Я проливаю "+mot+" ";
      const total=a+b-perte;
      const question=volume=>" напою. Скільки води в залишкових "+volume+" літрах?";
      const lire=texte=>compiler("?composition\n"+texte,false,5);
      for (const [boisson,taux] of [["яблучного",9],["сливового",4]]) {
        const base=phrase+boisson;
        const texte=base+question(total);
        const relation=await compiler(texte,false,6);
        assert.equal(relation,"?composition",texte);
        const source=await lire(texte);
        const attendu=9*a+4*b-taux*perte;
        const nom="Melange"+(++n);
        preuves.push("namespace "+nom+"\n"+source.replace("import Std\n","").replace(/^#eval .*$/gm,"")+
          "\nexample : Registre.solution * 12 = "+attendu+" := by decide +kernel\nend "+nom);
        await assert.rejects(lire(base+question(total+1)),{code:2},base);
        ++refus;
      }
      await assert.rejects(lire(phrase+"вишневого"+question(total)),{code:2},phrase);
      ++refus;
    }
  }
  execFileSync("lean",["--stdin","-j1","-DwarningAsError=true"],
               {input:"import Std\n"+preuves.join("\n"),encoding:"utf8",timeout:120000});
  console.log(n,"mélanges vérifiés dans Lean et",refus,"refus.");
};

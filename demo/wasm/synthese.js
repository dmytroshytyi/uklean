// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  for (const [jeu, type] of [["synthese", "?synthese "], ["effectifs", "?effectif "]]) {
    const lignes = fs.readFileSync("tests/"+jeu+".tsv", "utf8").trimEnd().split("\n");
    let n=0;
    for (const ligne of lignes) {
      if (ligne.startsWith("#")) continue;
      const [valeur, texte] = ligne.split("\t");
      if (valeur === "REFUS") {
        await assert.rejects(compiler(texte,false,7),e=>[2,3].includes(e.code),texte);
        continue;
      }
      const f=await compiler(texte,false,7);
      assert.ok(f.startsWith(type), texte);
      const input=await compiler(f+"\n"+texte,false,5);
      const sortie=execFileSync("lean",["--stdin","-DwarningAsError=true"],
                                {input,encoding:"utf8",timeout:60000});
      assert.equal(sortie.trim().split("\n").join(","),valeur,texte);
      if (valeur.includes(",")) assert.match(input,/theorem (nonUnicite|ambiguite)/);
      await assert.rejects(compiler(f+"0\n"+texte,false,5), {code:3});
      ++n;
    }
    console.log(jeu,n,"programmes vérifiés dans Lean.");
  }
};

// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");

// Même ordre de lecture que dans la page. Les refus logiques de la première
// grammaire ne sont jamais interprétés une seconde fois.
module.exports = async function(compiler) {
  async function produire(texte) {
    let uk = texte.split(/(?<=[.?!])\s+/).join("\n") + "\n";
    let autres;
    try {
      autres = await compiler(uk, false, true);
    } catch (e) {
      if (e.code !== 2) throw e;
      const calcul = await compiler(texte, false, 3);
      assert.match(calcul, /^[0-9 +*/()-]+$/);
      uk = "Обчисли " + calcul + ".\n";
      autres = await compiler(uk, false, true);
    }
    return compiler(uk + autres);
  }

  let succes = 0, refus = 0;
  for (const ligne of fs.readFileSync("tests/prose.tsv", "utf8").trimEnd().split("\n")) {
    if (ligne.startsWith("#")) continue;
    const [valeur, texte] = ligne.split("\t");
    if (valeur === "REFUS") {
      await assert.rejects(produire(texte), e => e.code === 2 || e.code === 3, texte);
      ++refus;
      continue;
    }
    const input = await produire(texte);
    const resultat = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input, encoding: "utf8", timeout: 60000});
    assert.equal(resultat, valeur + "\n", texte);
    ++succes;
  }
  const exemple = fs.readFileSync("exemples/recits/prose.txt", "utf8").trimEnd().split("\n")[1];
  const natif = execFileSync("build/uklean", ["semantique", "--auto"],
    {input: exemple, encoding: "utf8", timeout: 60000});
  assert.equal(await produire(exemple), natif);
  assert.match(natif, /#eval \(25 \+ 6 : Nat\)/);
  console.log("Prose ukrainienne, " + succes + " résultats Lean et " + refus + " refus vérifiés.");
};

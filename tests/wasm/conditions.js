// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  const essais = fs.readFileSync("tests/conditions.tsv", "utf8").trim().split("\n")
    .filter(x => !x.startsWith("#")).map(x => x.split("\t"));
  let n = 0, refus = 0, modules = [], sorties = [];
  for (const [valeur, texte] of essais) {
    for (const mode of ["?condition", "?condition oui"]) {
      const input = mode + "\n" + texte;
      if (valeur === "REFUS") {
        await assert.rejects(compiler(input, false, 5), {code:2}, input);
        ++refus;
        continue;
      }
      const code = await compiler(input, false, 5);
      assert.equal(code, execFileSync("build/uklean", ["formule"],
                   {input, encoding:"utf8", timeout:90000, stdio:["pipe","pipe","pipe"]}));
      assert.match(code, /^-- Question[.] .+[?]$/m);
      assert.equal(code.includes("def solution"), mode === "?condition oui");
      assert.equal(code.includes("theorem lecture"), mode === "?condition oui");
      ++n;
      modules.push("namespace Condition" + n + "\n" + code.replace("import Std\n","") + "\nend Condition" + n);
      sorties.push(valeur);
    }
  }
  for (const mode of ["?condition non", "?condition oui 17", "?condition #eval", "?conditionoui"]) {
    await assert.rejects(compiler(mode + "\n" + essais[0][1], false, 5), {code:2});
    ++refus;
  }
  const input = "import Std\n" + modules.join("\n");
  const resultats = execFileSync("lean", ["--stdin", "-j1", "-DwarningAsError=true"],
                                 {input, encoding:"utf8", timeout:90000});
  assert.deepEqual(resultats.trim().split("\n"), sorties);
  console.log(n, "modules conditionnels et", refus, "refus vérifiés.");
};

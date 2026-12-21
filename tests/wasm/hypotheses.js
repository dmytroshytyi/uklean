// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync, spawnSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  const essais = fs.readFileSync("tests/hypotheses.tsv", "utf8").trim().split("\n")
    .filter(x => !x.startsWith("#")).map(x => x.split("\t"));
  let lot = [], sorties = [], n = 0;
  function verifier() {
    const input = "import Std\n" + lot.join("\n");
    const resultats = execFileSync("lean", ["--stdin", "-j1", "-DwarningAsError=true"],
                                   {input, encoding:"utf8", timeout:90000});
    assert.deepEqual(resultats.trim().split("\n"), sorties);
    lot = [];
    sorties = [];
  }
  for (const [oui, non, recit] of essais) {
    assert.notEqual(oui, non);
    for (const [mode, attendu] of [["?lecture", [oui, non]], ["?lecture oui", [oui]], ["?lecture non", [non]]]) {
      const input = mode + "\n" + recit;
      const code = await compiler(input, false, 5);
      assert.equal(code, execFileSync("build/uklean", ["formule"],
                   {input, encoding:"utf8", timeout:90000, stdio:["pipe","pipe","pipe"]}));
      assert.match(code, /^-- Question[.] .+[?]$/m);
      assert.match(code, /theorem distinction : premiere ≠ seconde/);
      assert.equal(code.includes("def solution"), attendu.length === 1);
      if (attendu.length === 1) assert(code.includes("theorem lecture : Registre.solution = Registre." +
        (mode.endsWith("oui") ? "premiere" : "seconde")));
      ++n;
      lot.push("namespace Lecture" + n + "\n" + code.replace("import Std\n","") + "\nend Lecture" + n);
      sorties.push(...attendu);
      if (lot.length === 12) verifier();
    }
  }
  if (lot.length) verifier();

  const refus = [
    [0, "80 плитняків", "78 плитняків"], // Même nombre de camions.
    [0, "2000 фунтів", "2000 кілограмів"], [0, "80 плитняків", "80 яблук"],
    [0, "2000 фунтів", "0 фунтів"], [0, "75 фунтів", "7500 фунтів"],
    [1, "500", "200"], [2, "ставку", "річну ставку"], [2, "3,650", "3,65"],
    [3, "1/4", "1/3"], [4, "19 липня", "31 квітня"], [5, "чотирьом", "трьом"],
    [6, "дюйма", "метра"], [7, "2/3", "1/2"], [8, "4 години", "25 годин"],
    [9, "2010", "2007"], [9, "2010", "2020"], [9, "21%", "40%"],
    [10, "325", "525"], [10, "протягом", "щодня протягом"],
    [11, "20%", "40%"], [11, "обидва", "не обидва"],
    [12, "дев'ятого", "восьмого"], [13, "$40", "€40"],
    [14, "один рік", "два роки"], [15, "3 яйця", "3 яблука"]
  ].map(([i, de, vers]) => {
    const texte = essais[i][2].replace(de, vers);
    assert.notEqual(texte, essais[i][2]);
    return "?lecture\n" + texte;
  });
  for (const mode of ["?lecture oui 42", "?lecture non #eval", "?lecture 1", "?lectureoui", "?lecture oui\n#eval 4"])
    refus.push(mode + "\n" + essais[0][2]);
  for (const input of refus) {
    await assert.rejects(compiler(input, false, 5), {code:2}, input);
    const sortie = spawnSync("build/uklean", ["formule"], {input, encoding:"utf8", timeout:90000});
    assert.equal(sortie.status, 2, input);
    assert.equal(sortie.stdout, "");
  }
  console.log(essais.length, "paires de lectures,", n, "modules Lean et", refus.length, "refus vérifiés.");
};

// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync, spawnSync} = require("node:child_process");

function ordres(blocs) {
  if (!blocs.length) return [[]];
  return blocs.flatMap((bloc, i) =>
    ordres(blocs.filter((_, j) => i !== j)).map(suite => [bloc, ...suite]));
}

module.exports = async function(compiler) {
  let total = 0;
  for (const [sujet, datif, signe, reponse] of [
    ["Олена", "Оксані", "-", 7], ["Оксана", "Олені", "+", 17]
  ]) {
    const modules = [];
    for (const ordre of ordres([sujet, "віддала", datif, "5 яблук"])) {
      const texte = "В Олени було 12 яблук. "+ordre.join(" ")+". Скільки яблук тепер має Олена?";
      assert.equal(await compiler(texte, false, 7), "?don", texte);
      const code = await compiler("?don\n"+texte, false, 5);
      assert.ok(code.includes("def ukrainien : Nat := 12 "+signe+" 5"), texte);
      assert.ok(code.includes("theorem resultat : ukrainien = "+reponse+" :="), texte);
      if (!modules.length) {
        const natif = execFileSync("build/uklean", ["semantique", "--auto"], {
          input:texte+"\r\n", encoding:"utf8", stdio:["pipe","pipe","pipe"], timeout:90000
        });
        assert.equal(natif, code);
      }
      modules.push(code);
      ++total;
    }
    const lean = ["--stdin", "-j1", "-DwarningAsError=true"];
    const input = "import Std\n"+modules.map((code, i) =>
      "namespace Ordre"+i+"\n"+code.replace("import Std\n", "")+"\nend Ordre"+i+"\n").join("");
    const sortie = execFileSync("lean", lean, {input, encoding:"utf8", timeout:90000});
    assert.equal(sortie, (reponse+"\n").repeat(24));

    // Une opération erronée et sa réponse cohérente passent le seul
    // contrôle arithmétique. Le contrôle des rôles doit les rejeter.
    const inverse = reponse === 7 ? 17 : 7;
    const faux = modules[0].replace("12 "+signe+" 5", inverse === 7 ? "12 - 5" : "12 + 5")
      .replace("ukrainien = "+reponse, "ukrainien = "+inverse);
    const seul = faux.replace(/theorem sujet[^]*?(?=theorem resultat)/, "");
    assert.equal(execFileSync("lean", lean, {input:seul, encoding:"utf8"}), inverse+"\n");
    for (const altere of [faux, modules[0].replace('def datif : String × String := ("', '$&х')]) {
      assert.notEqual(altere, modules[0]);
      const controle = spawnSync("lean", lean, {input:altere, encoding:"utf8", timeout:90000});
      assert.equal(controle.status, 1);
      assert.match(controle.stdout, /error:/);
    }
  }
  // Le marqueur seul ne permet ni de choisir un signe ni de fournir du Lean.
  const recit = "В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?";
  for (const texte of [recit.replace("має Олена", "має Оксана"),
                        recit.replace("Олені", "Марії"), recit+"\n#eval 17", "12+5"]) {
    await assert.rejects(compiler("?don\n"+texte, false, 5), e => [2,3].includes(e.code), texte);
  }
  console.log(total, "ordres vérifiés dans Lean et quatre certificats altérés refusés.");
};

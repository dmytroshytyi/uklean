// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync, spawnSync} = require("node:child_process");

module.exports = async function(compiler) {
  // Choisir les effectifs avant de rédiger la question. Changer la cible
  // et l'ordre des espèces sans toucher au nombre total de pattes.
  const lots = [];
  for (const [oiseaux, autres] of [[4, 7], [15, 5], [12, 12], [0, 77]]) {
    for (const liste of ["качки, або кози", "кози, або качки"]) {
      const debut = "На фермі є " + (oiseaux + autres) + " тварин, всі або " + liste +
        ". Вони мають у цілому " + (2*oiseaux + 4*autres) + " ніг. Скільки з цих тварин є ";
      lots.push([debut+"качками?", oiseaux], [debut+"козами?", autres]);
    }
  }
  for (const [mot, n] of [["вдвічі", 2], ["втричі", 3]]) {
    for (const k of [3, 10, 57]) {
      const debut = "Фермер Тарас має " + ((1+n)*k) +
        " тварин на своїй фермі, всі вони або гуси, або кролі. У нього " + mot + " більше ";
      const fin = ". Скільки ніг у тварин разом?";
      lots.push([debut+"гусей, ніж кролів"+fin, k*(2*n+4)], [debut+"кролів, ніж гусей"+fin, k*(2+4*n)]);
    }
  }
  const modules = [];
  for (const [texte, valeur] of lots) {
    assert.equal(await compiler(texte, false, 6), "?ferme");
    const code = await compiler("?ferme\n"+texte, false, 5);
    assert.ok(code.includes("theorem resultat : reponse = "+valeur+" := by decide +kernel"));
    assert.ok(code.includes("theorem reponseUnique"));
    if (modules.length % 7 === 0) {
      const natif = execFileSync("build/uklean", ["semantique", "--auto"], {
        input:texte+"\r\n", encoding:"utf8", stdio:["pipe","pipe","pipe"], timeout:90000
      });
      assert.equal(code, natif);
    }
    const nom = "FermeTest" + modules.length;
    modules.push("namespace "+nom+"\n"+code.replace("import Std\n", "")+"\nend "+nom);
  }
  const lean = ["--stdin", "-DwarningAsError=true"];
  for (let i=0; i<modules.length; i+=7) {
    const input = "import Std\n"+modules.slice(i,i+7).join("\n")+"\n";
    const sortie = execFileSync("lean", lean, {input, encoding:"utf8", timeout:90000});
    assert.equal(sortie.trim(), lots.slice(i,i+7).map(x=>x[1]).join("\n"));
  }
  // Une modification du premier octet doit invalider le certificat.
  const altere = modules[0].replace(/def original : List UInt8 := \[\d+,/, "def original : List UInt8 := [0,");
  assert.notEqual(altere, modules[0]);
  const controle = spawnSync("lean", lean, {input:"import Std\n"+altere+"\n", encoding:"utf8", timeout:90000});
  assert.equal(controle.status, 1);
  assert.match(controle.stdout, /error:/);
  const a = lots[0][0], b = lots.at(-1)[0];
  const refus = [a.replace("36 ніг", "35 ніг"), a.replace("36 ніг", "46 ніг"),
    a.replace("кози", "гуси"), a.replace("качками", "курми"), a.replace("всі", "не всі"),
    a.replace("На ", "На  "), a.replace("Вони", "вони"), a.replace("11", "011"),
    a+"\n#eval 0", a+"\0", a+"\n\n", b.replace("втричі", "вчетверо"),
    b.replace("228", "229"), b.replace("ніж гусей", "ніж кролів")];
  for (const texte of refus) {
    assert.notEqual(texte, a);
    assert.notEqual(texte, b);
    await assert.rejects(compiler("?ferme\n"+texte, false, 5), {code:2}, texte);
  }
  console.log(lots.length, "modèles de ferme et", refus.length, "refus contrôlés.");
};

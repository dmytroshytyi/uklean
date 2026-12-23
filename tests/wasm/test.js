// Author : Dmytro Shytyi , date 20:12:2026
// Contrôles sous Node sans dépendance externe. Lancer depuis la racine.
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");
const {runInNewContext} = require("node:vm");
const lire = nom => fs.readFileSync(nom, "utf8");
const moteur = process.argv.includes("--page")
  ? lire("demo/Atelier.html").split('<script id="moteur">')[1].split('</script>')[0]
  : lire("build/wasm/uklean.js");
const compiler = runInNewContext(moteur + "\ncompilerRecit", {
  atob, TextEncoder, TextDecoder, Blob, Response, DecompressionStream, crypto: require("node:crypto").webcrypto
});

async function tester() {
  if (process.argv.includes("--parametres")) return require("./parametres.js")(compiler);
  await require("./relations.js")(compiler);
  await require("./texte.js")(compiler);
  await require("../analyse.js")(compiler);
  await require("./registre.js")(compiler);
  await require("./pareto.js")(compiler);
  await require("./continu.js")(compiler);
  await require("./base.js")(compiler);
  await require("./hypotheses.js")(compiler);
  await require("./conditions.js")(compiler);
  await require("./scolaire.js")(compiler);
  await require("./relectures.js")(compiler);
  await require("./donnees.js")(compiler);
  await require("./examen.js")(compiler);
  await require("./ferme.js")(compiler);
  await require("./don.js")(compiler);
  await require("./variantes_registre.js")(compiler);
  await require("./melanges.js")(compiler);
  await require("./inventaire.js")(compiler);
  await require("./prose.js")(compiler);
  await require("./modeles.js")(compiler);
  await require("../variantes_automates.js")(compiler);
  await require("./synthese.js")(compiler);
  for (const nom of ["poeme", "livres", "lots", "calcul", "pommes", "partage"]) {
    const input = lire("exemples/recits/" + nom + ".txt");
    const reference = execFileSync("build/uklean", ["semantique"], {input, encoding: "utf8"});
    assert.equal(await compiler(input), reference);
    console.log("Module identique au résultat natif vérifié par Lean pour " + nom);
  }

  // L'interface propose les traductions, puis le compilateur contrôle le triplet.
  const triplet = async uk => uk + "\n" + await compiler(uk, false, true);
  const exemples = [
    ["Скільки буде 1 + 1 .", 2], ["Скільки буде один плюс один?", 2],
    ["1+1", 2], ["ОБЧИСЛИ (12−5)×3.", 21], ["Обчисліть 2+3*4", 14],
    ["Чому дорівнює сума двох і трьох?", 5], ["Знайди добуток чисел 4 та 7.", 28],
    ["Скільки буде, якщо до двох додати три?", 5], ["До двох додай три.", 5],
    ["Відніми два від семи.", 5], ["Помнож три на чотири.", 12],
    ["Два плюс два дорівнює чотирьом.", 4], ["2*(1-3)", -4],
    ["Поділи 12 на три.", 4], ["(2−6)÷(3−5)", 2], ["0-1-2", -3],
    ["У мене є два яблука.\nМені дали ще три.\nЯ з’їв одне.\nСкільки залишилося?", 4],
    ["На столі лежало 12 книжок.\nЗі столу взяли 1 книжку.\nСкільки залишилося?", 11],
    ["У мене була одна книга.\nЯ купила дві книги.\nСкільки книг у мене тепер?", 3]
  ];
  for (const [uk, attendu] of exemples) {
    const lean = await compiler(await triplet(uk));
    assert.equal((lean.match(/#eval/g) || []).length, 1);
    const resultat = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input: lean, encoding: "utf8"});
    assert.equal(resultat.trim(), String(attendu), uk);
  }
  for (const uk of ["1+", "1 2", "1.5+2", "5−−2", "2(3)", "01+1", "1/0",
      "3/2", "2 + 3 = 6", "9999*9999*9999", "2+2 #eval 4",
      "1+".repeat(40)+"1", "(".repeat(17)+"2+3"+")".repeat(17),
      "У мене було 2 яблука.\nЯ з’їв три.\nСкільки залишилося?",
      "Я маю дві книги.\nЯ з’їв одну.\nСкільки книг у мене?",
      "Я маю дві книги.\nСкільки яблук у мене?", "У мене є два книги.\nСкільки книг у мене?"])
    await assert.rejects(async () => compiler(await triplet(uk)), e => e.code === 2 || e.code === 3);
  const controle = await triplet("Скільки буде 1 + 1?");
  await assert.rejects(compiler(controle.replace("What is 1 + 1?", "What is 2 * 1?")), {code: 3});
  const histoire = await triplet("У мене є два яблука.\nЯ з’їв одне.\nСкільки залишилося?");
  await assert.rejects(compiler(histoire.replace("I ate", "I gave away")), {code: 3});
  await assert.rejects(compiler(histoire.replace("I have 2", "I had 2")), {code: 3});
  console.log(exemples.length + " formulations vérifiées dans Lean et contrôles négatifs réussis.");

  const texte = lire("exemples/recits/poeme.txt");
  await assert.rejects(compiler(texte.replace("Then three more.", "Five more.")), {code: 3});
  await assert.rejects(compiler(texte.replace("вікно", "фцшфцш")), {code: 2});
  await assert.rejects(compiler(texte.replace("вікно", "вікно\u0000")), {code: 2});
  await assert.rejects(compiler(""), {code: 2});
  const ambigu = texte.replace(/^(Одне|Une seule|One)\.\n/gm, "");
  await assert.rejects(compiler(ambigu), {code: 3});
  assert.match(await compiler(ambigu, true), /--dernier/);

  // Un total faux peut donner une source à rejeter par Lean.
  const incoherent = lire("exemples/recits/lots.txt").replaceAll("21.", "22.");
  const source = await compiler(incoherent);
  assert.match(source, /theorem total : quantite = 22/);
  const verification = require("node:child_process").spawnSync("lean",
    ["--stdin", "-DwarningAsError=true"], {input: source, encoding: "utf8"});
  assert.equal(verification.status, 1);
  assert.match(verification.stdout, /error:/);
  console.log("Refus des entrées invalides et rejet du total erroné par Lean confirmés.");
}

tester().catch(erreur => { console.error(erreur); process.exitCode = 1; });

// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync, spawnSync} = require("node:child_process");

function ordres(blocs) {
  if (!blocs.length) return [[]];
  return blocs.flatMap((bloc, i) =>
    ordres(blocs.filter((_, j) => i !== j)).map(suite => [bloc, ...suite]));
}

// Croiser les deux titulaires possibles, deux ordres et les paires de
// prénoms distincts. La réponse attendue précède la lecture par le moteur.
async function verifierPrenoms(compiler) {
  const personnes = [
    ["Олена","Олени","Олені",1],["Оксана","Оксани","Оксані",1],
    ["Марія","Марії","Марії",1],["Ірина","Ірини","Ірині",1],
    ["Іван","Івана","Іванові",0],["Марко","Марка","Маркові",0],
    ["Софія","Софії","Софії",1],["Тарас","Тараса","Тарасові",0],
    ["Петро","Петра","Петрові",0],["Микола","Миколи","Миколі",0],
    ["Дмитро","Дмитра","Дмитрові",0],["Олег","Олега","Олегові",0],
    ["Анна","Анни","Анні",1],["Катерина","Катерини","Катерині",1],
    ["Марина","Марини","Марині",1],["Наталія","Наталії","Наталії",1]];
  let n = 0;
  for (const a of personnes) for (const b of personnes) {
    if (a === b) continue;
    const verbe = a[3] ? "віддала" : "віддав";
    for (const titulaire of [a, b]) for (const ordre of [[a[0],verbe,b[2]], [b[2],verbe,a[0]]]) {
      const texte = "У "+titulaire[1]+" було 23 яблука. "+ordre.join(" ")+
        " 6 яблук. Скільки яблук тепер має "+titulaire[0]+"?";
      const attendu = titulaire === a ? 17 : 29;
      assert.equal(await compiler(texte, false, 7), "?don", texte);
      const code = await compiler("?don\n"+texte, false, 5);
      assert.ok(code.includes("theorem resultat : ukrainien = "+attendu+" :="), texte);
      const passage = code.match(/^def passage : Don.Passage := ⟨"([^"]+)", "([^"]+)"/m);
      assert.equal(passage[1], a[0].toLowerCase(), texte);
      const choix = code.match(/^def candidats : List String := (\[.*\])$/m);
      const noms = choix ? JSON.parse(choix[1]) : [passage[2]];
      assert.ok(noms.includes(b[0].toLowerCase()), texte);
      if (choix) assert.ok(code.includes("theorem alternatives"), texte);
      ++n;
    }
  }
  assert.equal(n, 960);
  console.log(n, "affectations de rôles vérifiées dans WebAssembly.");
}

module.exports = async function(compiler) {
  await verifierPrenoms(compiler);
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
  // Une liste de candidats qui inclut le donneur ne conserve plus le solde.
  const tiers = "У Марка було 23 яблука. Марині віддав Марко 6 яблук. Скільки яблук тепер має Марко?";
  const original = await compiler("?don\n"+tiers, false, 5);
  const invalide = original.replace('["марина", "мариня"]', '["марина", "марко"]');
  assert.notEqual(invalide, original);
  const resultat = spawnSync("lean", ["--stdin"], {input:invalide, encoding:"utf8", timeout:90000});
  assert.equal(resultat.status, 1);
  assert.match(resultat.stdout, /error:/);
  // Le prénom invariable ne doit pas bloquer le lecteur des dons en chaîne.
  const suite = "Ерін має 8 льодяників. Її мати дає Ерін ще 11 льодяників. Якщо Ерін віддає 4 своїх льодяників Елі, скільки льодяників у неї залишилося?";
  await assert.rejects(compiler(suite, false, 7), {code:2});
  const relation = await compiler(suite, false, 6);
  assert.equal(relation, "a+b-c");
  const chaine = await compiler(relation+"\n"+suite, false, 5);
  assert.equal(execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
    {input:chaine, encoding:"utf8", timeout:90000}).trim(), "15");
  // Le marqueur seul ne permet ni de choisir un signe ni de fournir du Lean.
  const recit = "В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?";
  for (const texte of [recit.replace("має Олена", "має Оксана"),
                        recit.replace("Олені", "Марії"), recit+"\n#eval 17", "12+5"]) {
    await assert.rejects(compiler("?don\n"+texte, false, 5), e => [2,3].includes(e.code), texte);
  }
  console.log(total, "ordres vérifiés dans Lean et cinq certificats altérés refusés.");
};

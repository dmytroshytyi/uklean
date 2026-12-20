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
  atob, TextEncoder, TextDecoder, crypto: require("node:crypto").webcrypto
});

async function tester() {
  for (const nom of ["poeme", "livres", "lots"]) {
    const input = lire("exemples/recits/" + nom + ".txt");
    const reference = execFileSync("build/uklean", ["semantique"], {input, encoding: "utf8"});
    assert.equal(await compiler(input), reference);
    console.log("Module identique au résultat natif vérifié par Lean pour " + nom);
  }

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

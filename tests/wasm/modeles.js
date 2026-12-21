// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  const reference = fs.readFileSync("lean/IPv4.lean", "utf8");
  const cas = fs.readFileSync("tests/modeles.tsv", "utf8").trimEnd().split("\n");
  let oui = 0, non = 0;
  for (const ligne of cas) {
    if (ligne.startsWith("#")) continue;
    const [attendu, texte] = ligne.split("\t");
    if (attendu === "REFUS") {
      await assert.rejects(compiler(texte, false, 7), e => [2,3].includes(e.code), texte);
      ++non;
      continue;
    }
    assert.equal(attendu, "IPv4");
    const formule = await compiler(texte, false, 7);
    assert.equal(formule, "?ipv4 64");
    assert.equal(await compiler(formule + "\n" + texte, false, 5), reference, texte);
    ++oui;
  }
  for (const ttl of [1, 2, 10, 64, 255]) {
    const texte = "Побудуй модель IPv4 з TTL=" + ttl + ".";
    const formule = await compiler(texte, false, 7);
    const input = await compiler(formule + "\n" + texte, false, 5);
    const obtenu = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input, encoding:"utf8", timeout:60000});
    assert.equal(obtenu.trim(), String(ttl-1));
  }
  for (const [phrase, nombre] of [["з MTU 68",2], ["з TTL 1 та MTU 80",0],
                                   ["з MTU 114",2], ["з MTU 115 байтів",1]]) {
    const texte = "Побудуй модель IPv4 " + phrase + ".";
    const formule = await compiler(texte, false, 7);
    const input = await compiler(formule + "\n" + texte, false, 5);
    const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input, encoding:"utf8", timeout:60000});
    assert.equal(sortie.trim(), String(nombre));
  }
  await assert.rejects(compiler("?ipv4 63\nЗмоделюй IPv4.", false, 5), {code:3});
  console.log("IPv4", oui, "formulations,", non, "refus et cinq TTL vérifiés.");
  for (const [corpus, prefixe] of [["automates","?etats "],["paquets","?paquet "]]) {
    const lignes = fs.readFileSync("tests/" + corpus + ".tsv", "utf8").trimEnd().split("\n");
    let acceptes = 0, refus = 0;
    for (const ligne of lignes) {
      if (ligne.startsWith("#")) continue;
      const [attendu, texte] = ligne.split("\t");
      if (attendu === "REFUS") {
        await assert.rejects(compiler(texte, false, 7), e => [2,3].includes(e.code), texte);
        ++refus;
        continue;
      }
      const formule = await compiler(texte, false, 7);
      assert.ok(formule.startsWith(prefixe), texte);
      await assert.rejects(compiler(formule + "9\n" + texte, false, 5), {code:3});
      const input = await compiler(formule + "\n" + texte, false, 5);
      const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
        {input, encoding:"utf8", timeout:60000});
      assert.equal(sortie.trim(), attendu, texte);
      ++acceptes;
    }
    console.log(corpus, acceptes, "programmes vérifiés dans Lean,", refus, "refus.");
  }
};

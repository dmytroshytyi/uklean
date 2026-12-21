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
    let relation;
    try {
      relation = await compiler(texte, false, 7);
    } catch (e) {
      if (e.code !== 2) throw e;
    }
    if (relation) return compiler(relation + "\n" + texte, false, 5);
    let autres;
    try {
      autres = await compiler(uk, false, true);
    } catch (e) {
      if (e.code !== 2) throw e;
      let calcul;
      try {
        calcul = await compiler(texte, false, 3);
      } catch (inconnue) {
        if (![2, 3].includes(inconnue.code)) throw inconnue;
        const relation = await compiler(texte, false, 6);
        return compiler(relation + "\n" + texte, false, 5);
      }
      assert.match(calcul, /^[0-9 +*/()-]+$/);
      uk = "Обчисли " + calcul + ".\n";
      autres = await compiler(uk, false, true);
    }
    return compiler(uk + autres);
  }

  const entree = "Скільки кутів в прямокутній квартирі?";
  const temoin = await produire(entree);
  const local = execFileSync("build/uklean", ["semantique", "--auto"], {input: entree, encoding: "utf8"});
  assert.equal(temoin, local);
  assert.match(temoin, /theorem exhaustif/);
  const controles = await compiler(entree, false, true);
  // Même nombre de coins, mais ni la même figure ni la même propriété.
  for (const autre of [controles.replace("rectangle", "carré"),
                       controles.replace("corners", "vertices")]) {
    assert.notEqual(autre, controles);
    await assert.rejects(compiler(entree + "\n" + autre), {code:3});
  }
  for (const corpus of ["prose", "geometrie", "ages", "tarifs", "proportions", "parts", "ventes", "comparaisons", "achats", "durees", "groupes", "moyennes", "mesures", "ecole", "egalites", "dimensions", "divisibilite", "situations",
                        "paraphrases", "reformuler", "bilans", "periodes", "capacites", "mesures_composees", "taux", "ecarts", "partages", "produits", "chronologie", "prix_unitaires", "equations", "suites", "rythmes", "bases", "arrondis", "liens", "fractions_liees", "etapes", "parts_liees", "soldes", "comptes", "effectifs_composes", "reliquats", "mesures_mixtes", "ventilation", "portee", "echelles", "precisions", "reperes", "reseau", "transferts", "repartition", "cadences", "commerce", "repetitions",
                        "definitions", "conversions", "poids", "generalisation", "volume", "scenes"]) {
    let succes = 0, refus = 0;
    const lot = [];
    // Charger Std une seule fois par lot et isoler les espaces de noms.
    function verifier() {
      if (!lot.length) return;
      const input = "import Std\n" + lot.map(({code}, i) =>
        "namespace Exemple" + i + "\n" + code.replace("import Std\n", "") +
        "\nend Exemple" + i + "\n").join("");
      const lignes = execFileSync("lean", ["--stdin", "-j1", "-DwarningAsError=true"],
        {input, encoding: "utf8", timeout: 90000}).trimEnd().split("\n");
      assert.equal(lignes.length, lot.length);
      lot.forEach(({valeur, texte}, i) => assert.equal(lignes[i], valeur, texte));
      lot.length = 0;
    }
    for (const ligne of fs.readFileSync("tests/" + corpus + ".tsv", "utf8").trimEnd().split("\n")) {
      if (ligne.startsWith("#")) continue;
      const [valeur, texte] = ligne.split("\t");
      if (valeur === "REFUS") {
        await assert.rejects(produire(texte), e => e.code === 2 || e.code === 3, texte);
        ++refus;
        continue;
      }
      if (valeur === "INCONNU") {
        const code = await produire(texte);
        assert.match(code, /theorem nonUnicite/);
        assert.equal(execFileSync("lean", ["--stdin", "-DwarningAsError=true"], {input:code, encoding:"utf8"}).trim(), "0\n1");
        continue;
      }
      try {
        lot.push({code: await produire(texte), valeur, texte});
      } catch (erreur) {
        throw new Error(corpus + " | " + texte, {cause:erreur});
      }
      // Les récits de transfert embarquent aussi leur grammaire Lean.
      if (lot.length === (corpus === "transferts" ? 6 : 24)) verifier();
      ++succes;
    }
    verifier();
    console.log(corpus, succes, "résultats Lean et", refus, "refus vérifiés.");
  }
  const exemple = fs.readFileSync("exemples/recits/prose.txt", "utf8").trimEnd().split("\n")[1];
  const natif = execFileSync("build/uklean", ["semantique", "--auto"],
    {input: exemple, encoding: "utf8", timeout: 60000});
  assert.equal(await produire(exemple), natif);
  assert.match(natif, /#eval \(25 \+ 6 : Nat\)/);
};

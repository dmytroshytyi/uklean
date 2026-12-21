// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  for (const [jeu, type] of [["synthese", "?synthese "], ["effectifs", "?effectif "],
                            ["trajets", "?trajet "], ["discours", "?discours"],
                            ["classes", "?discours"], ["inference", "?discours"], ["predicats", "?discours"], ["composition", "?discours"]]) {
    const lignes = fs.readFileSync("tests/"+jeu+".tsv", "utf8").trimEnd().split("\n");
    let n=0;
    for (const ligne of lignes) {
      if (ligne.startsWith("#")) continue;
      const [valeur, texte] = ligne.split("\t");
      if (valeur === "REFUS") {
        if (jeu==="trajets") {
          const lecture=await compiler(texte,false,7).catch(e=>{ if(e.code!==2)throw e; });
          assert.ok(!lecture || lecture==="?discours",texte);
        } else await assert.rejects(compiler(texte,false,7),e=>[2,3].includes(e.code),texte);
        continue;
      }
      const f=type==="?discours" ? type : await compiler(texte,false,7);
      assert.ok(f.startsWith(type), texte);
      const input=await compiler(f+"\n"+texte,false,5);
      const sortie=execFileSync("lean",["--stdin","-DwarningAsError=true"],
                                {input,encoding:"utf8",timeout:60000});
      assert.equal(sortie.trim().split("\n").join(","),valeur,texte);
      if (valeur.includes(",")) assert.match(input,/theorem (nonUnicite|ambiguite|conservation)/);
      if (type==="?discours") {
        assert.match(input,/theorem grapheOrdonne/);
        assert.match(input,/theorem clotureExacte/);
        // Seule une réponse établie, niée ou contradictoire exige un appui.
        // Contrôler séparément chaque question, y compris les réponses ouvertes.
        const appuis = new Set(Array.from(input.matchAll(/^-- Appui (\d+) /gm), m => Number(m[1])));
        const reponses = valeur.split(" / ");
        for (const [i, reponse] of reponses.entries()) {
          const statut = reponse.split(" = ").pop();
          assert.equal(appuis.has(i+1), ["affirmé","nié","conflit"].includes(statut), texte);
        }
        assert.ok([...appuis].every(i => i >= 1 && i <= reponses.length), texte);
        assert.doesNotMatch(input,/def nombreMots/);
      } else await assert.rejects(compiler(f+"0\n"+texte,false,5), {code:3});
      ++n;
    }
    console.log(jeu,n,"programmes vérifiés dans Lean.");
  }
};

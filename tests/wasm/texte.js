// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async compiler => {
  const lire = texte => compiler(texte, false, 4);
  const recit = "Кіт спить. Я читаю книжку. Олена не читає книгу.";
  const cas = [
    [recit, 9], ["Привіт, світе!", 2],
    ["  L’été, Jean-Paul.\n\nThe cat sleeps. Мрія.  ", 6],
    ["\"\\\n#eval 999\n</script>", 2], ["123 ٤٥٦ ９８", 0],
    ["Я".repeat(16000), 1]
  ];
  for (const [input, compte] of cas) {
    const module = await lire(input);
    const natif = execFileSync("build/uklean", ["texte"], {input, encoding:"utf8"});
    assert.equal(module, natif);
    assert.match(module, /theorem restitution /);
    assert.equal((module.match(/^#eval/gm) || []).length, 1);
    // Comparer aussi les octets à la saisie, indépendamment du découpage de Lean.
    const controle = module + "\n#eval Texte.original.toUTF8.data.toList\n";
    const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input: controle, encoding:"utf8"});
    assert.equal(sortie.split("\n", 1)[0], String(compte));
    assert.deepEqual(JSON.parse(sortie.slice(sortie.indexOf("\n"))), [...Buffer.from(input)]);
  }
  const phrases = await lire(recit);
  assert.match(phrases, /"читаю", "читати", "v"/);
  assert.match(await lire("Увечері я читаю книжку біля вікна."), /"книжку", "книжка", "n"/);
  assert.match(phrases, /r "кіт" "спати" none/);
  assert.match(phrases, /r "я" "читати" \(some "книжка"\)/);
  assert.match(phrases, /¬ r "олена" "читати" \(some "книга"\)/);
  assert.doesNotMatch(await lire("Кіт спить?"), /def phrase_/);
  await assert.rejects(lire("я".repeat(16001)), {code:2});
  assert.equal(await lire(recit), phrases);
  console.log("Restitution du texte, propositions et comptage vérifiés.");
};

// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {execFileSync} = require("node:child_process");

function lignes(nom) {
  return fs.readFileSync(nom, "utf8").trimEnd().split("\n")
    .filter(x => !x.startsWith("#")).map(x => x.split("\t"));
}

// La lettre indique l'ordre du nombre dans le texte. Le pas conserve le
// type de la quantité et rend possible un partage entier dans les exemples.
function changer(texte, formule, parametre, delta) {
  if (parametre === "три") {
    assert(!/[0-9]/.test(texte) && formule.startsWith("3*"));
    return [texte.replace(/(?<!\p{L})три(?!\p{L})/u, String(3 + delta)), "a" + formule.slice(1)];
  }
  assert.match(parametre, /^[a-z]$/);
  let i = 0;
  const variante = texte.replace(/[0-9]+/g, n =>
    String.fromCharCode(97 + i++) === parametre ? String(Number(n) + delta) : n);
  return [variante, formule];
}

// Énumérer tous les liens vers une ligne antérieure pour quatre boîtes
// au plus. Le résultat attendu est calculé pendant la construction du
// récit, avant toute lecture de la phrase par le moteur.
function* structures(phrases = ["Перша коробка важить 35 кг."], poids = [35]) {
  const rangs = ["перша", "друга", "третя", "четверта"];
  const i = poids.length;
  if (i > 1) {
    const texte = phrases.join(" ") + " Скільки кілограмів важать усі коробки разом?";
    const cycle = texte.replace(/ніж \p{L}+\. Скільки/u, "ніж " + rangs[i-1] + ". Скільки");
    yield [texte, poids.reduce((a,b) => a+b), cycle];
  }
  if (i === rangs.length) return;
  const sujet = rangs[i][0].toUpperCase() + rangs[i].slice(1) + " коробка важить ";
  for (let k=0; k<i; ++k) {
    for (const [action, valeur] of [["на 7 кг більше", poids[k]+7],
                                     ["на 7 кг менше", poids[k]-7],
                                     ["вдвічі більше", 2*poids[k]]]) {
      const phrase = sujet + action + ", ніж " + rangs[k] + ".";
      yield* structures([...phrases, phrase], [...poids, valeur]);
    }
  }
}

module.exports = async function(compiler) {
  const cahier = lignes("exemples/cahier.tsv");
  const essais = lignes("tests/parametres.tsv");
  const ids = new Set();
  let lot = [], n = 0, cibles = 0;
  const sansImport = s => s.replace("import Std\n","").replace(/^#eval .*$/gm,"");
  function verifier() {
    const input = "import Std\n" + lot.join("\n");
    execFileSync("lean", ["--stdin", "-j1", "-DwarningAsError=true"],
                 {input, encoding:"utf8", timeout:90000});
    lot = [];
  }
  for (const [id, parametre, pas] of essais) {
    const [numero, texte, formule] = cahier[Number(id)-1];
    assert.equal(numero, id);
    assert(!ids.has(id));
    ids.add(id);
    // Garder tous les nombres, mais demander un objet absent du récit.
    // Si la question introduit elle-même un prix unitaire, remplacer
    // sa devise. Tout autre objet vendu au même prix serait recevable.
    const prix = /((?<!\p{L})[Сс]кільки \p{L}+ по [0-9]+ )долар\p{L}*/u;
    const autre = prix.test(texte) ? texte.replace(prix, "$1тракторів")
      : texte.replace(/(?<!\p{L})([Сс]кільки) (?:жовтих |червоних |синіх |чайних |всього )?[\p{L}’']+/u,
                                "$1 тракторів");
    if (autre !== texte) {
      await assert.rejects(compiler("?composition\n" + autre, false, 5), {code:2}, autre);
      ++cibles;
    }
    const valeurs = new Set();
    for (let k=0; k<=3; ++k) {
      const [question, calcul] = k ? changer(texte, formule, parametre, k*Number(pas)) : [texte, formule];
      if (k) assert.notEqual(question, texte);
      // Compiler le texte seul avant de produire un témoin indépendant
      // avec la formule annotée. Les deux appels restent séparés.
      const relation = await compiler(question, false, 6);
      assert.equal(relation, "?composition", question);
      const lu = await compiler(relation + "\n" + question, false, 5);
      const temoin = await compiler(calcul + "\n" + question, false, 5);
      valeurs.add(lu.match(/^def solution : Rat := (.+)$/m)[1]);
      lot.push("namespace Variante" + id + "_" + k + "\n" + sansImport(lu) + "\n" +
        sansImport(temoin) + "\ntheorem accord : Registre.solution = Exercice.solution := by decide +kernel\n" +
        "end Variante" + id + "_" + k + "\n");
      if (lot.length === 16) verifier();
      if (k) ++n;
    }
    assert.equal(valeurs.size, 4, "Réponse constante ou dupliquée pour " + id);
  }
  let nb = 0;
  for (const [texte, attendu, cycle] of structures()) {
    const relation = await compiler(texte, false, 6);
    const lu = await compiler("?composition\n" + texte, false, 5);
    // Certaines paires simples passent déjà par le lecteur spécialisé.
    const prioritaire = relation === "?composition" ? "" :
      sansImport(await compiler(relation + "\n" + texte, false, 5)) +
      "\nexample : Exercice.solution = Registre.solution := by decide +kernel\n";
    const unite = texte.replace("кілограмів", "кілометрів");
    assert.notEqual(unite, texte);
    await assert.rejects(compiler("?composition\n" + unite, false, 5), {code:2}, unite);
    assert.notEqual(cycle, texte);
    await assert.rejects(compiler("?composition\n" + cycle, false, 5), {code:2}, cycle);
    lot.push("namespace Boites" + nb + "\n" + sansImport(lu) + prioritaire +
      "\nexample : Registre.solution = " + attendu + " := by decide +kernel\nend Boites" + nb + "\n");
    if (lot.length === 16) verifier();
    ++nb;
  }
  if (lot.length) verifier();
  assert.equal(nb, 183);
  assert.equal(cibles, 104);
  console.log(cibles, "objets absents et", nb, "unités incompatibles refusés.");
  assert.equal(ids.size, 129);
  console.log(nb, "graphes calculés et autant de cycles refusés.");
  console.log(ids.size, "énoncés et", n, "variantes numériques contrôlés dans Lean.");
};

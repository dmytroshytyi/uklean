// Author : Dmytro Shytyi , date 21:12:2026
// Contrôler les rôles dans les trois langues, puis exécuter le module produit.
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  const pommes = "У Маші 3 яблука, у Василя 5 яблук.";
  const question = pommes + "\nСкільки яблук всього?";
  const exemples = [
    [question, 8],
    ["Скільки яблук разом, якщо у Маші 3 яблука, а у Василя 5 яблук?", 8],
    ["Якщо у Маші три яблука і у Василя п’ять, скільки разом?", 8],
    ["Скільки книг всього?\nУ мене 5 книг.\nУ Марії 3 книги.", 8],
    ["У мене 5 книг.\nУ Марії 3 книги.\nСкільки книг у Марії?", 3],
    ["3 яблука у Маші, 5 яблук у Василя.\nСкільки яблук разом?", 8],
    ["У Софії 25 цукерок, у Петра 2 цукерки і в Олени 4 цукерки.\nСкільки усього цукерок?", 31],
    ["Олена має три груші, а Петро має п’ять груш.\nСкільки груш разом?", 8],
    ["У Маші 3 яблука і 5 груш.\nУ Василя 2 яблука.\nСкільки яблук загалом?", 5],
    [pommes + "\nСкільки яблук у Василя?", 5],
    ["На полиці 5 книг.\nНа столі 3 книги.\nСкільки книг всього?", 8],
    ["У Олени 20 іграшок.\nОлена подарувала 3 іграшки.\nСкільки залишилося?", 17],
    ["У Маші 2 груші, у Василя 7 груш.\nЯка різниця?", 5],
    ["У Маші три яблука, а у Василя п'ять.\nСкільки в них разом яблук?", 8],
    ["У Василя нуль яблук.\nУ Маші дев’ять тисяч дев’ятсот дев’яносто дев’ять яблук.\nСкільки яблук всього?", 9999],
    ["У Петра одна тисяча сто одинадцять книг.\nУ Маші дві тисячі двадцять дві книги.\nСкільки всього книг?", 3133],
    ["Скільки буде двадцять п’ять плюс тридцять сім?", 62],
    ["Скільки буде дві тисячі триста сорок п’ять плюс сто одинадцять?", 2456]
  ];

  async function proposer(uk) {
    const traductions = await compiler(uk, false, true);
    assert.equal(traductions.split("\n").length, 2 * uk.split("\n").length + 1, uk);
    return uk + "\n" + traductions;
  }

  async function verifier(texte, attendu) {
    const input = await compiler(texte);
    assert.equal((input.match(/^#eval /gm) || []).length, 1, texte);
    const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input, encoding: "utf8", timeout: 60000});
    assert.equal(sortie, attendu + "\n", texte);
  }

  for (const [uk, attendu] of exemples)
    await verifier(await proposer(uk), attendu);

  // Ces traductions sont écrites indépendamment des propositions automatiques.
  const fr = "Macha a trois pommes et Vassyl a cinq pommes.\nCombien de pommes en tout ?";
  const en = "Masha has three apples and Vasyl has five apples.\nHow many apples altogether?";
  const manuel = [question, fr, en, ""].join("\n");
  await verifier(manuel, 8);

  // Le calcul 3 + 5 reste identique après ces deux erreurs de traduction.
  const inverse = manuel.replace("Masha has three apples and Vasyl", "Vasyl has three apples and Masha");
  await assert.rejects(compiler(inverse), {code: 3});
  await assert.rejects(compiler(manuel.replaceAll("pommes", "poires")), {code: 3});

  // Refuser une unité absente ou indéterminée, un bénéficiaire inconnu,
  // un retrait impossible pour Macha ou deux stocks initiaux pour Macha.
  const refus = [
    ["У Маші 3 яблука, у Василя 5 груш.\nСкільки всього?", /Plusieurs objets/],
    [pommes + "\nСкільки груш всього?", /Aucun stock/],
    [pommes + "\nДали ще 2 яблука.\nСкільки яблук всього?", /Plusieurs propriétaires/],
    [pommes + "\nМаша віддала 4 яблука.\nСкільки яблук всього?", /Retrait supérieur/],
    [pommes + "\nУ Маші 4 яблука.\nСкільки яблук всього?", /Deux stocks initiaux/]
  ];
  for (const [uk, motif] of refus)
    await assert.rejects(async () => compiler(await proposer(uk)), {code: 3, message: motif}, uk);
  console.log("Inventaires et nombres en lettres, " + (exemples.length + 1) +
              " exécutions Lean et " + (refus.length + 2) + " refus vérifiés.");
};

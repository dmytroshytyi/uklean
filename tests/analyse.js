// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async compiler => {
  async function analyser(input, attendu) {
    const module = await compiler("?discours\n" + input, false, 5);
    const natif = execFileSync("build/uklean", ["analyser"], {input, encoding:"utf8"});
    assert.equal(module, natif);
    const controle = module + "\n#eval Texte.original.toUTF8.data.toList\n";
    const sortie = execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
      {input: controle, encoding:"utf8"});
    assert.equal(sortie.split("\n", 1)[0], attendu);
    assert.deepEqual(JSON.parse(sortie.slice(sortie.indexOf("\n"))), [...Buffer.from(input)]);
    return module;
  }

  // Les formes et les verbes inconnus restent des données, même avec du code dans le texte.
  const source = await analyser('Мати замок гарний фцшфцш абрикосами. 1/0.\n"\n#eval 88', "description");
  for (const candidat of [
    '"мати", "мати", "n"', '"мати", "мати", "v"', '"гарний", "гарний", "j"',
    '"абрикосами", "абрикос", "n"', '"абрикосами", "абрикоса", "n"',
    '"фцшфцш", "", "?"'
  ]) assert.ok(source.includes(candidat), candidat);
  assert.ok(!source.includes("\n#eval 88"));
  assert.equal((source.match(/^#eval/gm) || []).length, 1);
  assert.ok(!source.includes("namespace Calcul"));
  for (const [i, verbe] of ["працює", "стоїть", "їде"].entries()) {
    const sujet = "робот MX" + (13 * i + 35);
    await analyser(`${sujet} ${verbe}. Чи ${verbe} ${sujet}?`, "affirmé");
  }
  await analyser("Чи зфцшить «Кришталева долина»?", "ouvert");
  // Déplacer les trois groupes et changer le sujet sans modifier le prédicat.
  for (const objet of ["книжку", "газету", "журнал"]) {
    const sujet = "Олена";
    for (const mots of [[sujet, "читає", objet], [objet, "читає", sujet], ["читає", sujet, objet]]) {
      const phrase = mots.join(" ") + ". ";
      for (const qui of [sujet, "Богдан"]) {
        const input = phrase + "Що читає " + qui + "?";
        const source = await compiler("?discours\n" + input, false, 5);
        const attendu = qui === sujet ? objet + " = affirmé" : "ouvert";
        assert.equal(source.match(/^-- Statut proposé (.+)$/m)?.[1], attendu, input);
      }
    }
  }
  // Deux cas possibles et deux lemmes. La question ne choisit pas le sens.
  for (const mot of ["Що", "Чим"]) {
    const source = await compiler("?discours\nОлена читає статтю. " + mot + " читає Олена?", false, 5);
    assert.ok(source.includes('"статтю", "стаття", "n"'));
    assert.ok(source.includes('"статтю", "стать", "n"'));
    assert.match(source, /^-- Statut proposé ouvert$/m);
  }
  // La matrice historique inclut les refus. Garder la même réponse avec
  // ou sans déplacement des groupes, sans inscrire les verbes dans le code.
  const corpus = require("node:fs").readFileSync("tests/discours.tsv", "utf8");
  async function statut(input, attendu) {
    const code = await compiler("?discours\n" + input, false, 5);
    assert.equal(code.match(/^-- Statut proposé (.+)$/m)?.[1], attendu, input);
  }
  for (const ligne of corpus.trim().split("\n")) {
    if (!ligne || ligne.startsWith("#")) continue;
    const [attendu, input] = ligne.split("\t");
    await statut(input, attendu);
  }
  for (const [qui, action, objet] of [
    ["Марта", "малює", "квітку"], ["Олена", "читає", "книжку"], ["Марія", "слухає", "музику"]
  ]) {
    const debut = [qui, action, objet].join(" ") + ". ";
    for (const mots of [[qui, action], [action, qui]]) {
      for (let i=0; i<=2; ++i) {
        const q = [...mots];
        q.splice(i, 0, "що");
        await statut(debut + q.join(" ") + "?", objet + " = affirmé");
      }
    }
    await statut(debut + objet + " хто " + action + "?", qui.toLowerCase() + " = affirmé");
  }
  // Huit actions, quatre prénoms, trois ordres dans le récit et trois
  // dans la question. Changer ensuite la personne ou en introduire deux.
  for (const [qui, pronom, autre] of [
    ["Іван","він","Олег"], ["Марія","вона","Анна"], ["Олена","вона","Марта"], ["Богдан","він","Сергій"]
  ]) {
    for (const [action, objet] of [
      ["перевіряє","схему"], ["ремонтує","машину"], ["вивчає","мову"], ["фотографує","вежу"],
      ["обговорює","справу"], ["складає","програму"], ["проєктує","мережу"], ["вишиває","сорочку"]
    ]) {
      for (const fait of [[pronom,action,objet], [objet,action,pronom], [action,objet,pronom]]) {
        const recit = qui + " працює. " + fait.join(" ") + ". ";
        for (const question of [["що",action,qui], [action,qui,"що"], [qui,"що",action]])
          await statut(recit + question.join(" ") + "?", objet + " = affirmé");
        await statut(recit + [autre,action,objet].join(" ") + "?", "ouvert");
        await statut(autre + " читає. " + recit + [qui,action,objet].join(" ") + "?", "ouvert");
      }
    }
  }
  // Vérifier l'accord sur quatre paradigmes. Les permutations ne
  // changent pas la cible. Un autre nom et un mauvais accord la bloquent.
  for (const [objet, question, erreur, autre] of [
    ["вузьку стежку", "яку стежку", "який стежку", "яку дорогу"],
    ["кам’яний міст", "який міст", "яку міст", "який будинок"],
    ["глибоке озеро", "яке озеро", "які озеро", "яке море"],
    ["високі дерева", "які дерева", "яке дерева", "які будинки"]
  ]) {
    for (const sujet of ["Леся","Сергій","Ірина","Павло"]) {
      for (const verbe of ["бачить","фотографує","малює"]) {
        for (const fait of [[sujet,verbe,objet],[objet,verbe,sujet]]) {
          const debut = fait.join(" ") + ". ";
          for (const mots of [[question,verbe,sujet],[sujet,verbe,question],["що",sujet,verbe]])
            await statut(debut + mots.join(" ") + "?", objet.replace("’", "'") + " = affirmé");
          for (const filtre of [erreur,autre])
            await statut(debut + filtre + " " + verbe + " " + sujet + "?", "ouvert");
        }
      }
    }
  }
  await analyser("Петро бачить Марію. Кого Петро бачить?", "марію = affirmé");
  await analyser("Олена читає книжку. Вона слухає музику. Олена що слухає?", "музику = affirmé");
  await analyser("Олена працює. Марія не працює. Олена працює? А Марія?", "affirmé / nié");
  const ambigu = await analyser("Олена дала Марії книжку. Вона співає. Чи співає Марія?", "ouvert");
  assert.match(ambigu, /^-- Уточніть займенник 2 вона \?$/m);
  const deux = await analyser("Резервний насос зупиняє головний двигун. Що зупиняє резервний насос?", "ouvert");
  assert.match(deux, /^-- Уточніть підмет 1 «зупиняє» «резервний насос» «головний двигун»$/m);
  const choisi = await analyser("Червона лампа працює. Резервний насос працює. Яка лампа працює?", "червона лампа = affirmé");
  assert.doesNotMatch(choisi, /^-- Уточніть підмет/m);
  const phrase = "Зранку, попри негоду, далеко за містом блимає червона лампа. Чи працює насос?";
  const partiel = await analyser(phrase, "ouvert");
  const position = partiel.match(/^  \((\d+), (\d+), "лампа", true, false\)/m);
  assert.ok(position);
  assert.equal(Array.from(phrase).slice(+position[1],+position[2]).join(""), "червона лампа");
  const lien = partiel.match(/^  \(0, (\d+), (\d+), "блимати", true\)/m);
  assert.ok(lien);
  assert.equal(Array.from(phrase).slice(+lien[1],+lien[2]).join(""), "блимає");
  const actif = await analyser("Будуємо новий міст. Що будуємо?", "новий міст = affirmé");
  assert.match(actif, /^-- Підмет за дієсловом 1 ми$/m);
  assert.match(actif, /^  \(0, 0, 7, "будувати", false\)/m);
  const reprise = await analyser("Червона лампа блимає. Вона згасла. Яка лампа згасла?", "червона лампа = affirmé");
  assert.match(reprise, /^-- Займенник 2 вона червона лампа$/m);
  for (const saisie of ["Червона лампа, блимає.", "Ми їдемо через великий міст.",
                         "Червона лампа блимає світиться.", "Старий ключ відкриває новий замок."]) {
    const sansLien = await compiler("?discours\n" + saisie, false, 5);
    assert.doesNotMatch(sansLien, /^  \(\d+, \d+, \d+, "/m);
  }
  for (const saisie of ["Червона, лампа.", "Червона. Лампа.", "Червоний лампа."]) {
    const sansAccord = await compiler("?discours\n" + saisie, false, 5);
    assert.doesNotMatch(sansAccord, /^  \(\d+, \d+, "лампа",/m);
  }
  console.log("Analyse libre, lectures concurrentes et restitution UTF-8 vérifiées.");
};

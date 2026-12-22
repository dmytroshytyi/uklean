// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const {spawnSync, execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  // Vérifier le choix du lecteur automatique avant de comparer les preuves.
  // Une conversion rationnelle seule donnerait 25/6 au lieu de 5 boîtes.
  for (const texte of [
    "Скільки можна разів стрибнути за хвилину якщо 1 стрибок займає 15 секунд?",
    "Якщо один стрибок триває 15 секунд, то скільки разів ти зможеш стрибнути за хвилину?",
    "Скільки стрибків можна зробити за 60 секунд, якщо кожен із них триває 15 секунд?",
    "Одна коробка вміщує 6 яблук. Скільки коробок потрібно для 25 яблук?",
    "Щоб надрукувати один плакат, потрібно 3 аркуші та 2 хвилини. Є 10 аркушів і 9 хвилин. Скільки плакатів можна надрукувати?",
    "За 5 хвилин редагують 5 статей. Скільки статей можна редагувати за 12 хвилин?",
    "На один набір потрібно 2 олівці й 3 зошити. Є 4 олівці та 12 зошитів. Чи можна зібрати 3 набори?",
    "Чи вистачить хвилини на 4 стрибки, якщо один стрибок триває 15 секунд?",
    "Якщо один стрибок триває 15 секунд, чи вистачить хвилини на 5 стрибків?"
  ]) {
    const relation=await compiler(texte,false,7);
    assert.equal(relation,"?registre",texte);
    const code=await compiler(relation+"\n"+texte,false,5);
    const local=execFileSync("build/uklean",["semantique","--auto"],{input:texte,encoding:"utf8"});
    assert.equal(code,local,texte);
  }
  for (const texte of [
    "Скільки разів можна стрибнути за хвилину, якщо одне присідання триває 15 секунд?",
    "За 5 хвилин сканують 3 сторінки. Скільки сторінок можна друкувати за 20 хвилин?",
    "За 2 секунди тестують 5 кванториків. Скільки кванторинок можна тестувати за 6 секунд?",
    "Один стрибок триває 15 секунд. Один стрибок триває 20 секунд. Скільки секунд потрібно на 0 стрибків?",
    "Щоб надрукувати один плакат, потрібно 3 аркуші та 2 хвилини. Є 10 аркушів. Скільки плакатів можна надрукувати?",
    "За дві хвилини скільки разів можна стрибнути за хвилину, якщо стрибок триває 15 секунд?",
    "Скільки разів можна стрибнути за хвилину, якщо кожен із них триває 15 секунд?"
  ]) await assert.rejects(compiler(texte,false,7),{code:2},texte);
  // Faire varier les deux mesures indépendamment de l'ordre des propositions.
  for (const secondes of [1,7,15,17,60,61,125]) {
    for (const minutes of [0,1,2,7]) {
      const dt=secondes+" "+(secondes===1 || secondes===61?"секунду":"секунд");
      const total=minutes+" "+(minutes===1?"хвилину":minutes===2?"хвилини":"хвилин");
      const valeur=Math.floor(60*minutes/secondes);
      const fait="Один стрибок займає "+dt;
      const demande="Скільки разів можна стрибнути за "+total;
      for (const texte of [demande+", якщо "+fait.toLowerCase()+"?",fait+". "+demande+"?"]) {
        const relation=await compiler(texte,false,7);
        assert.equal(relation,"?registre",texte);
        const code=await compiler(relation+"\n"+texte,false,5);
        assert.ok(code.includes("def solution : Rat := (("+valeur+" : Rat) / 1)"),texte);
        assert.match(code,/theorem controle\d+ : q\d+ ≤ q\d+/);
        assert.match(code,/theorem controle\d+ : q\d+ < q\d+/);
      }
    }
  }
  // Énumérer les solutions sans utiliser les quotients du solveur.
  // Chaque ressource peut limiter la production, y compris à égalité.
  for (const x of [0,5,8,12,17]) for (const y of [0,7,9,12,18]) {
    let maximum=0, minimum=0;
    while (2*(maximum+1)<=x && 3*(maximum+1)<=y) ++maximum;
    while (2*minimum<x || 3*minimum<y) ++minimum;
    const besoin="На один набір потрібно 2 олівці та 3 зошити.";
    const stock="Є "+x+" олівців і "+y+" зошитів.";
    const demande="Скільки наборів можна зібрати?";
    for (const [texte,valeur] of [
      [besoin+" "+stock+" "+demande,maximum],
      [stock+" "+besoin+" "+demande,maximum],
      [besoin+" "+stock+" Скільки зошитів залишиться?",y-3*maximum],
      ["Один комплект містить 3 зошити й 2 олівці. Скільки комплектів потрібно для "+x+" олівців та "+y+" зошитів?",minimum]
    ]) {
      const relation=await compiler(texte,false,7);
      assert.equal(relation,"?registre",texte);
      const code=await compiler(relation+"\n"+texte,false,5);
      assert.ok(code.includes("def solution : Rat := (("+valeur+" : Rat) / 1)"),texte);
      assert.match(code,/def admissible .* ∧ .* ∧ /);
      assert.match(code,/theorem optimalite : .* ∧ ¬ admissible /);
    }
  }
  let n=0, refus=0;
  for (const ligne of fs.readFileSync("tests/registre.tsv","utf8").trimEnd().split("\n")) {
    if (ligne.startsWith("#")) continue;
    const [valeur, texte]=ligne.split("\t");
    const natif=spawnSync("build/uklean",["registre"],{input:texte,encoding:"utf8",timeout:60000});
    const compilerTexte=()=>compiler("?registre\n"+texte,false,5);
    if (valeur==="REFUS") {
      assert.equal(natif.status,2,texte);
      assert.equal(natif.stdout,"",texte);
      await assert.rejects(compilerTexte(),{code:2});
      ++refus;
      continue;
    }
    assert.equal(natif.status,0,texte+natif.stderr);
    const input=await compilerTexte();
    assert.equal(input,natif.stdout,texte);
    assert.match(input,/theorem reponseUnique/);
    const resultat=execFileSync("lean",["--stdin","-DwarningAsError=true"],{input,encoding:"utf8"});
    assert.equal(resultat.trim(),valeur,texte);
    ++n;
  }
  console.log(n,"registres vérifiés dans Lean et",refus,"refus.");
};

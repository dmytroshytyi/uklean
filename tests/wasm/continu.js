// Author : Dmytro Shytyi , date 23:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  async function lire(texte) {
    const relation=await compiler(texte,false,7);
    assert.equal(relation,"?pareto",texte);
    const code=await compiler(relation+"\n"+texte,false,5);
    assert.match(code,/^theorem extensionContinue /m);
    return code;
  }
  for(const texte of [
    "Знайди глобальний мінімум функції (x^2-2)^2 на відрізку [0; 2] з точністю 0,000001.",
    "Неперервна оптимізація. Нехай x від -1 до 2. Максимізуй 1/(1+x^2)."
  ]) {
    const module=await lire(texte);
    assert.equal(module,execFileSync("build/uklean",["semantique","--auto"],{input:texte,encoding:"utf8"}));
  }

  // Les extrema de ces paraboles sont connus même quand leur sommet
  // ne peut être atteint par aucune des subdivisions dyadiques.
  function fraction(s) {
    const [n,d=1]=s.split("/").map(Number);
    return n/d;
  }
  for(let k=1;k<24;k++) for(const sens of [1,-1]) {
    const ordre=sens===1?"мінімум":"максимум";
    const texte="Знайди глобальний "+ordre+" ("+sens+")*(23*x-"+k+")^2 на [0; 1] з точністю 0,001.";
    const code=await lire(texte);
    const [,point,a,b]=code.match(/^  \(\[([^\]]+)\], \[([^,]+), ([^\]]+)\]\)$/m);
    const x=fraction(point),lo=fraction(a),hi=fraction(b);
    assert.ok(0<=x && x<=1 && lo<=0 && 0<=hi && hi-lo<=0.001);
    assert.ok(sens*(23*x-k)**2===(sens===1?hi:lo));
  }
  for(const texte of [
    "Знайди глобальний максимум 1/x на [0; 1]?",
    "Знайди глобальний мінімум x для x від 0 до 5 з кроком 1?",
    "Глобальна оптимізація. Нехай x від 0 до 1. Мінімізуй x. Максимізуй x."
  ]) await assert.rejects(lire(texte),{code:3});
};

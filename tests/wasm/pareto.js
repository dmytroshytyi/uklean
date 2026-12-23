// Author : Dmytro Shytyi , date 23:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async function(compiler) {
  const ancien="Нехай синій дорівнює 3 та жовтий дорівнює 5. Обчисли синій помножити на жовтий.";
  assert.equal(await compiler(ancien,false,7),"(a*b)");
  for (const texte of [
    "Обчисли (3-5)^3 + 2.",
    "Обчисли модуль(-4).",
    "Нехай f(t) = t*t. Обчисли f(3).",
    "Знайди максимум x^2+y та мінімум x для x від 0 до 4 і y від 0 до 4 за умови x+y <= 4?",
    "Нехай f(t) = t^3. Нехай x від -2 до 2 з кроком 0,5. Мінімізувати модуль(f(x) - 1).",
    "Змінна ціна від 0 до 3. Таблиця ризик = [3; 7; 2; 4]. Максимізувати ціна і мінімізувати ризик."
  ]) {
    const relation=await compiler(texte,false,7);
    assert.equal(relation,"?pareto",texte);
    const code=await compiler(relation+"\n"+texte,false,5);
    assert.equal(code,execFileSync("build/uklean",["semantique","--auto"],{input:texte,encoding:"utf8"}),texte);
  }
  for(const erreur of ["1/x", "x^40", "f(x)", "x і", "x. Умова x > 0"])
    await assert.rejects(compiler("?pareto\nЗмінна x від 0 до 3. Мінімізуй "+erreur+".",false,5),{code:3});

  // Oracle indépendant. Comparer chaque décision à toutes les autres.
  for(let a=-2;a<=2;a++) for(let b=0;b<=5;b++) for(const sens of [-1,1]) {
    const texte="Нехай x від -2 до 2. Нехай y від 0 до 3. Умова x^2 + y ≤ "+b+
      ". Максимізуй x*y + ("+a+")*x^2. "+(sens===1?"Максимізуй":"Мінімізуй")+" y^2 - x.";
    const code=await compiler("?pareto\n"+texte,false,5);
    const points=[];
    for(let x=-2;x<=2;x++) for(let y=0;y<=3;y++)
      if(x*x+y<=b)points.push([x,y,x*y+a*x*x,y*y-x]);
    const front=points.filter(([, ,u,v])=>!points.some(([, ,s,t])=>
      s>=u && sens*t>=sens*v && (s!==u || t!==v)));
    const lignes=Array.from(code.matchAll(/^  \(\[([^\]]*)\], \[([^\]]*)\]\),?$/gm),m=>
      (m[1]+", "+m[2]).split(", ").map(Number));
    assert.deepEqual(lignes,front.map(p=>p.map(x=>x||0)),texte);
  }
};

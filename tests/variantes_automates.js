// Author : Dmytro Shytyi , date 21:12:2026
// Les noms, les opérations et les positions varient indépendamment.
"use strict";
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");

module.exports = async compiler => {
  const operateurs = [
    ["+", (a,b) => a+b], ["−", (a,b) => a-b],
    ["×", (a,b) => a*b], ["÷", (a,b) => a/b]
  ];
  let n = 0, modules = "import Std\n";
  const valeurs = [];
  for (const [signe, appliquer] of operateurs) {
    for (const titre of ["", "Змоделюй протокол Модуль", "Опишіть автомат Дисплей"]) {
      for (const verbe of ["перейти","перейде","переходимо","перейдіть"]) {
        for (const ordre of [0,1,2]) {
          const depart = "позиція " + (n+1), but = "новий стан " + (200+n);
          const b = 2+n%9, a = (1+n%5)*b;
          const evenement = a + " " + signe + " " + b;
          const source = "зі стану " + depart;
          const action = "після події " + evenement;
          const cible = "до стану " + but;
          const regle = [[source,action,verbe,cible], [action,source,verbe,cible],
                         [verbe,source,cible,action]][ordre].join(" ");
          const debut = "Початковий стан " + depart;
          const clauses = n%2 ? [regle,debut] : [debut,regle];
          const texte = (titre ? titre+n+". " : "") + clauses.join(". ") + ".";
          const formule = await compiler(texte,false,7);
          assert.equal(formule,"?etats 2 1 2",texte);
          const lean = await compiler(formule+"\n"+texte,false,5);
          assert(lean.includes("s1 -- "+depart+"\n") && lean.includes("s2 -- "+but+"\n"),texte);
          assert(lean.includes("valeurAffichee = some ("+appliquer(a,b)+" : Int)"),texte);
          if (n%13===0) {
            modules+="namespace Cas"+n+"\n"+lean.replace("import Std\n","")+"\nend Cas"+n+"\n";
            valeurs.push(String(appliquer(a,b)));
          }
          await assert.rejects(compiler(texte.replace(verbe,"не "+verbe),false,7),{code:3});
          n++;
        }
      }
    }
  }
  const reponses=execFileSync("lean",["--stdin","-DwarningAsError=true"],
    {input:modules,encoding:"utf8",timeout:60000});
  assert.deepEqual(reponses.trim().split("\n"),valeurs);
  console.log(n,"variantes et leurs négations contrôlées,",valeurs.length,"exécutions Lean.");
};

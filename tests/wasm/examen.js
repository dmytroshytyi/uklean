// Author : Dmytro Shytyi , date 22:12:2026
"use strict";
const assert = require("node:assert/strict");
const {spawnSync} = require("node:child_process");
const fs = require("node:fs");

module.exports = async function(compiler) {
  // Les références du test restent hors du compilateur.
  const textes = new Map(fs.readFileSync("exemples/cahier.tsv","utf8").split("\n")
    .filter(x=>/^\d+\t/.test(x)).map(x=>x.split("\t").slice(0,2)));
  const paires = [
    [94,"400/11",36,"38 секунд","53 секунди",50,"99/2"],
    [120,"1288000/13",95200,"40000","13000",32200,30940],
    [183,30,23,"30","36",36,26],
    [256,176,192,"8 з","6 з",132,144],
    [291,"39/10",390,"22","25","9/2",450],
    [404,135,81,"900","600",90,54],
    [455,240,150,"4 яблука","3 яблука",180,120],
    [676,21,33,"8 собак","9 собак",23,36],
    [707,6,9,"6300","8400",9,12],
    [750,6,3,"п'ятдесят чотири","сорок вісім",6,4],
    [815,17,11,"4 годин","2 годин","17/2","11/2"],
    [824,18,14,"14 очок","20 очок",30,26],
    [1043,"7/2",3,"$5","$8","11/2",5],
    [1310,2180,2280,"300","350",2280,2330]
  ];
  async function verifier(texte,choix,attendu) {
    const input="?examen"+choix+"\n"+texte;
    const natif=spawnSync("build/uklean",["formule"],{input,encoding:"utf8",timeout:90000});
    assert.equal(natif.status,0,natif.stderr+texte);
    assert.equal(natif.stderr.trim(),String(attendu),texte);
    const code=await compiler(input,false,5);
    assert.equal(code,natif.stdout);
    assert.match(code,/^-- Modification examinée[.] .+$/m);
    assert.match(code,/^-- Question[.] .+[?]$/m);
    assert.match(code,/^theorem distinction /m);
    assert.equal(code.includes("def solution"),choix!=="");
    if(choix)assert.match(code,/^theorem lecture /m);
  }
  for(const [i,a,b,avant,apres,c,d] of paires){
    const t=textes.get(String(i));
    assert(t.includes(avant));
    await verifier(t,"",a+"\n"+b);
    await verifier(t.replaceAll(avant,apres),"",c+"\n"+d);
  }
  const autre="Іван та його сусідка Оля їдять по 5 груш на день. Скільки груш вони з'їдять за 12 днів?";
  await verifier(autre," oui",120);
  await verifier(autre," non",72);
  for(const refus of [autre.replace("по ",""),autre.replace("груш вони","книг вони"),
      autre.replace("5","1"),autre.replace("їдять","не їдять"),autre.replace("днів","тижнів"),
      textes.get("94").replace("400","800"),textes.get("404").replace("на 5","до 5"),
      textes.get("707").replace("ще ",""),textes.get("750").replace("шість","сім"),
      textes.get("824").replace("Саша під","Джулія під")]){
    await assert.rejects(compiler("?examen\n"+refus,false,5),{code:2},refus);
  }
  console.log("Examen de 14 relations, de leurs variantes, des deux décisions et de 10 refus.");
};

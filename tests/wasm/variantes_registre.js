// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const { execFileSync } = require("node:child_process");

// Les valeurs attendues viennent des invariants, sans accès au cahier.
// Grouper les modules pour ne démarrer Lean qu'une fois par lot.
module.exports = async function(compiler) {
  let total=0, refus=0, modules=[], valeurs=[];
  function verifier() {
    const input="import Std\n"+modules.join("\n");
    const sortie=execFileSync("lean",["--stdin","-DwarningAsError=true"],
                              {input,encoding:"utf8",timeout:120000});
    assert.deepEqual(sortie.trim().split("\n"),valeurs);
    modules=[];
    valeurs=[];
  }
  async function essai(texte, attendu) {
    const lire=()=>compiler("?registre\n"+texte,false,5);
    if (attendu===null) {
      await assert.rejects(lire(),{code:2},texte);
      ++refus;
      return;
    }
    const source=await lire();
    assert.match(source,/theorem reponseUnique/,texte);
    const nom="Cas"+(++total);
    modules.push("namespace "+nom+"\n"+source.replace("import Std\n","")+"\nend "+nom);
    valeurs.push(String(attendu));
    if (modules.length===16) verifier();
  }
  for (const [a,datif,b,datifB] of [["Олена","Олені","Іван","Івану"],
                                    ["Марія","Марії","Роман","Роману"]]) {
    for (const n of [5,7,9,10]) {
      const debut=a+" має 60 книг. "+b+" має 30 книг. ";
      const aller=a+" передала "+datifB+" "+n+" книг. ";
      const retour=b+" передав "+datif+" "+n+" книг. ";
      const solde="Скільки книг має "+a+"?";
      await essai(debut+aller+solde,60-n);
      await essai(debut+retour+solde,60+n);
      await essai(debut+aller+retour+solde,60);
      await essai(debut+aller+"Скільки книг отримав "+b+"?",n);
      await essai(debut+aller.replace("книг","яблук")+solde,null);
      const vente=a+" купила 60 книг по "+n+" грн. Вона продала 30 книг по 15 грн. ";
      await essai(vente+"Який прибуток отримала "+a+"?",30*(15-n));
      await essai(vente+"Який прибуток отримав "+b+"?",null);
      const rythme=a+" збирає "+n+" яблук за годину. Скільки яблук збере "+a+" за ";
      await essai(rythme+"120 хвилин?",2*n);
      await essai(rythme+"2 години?",2*n);
      await essai(rythme+"2 грами?",null);
      const parts=a+" має "+(n*10)+" книг. Вона втратила половину книг. Вона втратила 1/5 ";
      await essai(parts+"решти. "+solde,4*n);
      await essai(parts+"від початкової кількості книг. "+solde,3*n);
      await essai(parts+"від початкової кількості яблук. "+solde,null);
    }
  }
  for (const r of [5,7,9,10,15,20,25,30]) {
    const texte="Ціна 10000 грн. Націнка "+r+"%. Знижка "+r+"%";
    await essai(texte+". Яка ціна?",10000-r*r);
    await essai(texte+" від початкової ціни. Яка ціна?",10000);
  }
  if (modules.length) verifier();
  console.log(total,"variantes du registre vérifiées dans Lean et",refus,"refus.");
};

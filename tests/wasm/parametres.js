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
  // Deux quantités liées peuvent évoluer du même pas. Par exemple,
  // ajouter un litre à une boisson augmente aussi le volume final.
  assert.match(parametre, /^[a-z]+$/);
  const positions = new Set(parametre);
  assert.equal(positions.size, parametre.length);
  let i = 0;
  const variante = texte.replace(/[0-9]+/g, n =>
    positions.delete(String.fromCharCode(97 + i++)) ? String(Number(n) + delta) : n);
  assert.equal(positions.size, 0, "Paramètre absent dans " + texte);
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

function* ordres(indices) {
  if (!indices.length) yield [];
  for (const i of indices)
    for (const suite of ordres(indices.filter(k=>k!==i))) yield [i,...suite];
}

// Croiser trois devises et toutes les permutations de deux à quatre
// achats. Le quatrième pluriel exige un lemme fourni par la question.
function* paniers() {
  const offres = ["чотири яблука", "три апельсини", "два банани", "три абрикоси"];
  const noms = ["яблук", "апельсинів", "бананів", "абрикосів"];
  const lots = [4,3,2,3], tarifs = [5,10,15,20], quantites = [8,12,6,9];
  for (let n=2; n<=4; ++n) {
    const indices = Array.from({length:n}, (_,i)=>i);
    for (const devise of ["гривень","доларів","євро"]) {
      const prix = indices.map(i => offres[i]+" коштують "+lots[i]*tarifs[i]+" "+devise);
      const total = indices.reduce((s,i)=>s+quantites[i]*tarifs[i],0);
      for (const ordre of ordres(indices)) {
        const achats = ordre.map(i => quantites[i]+" "+noms[i]);
        const texte = "На ринку "+prix.join(", а ")+". Скільки заплатить Наталія за "+
          achats.slice(0,-1).join(", ")+" і "+achats.at(-1)+"?";
        const fin = noms[ordre.at(-1)];
        yield [texte, total, [texte.replace(fin,"огірків"), texte.replace(fin,noms[ordre[0]])]];
      }
    }
  }
}

// La quantité et l'effectif sont annoncés dans deux listes séparées.
// Permuter uniquement la seconde sans changer l'association au produit.
function* commandes() {
  const produits = ["печива","цукерок","пряників","тістечок"];
  const doses = [5,9,13,16], lots = [6,9,8,7];
  const liste = xs => xs.slice(0,-1).join(", ") + " і " + xs.at(-1);
  for (let n=2; n<=4; ++n) {
    const indices = Array.from({length:n}, (_,i)=>i);
    const recette = liste(indices.map(k=>doses[k]+" грамів цукру, щоб зробити партію "+produits[k]));
    const total = indices.reduce((s,k)=>s+doses[k]*lots[k],0);
    for (const ordre of ordres(indices)) {
      const commande = liste(ordre.map(k=>lots[k]+" партій "+produits[k]));
      const texte = "Олені потрібно "+recette+". Скільки цукру потрібно, щоб зробити "+commande+"?";
      const fin = "партій "+produits[ordre.at(-1)];
      yield [texte, total, [
        texte.replace(fin, "партій "+produits[ordre[0]]),
        texte.replace(fin, "партій тортів"),
        texte.replace("грамів цукру", "грамів солі")
      ]];
    }
  }
}

module.exports = async function(compiler) {
  const cahier = lignes("exemples/cahier.tsv");
  const essais = lignes("tests/parametres.tsv");
  const ids = new Set();
  // Contrôler le contenu du lot avant le premier appel au compilateur.
  const substitutions = [];
  for (const [id] of essais) {
    assert(!ids.has(id), "Numéro répété dans les paramètres " + id);
    ids.add(id);
    const [numero, texte] = cahier[Number(id)-1];
    assert.equal(numero, id);
    // Garder tous les nombres, mais demander un objet absent du récit.
    // Si la question introduit elle-même un prix unitaire, remplacer
    // sa devise. Tout autre objet vendu au même prix serait recevable.
    // La dernière demande prévaut sur un « скільки » dans le récit.
    const debut = [...texte.matchAll(/(?<!\p{L})[Сс]кільки /gu)].at(-1)?.index;
    const fin = debut === undefined ? "" : texte.slice(debut);
    const prix = /^([Сс]кільки \p{L}+ по [0-9]+ )долар\p{L}*/u;
    const autre = texte.slice(0, debut) + (prix.test(fin) ? fin.replace(prix, "$1тракторів")
      : fin.replace(/^([Сс]кільки) (?:жовтих |червоних |синіх |чайних |всього )?[\p{L}’']+/u, "$1 тракторів"));
    if (autre !== texte) substitutions.push(autre);
  }
  assert.equal(ids.size, 705, "Effectif des énoncés du tableau des paramètres");
  assert.equal(substitutions.length, 572, "Effectif des substitutions de cible");
  for (const autre of substitutions)
    await assert.rejects(compiler("?composition\n" + autre, false, 5), {code:2}, autre);

  let lot = [], n = 0;
  const sansImport = s => s.replace("import Std\n","").replace(/^#eval .*$/gm,"");
  function verifier() {
    const input = "import Std\n" + lot.join("\n");
    execFileSync("lean", ["--stdin", "-j1", "-DwarningAsError=true"],
                 {input, encoding:"utf8", timeout:90000});
    lot = [];
  }
  for (const [id, parametre, pas] of essais) {
    const [, texte, formule] = cahier[Number(id)-1];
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
  // Énumérer des suites de une à trois étapes. Le montant initial
  // rend tous les dixièmes entiers. Chaque étape choisit sa propre base.
  let tarifs = 0;
  async function variations(texte, prix, profondeur) {
    if (profondeur === 3) return;
    for (const [verbe, signe] of [["зросла",1],["знизилася",-1]]) {
      for (const [base, montant] of [["початкової",1000],["попередньої",prix]]) {
        const suivant = prix + signe * montant / 10;
        const phrase = texte + " Ціна " + verbe + " на 10% від " + base + " ціни.";
        const question = phrase + " Яка кінцева ціна?";
        assert.equal(await compiler(question, false, 6), "?composition", question);
        const calcul = await compiler("?composition\n" + question, false, 5);
        const nom = "Prix" + tarifs++;
        lot.push("namespace " + nom + "\n" + sansImport(calcul) +
          "\nexample : Registre.solution = " + suivant + " := by decide +kernel\nend " + nom + "\n");
        if (lot.length === 16) verifier();
        await variations(phrase, suivant, profondeur + 1);
      }
    }
  }
  await variations("Початкова ціна 1000 гривень.", 1000, 0);
  assert.equal(tarifs, 4 + 16 + 64);
  console.log(tarifs, "suites de prix contrôlées dans Lean.");
  // Générer les effectifs avant le texte. Les deux questions ont
  // exactement les mêmes données et des cibles complémentaires.
  let groupes = 0;
  for (const [nombre, mots] of [[2,"два класи"],[3,"три класи"],[5,"п'ять класів"]]) {
    for (const filles of [0,5,10,15,20,25]) {
      const phrase = "У школі " + mots + " мають усього " + (nombre*25) +
        " учнів. Кожен клас має однакову кількість учнів, і в кожному класі " +
        (filles*4) + "% учнів становлять дівчата. Скільки ";
      for (const [cible, effectif] of [["дівчат",filles],["хлопців",25-filles]]) {
        const question = phrase + cible + " у кожному класі?";
        const relation = await compiler(question, false, 6);
        assert.equal(relation, "?composition", question);
        const preuve = await compiler(relation + "\n" + question, false, 5);
        lot.push("namespace Classe" + groupes + "\n" + sansImport(preuve) +
          "\nexample : Registre.solution = " + effectif + " := by decide +kernel\nend Classe" + groupes + "\n");
        if (lot.length === 16) verifier();
        ++groupes;
      }
    }
  }
  assert.equal(groupes, 36);
  console.log(groupes, "questions complémentaires contrôlées dans Lean.");
  let commandesLues = 0, associationsRefusees = 0;
  for (const [texte, total, erreurs] of [...commandes(), ...paniers()]) {
    assert.equal(await compiler(texte, false, 6), "?composition", texte);
    const code = await compiler("?composition\n" + texte, false, 5);
    const nom = "Commande" + commandesLues++;
    lot.push("namespace " + nom + "\n" + sansImport(code) +
      "\nexample : Registre.solution = " + total + " := by decide +kernel\nend " + nom + "\n");
    if (lot.length === 16) verifier();
    for (const autre of erreurs) {
      assert.notEqual(autre, texte);
      ++associationsRefusees;
      await assert.rejects(compiler("?composition\n" + autre, false, 5), {code:2}, autre);
    }
  }
  assert.equal(commandesLues, 128);
  assert.equal(associationsRefusees, 288);
  console.log(commandesLues, "commandes vérifiées et", associationsRefusees, "associations refusées.");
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
  assert.equal(n, 3 * ids.size);
  console.log(substitutions.length, "objets absents et", nb, "unités incompatibles refusés.");
  console.log(nb, "graphes calculés et autant de cycles refusés.");
  console.log(ids.size, "énoncés et", n, "variantes numériques contrôlés dans Lean.");
};

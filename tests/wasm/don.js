// Author : Dmytro Shytyi , date 21:12:2026
"use strict";
const assert = require("node:assert/strict");
const {execFileSync, spawnSync} = require("node:child_process");

function ordres(blocs) {
  if (!blocs.length) return [[]];
  return blocs.flatMap((bloc, i) =>
    ordres(blocs.filter((_, j) => i !== j)).map(suite => [bloc, ...suite]));
}

// Croiser les deux titulaires possibles, deux ordres et les paires de
// prénoms distincts. La réponse attendue précède la lecture par le moteur.
async function verifierPrenoms(compiler) {
  const personnes = [
    ["Олена","Олени","Олені",1],["Оксана","Оксани","Оксані",1],
    ["Марія","Марії","Марії",1],["Ірина","Ірини","Ірині",1],
    ["Іван","Івана","Іванові",0],["Марко","Марка","Маркові",0],
    ["Софія","Софії","Софії",1],["Тарас","Тараса","Тарасові",0],
    ["Петро","Петра","Петрові",0],["Микола","Миколи","Миколі",0],
    ["Дмитро","Дмитра","Дмитрові",0],["Олег","Олега","Олегові",0],
    ["Анна","Анни","Анні",1],["Катерина","Катерини","Катерині",1],
    ["Марина","Марини","Марині",1],["Наталія","Наталії","Наталії",1]];
  let n = 0;
  for (const a of personnes) for (const b of personnes) {
    if (a === b) continue;
    const verbe = a[3] ? "віддала" : "віддав";
    for (const titulaire of [a, b]) for (const ordre of [[a[0],verbe,b[2]], [b[2],verbe,a[0]]]) {
      const texte = "У "+titulaire[1]+" було 23 яблука. "+ordre.join(" ")+
        " 6 яблук. Скільки яблук тепер має "+titulaire[0]+"?";
      const attendu = titulaire === a ? 17 : 29;
      assert.equal(await compiler(texte, false, 7), "?don", texte);
      const code = await compiler("?don\n"+texte, false, 5);
      assert.ok(code.includes("theorem resultat : ukrainien = "+attendu+" :="), texte);
      const passage = code.match(/^def passage : Don.Passage := ⟨"([^"]+)", "([^"]+)"/m);
      assert.equal(passage[1], a[0].toLowerCase(), texte);
      const choix = code.match(/^def candidats : List String := (\[.*\])$/m);
      const noms = choix ? JSON.parse(choix[1]) : [passage[2]];
      assert.ok(noms.includes(b[0].toLowerCase()), texte);
      if (choix) assert.ok(code.includes("theorem alternatives"), texte);
      ++n;
    }
  }
  assert.equal(n, 960);
  console.log(n, "affectations de rôles vérifiées dans WebAssembly.");
}

// Une source altérée doit échouer sur la proposition, sans afficher le solde.
const lean = ["--stdin", "-j1", "-M1024", "-DElab.async=false", "-DwarningAsError=true"];
function refuser(original, faux, erreur = /Don\.verifier original lexique certificat = some ukrainien\s+is false/) {
  assert.notEqual(faux, original);
  const controle = spawnSync("lean", lean, {input:faux, encoding:"utf8", timeout:90000});
  assert.equal(controle.status, 1, controle.stdout);
  assert.match(controle.stdout, erreur);
  assert.match(controle.stdout, /^Refus$/m);
  assert.doesNotMatch(controle.stdout, /^\d+$/m);
}

async function verifierMots(compiler, recit) {
  const code = await compiler("?don\n"+recit, false, 5);
  const mots = '["олені", "віддала", "оксана", "5", "яблук"]';
  const negation = '["олені", "не", "віддала", "оксана", "5", "яблук"]';
  assert.ok(code.includes("def mots : List String := "+mots));
  assert.ok(code.includes('def original : String := "' + recit + '"'));
  const faux = [
    code.replace(mots, negation),
    code.replace("Олені віддала", "Олені не віддала"),
    code.replace(mots, negation).replace("Олені віддала", "Олені не віддала"),
    code.replace("було 12", "було 21"),
    code.replace("має Олена?", "має Оксана?"),
    code.replace("має Олена?", "не має Олена?"),
    code.replace('def titulaire := "олена"', 'def titulaire := "оксана"'),
    code.replace('def cible := "олена"', 'def cible := "оксана"'),
    code.replace('⟨"оксана", "олена"', '⟨"олена", "оксана"'),
    code.replace(' "яблуко", 5⟩', ' "груша", 5⟩'),
    code.replace(' "яблуко", 5⟩', ' "яблуко", 6⟩'),
    code.replace('(.datif, "олені", "олена")', '(.datif, "олені", "оксана")'),
    code.replace(mots, '["віддала", "олені", "оксана", "5", "яблук"]')
  ];
  // Changer à la fois la source et les mots oblige Lean à rejouer la grammaire.
  for (const [mot, remplacement] of [
    ["віддала","продала"], ["віддала","віддав"], ["віддала","віддала віддала"],
    ["віддала",""], ["віддала","нібито віддала"], ["5","6"], ["яблук","груш"],
    ["5 яблук","яблук 5"], ["Оксана","Оксана Оксана"]
  ]) {
    const phrase = "Олені віддала Оксана 5 яблук".replace(mot, remplacement).replace(/ +/g, " ");
    const liste = phrase.toLowerCase().split(" ").map(s=>JSON.stringify(s)).join(", ");
    faux.push(code.replace("Олені віддала Оксана 5 яблук",phrase).replace(mots,"["+liste+"]"));
  }
  for (const module of faux) refuser(code, module);
  for (const texte of [recit.replace("віддала","не віддала"), recit.replace("віддала","віддав"),
                       recit.replace("віддала","віддала віддала"), recit.replace("віддала","нібито віддала")]) {
    await assert.rejects(compiler(texte, false, 7), {code:3}, texte);
    await assert.rejects(compiler("?don\n"+texte, false, 5), {code:3}, texte);
  }
  // Cardinal composé, apostrophe typographique et coupure de ligne.
  const variante = recit.replace("було 12", "було двадцять п’ять").replace(". Олені", ".\nОлені")
    .replace("5 яблук", "одинадцять яблук");
  const source = await compiler("?don\n"+variante, false, 5);
  assert.equal(execFileSync("lean", lean, {input:source, encoding:"utf8"}), "36\n");
  console.log(faux.length, "modifications refusées par le vérificateur de lecture.");
}

// Combiner deux types de dons sur une à neuf étapes. Le calcul
// de référence conserve chaque découvert, même après un nouveau crédit.
async function verifierOrdres(compiler) {
  const retraits = ["Олена віддала Ірині 3 яблука. ", "Ірині три яблука віддала Олена. "];
  const credits = ["Олені віддала Оксана 5 яблук. ", "Оксана віддала Олені п’ять яблук. "];
  let admis = 0, refus = 0;
  for (let taille=1; taille<=9; ++taille) {
    for (let ordre=0; ordre<2**taille; ++ordre) {
      let texte = "В Олени було 12 яблук. ";
      const operations = [];
      let solde = 12, possible = true;
      for (let i=0; i<taille; ++i) {
        const credit = (ordre >> i) & 1;
        texte += (credit ? credits : retraits)[(ordre+i)%2];
        operations.push(credit ? "+ 5" : "- 3");
        solde += credit ? 5 : -3;
        if (solde < 0) possible = false;
      }
      texte += "Скільки яблук тепер має Олена?";
      if (!possible) {
        await assert.rejects(compiler(texte, false, 7), {code:3}, texte);
        await assert.rejects(compiler("?don\n"+texte, false, 5), {code:3}, texte);
        ++refus;
        continue;
      }
      assert.equal(await compiler(texte, false, 7), "?don", texte);
      const code = await compiler("?don\n"+texte, false, 5);
      assert.equal((code.match(/^def passage\d* /gm)||[]).length, taille, texte);
      const calculs = code.matchAll(/^def (?:solde\d+|ukrainien) : Nat := \w+ ([+-] \d+)$/gm);
      assert.deepEqual(Array.from(calculs, m => m[1]), operations, texte);
      assert.ok(code.includes("theorem resultat : ukrainien = "+solde+" :="), texte);
      ++admis;
    }
  }
  assert.equal(admis, 956);
  assert.equal(refus, 66);
  console.log(admis, "suites admises et", refus, "découverts refusés dans WebAssembly.");
}

async function verifierSuite(compiler) {
  const stock = "В Олени було 12 яблук. ";
  const entree = "Олені віддала Оксана 5 яблук. ";
  const sortie = "Олена віддала Ірині 3 яблука. ";
  const question = "Скільки яблук тепер має Олена?";
  async function certifier(dons, attendu) {
    const texte = stock+dons+question;
    assert.equal(await compiler(texte, false, 7), "?don", texte);
    const code = await compiler("?don\n"+texte, false, 5);
    assert.ok(code.includes("theorem parcours : Don.Parcours"));
    assert.equal(execFileSync("lean", lean, {input:code, encoding:"utf8"}), attendu+"\n");
    return code;
  }
  const code = await certifier(entree+sortie, 14);
  const recit = stock+entree+sortie+question;
  assert.equal(execFileSync("build/uklean", ["semantique", "--auto"], {
    input:recit, encoding:"utf8", stdio:["pipe","pipe","pipe"]
  }), code);

  // Modifier aussi les conclusions pour isoler le contrôle de la lecture.
  refuser(code, code.replace("solde1 - 3", "solde1 + 3").replaceAll(" 14 :=", " 20 :="));
  for (const [avant, apres] of [
    ["[don1, don2]", "[don2, don1]"], ["[don1, don2]", "[don1]"],
    ["[don1, don2]", "[don1, don2, don2]"], [sortie, ""],
    [entree+sortie, sortie+entree], ["Олена віддала", "Олена не віддала"],
    ['⟨"олена", "ірина"', '⟨"ірина", "олена"'],
    ['"яблуко", 3⟩', '"яблуко", 4⟩'], ['"яблуко", 3⟩', '"груша", 3⟩'],
    ['("ірині", "ірина")', '("ірині", "оксана")']
  ]) refuser(code, code.replace(avant, apres));

  // Les deux signes inversés conservent 12. Seule la trace distingue les soldes.
  const egal = await certifier(entree+sortie.replace("3 яблука","5 яблук"), 12);
  refuser(egal, egal.replace("12 + 5", "12 - 5").replace("solde1 - 5", "solde1 + 5"),
    /Don\.trace certificat = List.map some soldes\s+is false/);
  const tiers = await certifier(entree+sortie.replace("Ірині","Марині")+entree, 19);
  refuser(tiers, tiers.replace('["марина", "мариня"]', '["марина", "олена"]'));
  const long = await certifier((entree+sortie).repeat(9)+entree, 35);
  assert.equal((long.match(/^def passage\d+ /gm)||[]).length, 19);

  // Un retrait de trois sur deux reste impossible même si cinq arrivent ensuite.
  const decouvert = stock.replace("12 яблук","2 яблука")+sortie+entree+question;
  const controle = code + '\nopen Transfert\n' +
    'def decouvert := Don.lire "'+decouvert+'" lexique\n' +
    'example : decouvert.isSome = true := by decide +kernel\n' +
    'example : decouvert.bind Don.evaluer = none := by decide +kernel\n';
  assert.equal(execFileSync("lean", lean, {input:controle, encoding:"utf8"}), "14\n");
  for (const texte of [decouvert, recit.replace("Олена віддала","Олена не віддала"),
      recit.replace("Ірині","Олені"), recit.replace("Ірині ",""), recit.replace("3 яблука","3 груші"),
      recit.replace("Олена віддала","Олена віддав"), recit.replace("Олена віддала","Оксана віддала")]) {
    await assert.rejects(compiler(texte, false, 7), {code:3}, texte);
    await assert.rejects(compiler("?don\n"+texte, false, 5), {code:3}, texte);
  }
  console.log("Suites de dons, soldes intermédiaires et modifications du certificat vérifiés.");
}

module.exports = async function(compiler) {
  await verifierPrenoms(compiler);
  await verifierSuite(compiler);
  await verifierOrdres(compiler);
  let total = 0;
  for (const [sujet, datif, signe, reponse] of [
    ["Олена", "Оксані", "-", 7], ["Оксана", "Олені", "+", 17]
  ]) {
    const modules = [];
    for (const ordre of ordres([sujet, "віддала", datif, "5 яблук"])) {
      const texte = "В Олени було 12 яблук. "+ordre.join(" ")+". Скільки яблук тепер має Олена?";
      assert.equal(await compiler(texte, false, 7), "?don", texte);
      const code = await compiler("?don\n"+texte, false, 5);
      assert.ok(code.includes("def ukrainien : Nat := 12 "+signe+" 5"), texte);
      assert.ok(code.includes("theorem resultat : ukrainien = "+reponse+" :="), texte);
      if (!modules.length) {
        const natif = execFileSync("build/uklean", ["semantique", "--auto"], {
          input:texte+"\r\n", encoding:"utf8", stdio:["pipe","pipe","pipe"], timeout:90000
        });
        assert.equal(natif, code);
      }
      modules.push(code);
      ++total;
    }
    // Charger la grammaire une fois par lot. Chaque certificat garde son espace de noms.
    const modele = modules[0].split("namespace Transfert\n")[0];
    for (let k=0; k<modules.length; k+=6) {
      const input = modele + modules.slice(k,k+6).map((code, i) => {
        assert.ok(code.startsWith(modele));
        return "namespace Ordre"+i+"\n"+code.slice(modele.length)+"\nend Ordre"+i+"\n";
      }).join("");
      const sortie = execFileSync("lean", lean, {input, encoding:"utf8", timeout:90000});
      assert.equal(sortie, (reponse+"\n").repeat(6));
    }

    // Une opération erronée et sa réponse cohérente passent le seul
    // contrôle arithmétique. Le contrôle des rôles doit les rejeter.
    const inverse = reponse === 7 ? 17 : 7;
    const faux = modules[0].replace("12 "+signe+" 5", inverse === 7 ? "12 - 5" : "12 + 5")
      .replace("ukrainien = "+reponse, "ukrainien = "+inverse);
    const seul = faux.slice(0, faux.indexOf("theorem lecture")) +
      "theorem resultat : ukrainien = "+inverse+" := by decide +kernel\n#eval ukrainien\nend Transfert\n";
    assert.equal(execFileSync("lean", lean, {input:seul, encoding:"utf8"}), inverse+"\n");
    refuser(modules[0], faux);
    refuser(modules[0], modules[0].replace('def datif : String × String := ("', '$&х'));
  }
  // Une liste de candidats qui inclut le donneur ne conserve plus le solde.
  const tiers = "У Марка було 23 яблука. Марині віддав Марко 6 яблук. Скільки яблук тепер має Марко?";
  const original = await compiler("?don\n"+tiers, false, 5);
  const invalide = original.replace('["марина", "мариня"]', '["марина", "марко"]');
  refuser(original, invalide);
  // Une énumération peut répéter l'objet ou le sous-entendre.
  const liste = "У Тараса є 120 яблук. Він віддає 25 яблук Алісі, 30 Бонні та 12 Нікі. Скільки яблук залишилося у Тараса?";
  const paire = "У Марії було 52 груші. Вона дарує 4 груші Алісі та 12 Нікі. Скільки груш залишилося у Марії?";
  const famille = "У Марти було 36 фішок. Вона віддала 5 фішок Олегу, 4 фішки Івану та три фішки сестрі. Скільки фішок у Марти залишилося?";
  const crayons = "Учитель Петро має 12 олівців. Він віддав 2 олівці Олені, 1 Дмитру та два Маші. Скільки олівців у Петра?";
  for (const [texte,calcul,solde] of [[liste,"a-b-c-d",53],[paire,"a-b-c",36],
       [famille,"a-b-c-3",24],[crayons,"a-b-c-2",7]]) {
    assert.equal(await compiler(texte, false, 7), calcul);
    const module = await compiler(calcul+"\n"+texte, false, 5);
    assert.equal(execFileSync("lean", lean, {input:module, encoding:"utf8"}), solde+"\n");
    const natif = execFileSync("build/uklean", ["semantique", "--auto"], {
      input:texte+"\n", encoding:"utf8", stdio:["pipe","pipe","pipe"]
    });
    assert.equal(natif, module);
    await assert.rejects(compiler("?don\n"+texte, false, 5), {code:3});
  }
  for (const faute of [liste.replace("30 Бонні","130 Бонні"), liste.replace("12 Нікі","12"),
       crayons.replace("два Маші","два"), crayons.replace("два Маші","десять Маші"),
       famille.replace("три фішки","три фішок"), famille.replace("сестрі","сестра"),
       famille.replace("віддала","віддав"), famille.replace("4 фішки","4 груші"),
       liste.replace("25 яблук","25 груш"), liste.replace("залишилося у Тараса","залишилося у Бонні")])
    await assert.rejects(compiler(faute, false, 7), {code:3}, faute);
  // Le prénom invariable ne doit pas bloquer le lecteur des dons en chaîne.
  const suite = "Ерін має 8 льодяників. Її мати дає Ерін ще 11 льодяників. Якщо Ерін віддає 4 своїх льодяників Елі, скільки льодяників у неї залишилося?";
  await assert.rejects(compiler(suite, false, 7), {code:2});
  const relation = await compiler(suite, false, 6);
  assert.equal(relation, "a+b-c");
  const chaine = await compiler(relation+"\n"+suite, false, 5);
  assert.equal(execFileSync("lean", ["--stdin", "-DwarningAsError=true"],
    {input:chaine, encoding:"utf8", timeout:90000}).trim(), "15");
  // Le marqueur seul ne permet ni de choisir un signe ni de fournir du Lean.
  const recit = "В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?";
  await verifierMots(compiler, recit);
  for (const texte of [recit.replace("має Олена", "має Оксана"),
                        recit.replace("Олені", "Марії"), recit+"\n#eval 17", "12+5"]) {
    await assert.rejects(compiler("?don\n"+texte, false, 5), e => [2,3].includes(e.code), texte);
  }
  console.log(total, "ordres vérifiés dans Lean et cinq certificats altérés refusés.");
};

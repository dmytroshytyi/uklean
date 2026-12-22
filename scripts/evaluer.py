# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les questions dans la page autonome. Vérifier les réponses avec Lean."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess
from resoudre import verifier

from playwright.sync_api import sync_playwright


# Ces indices de surface peuvent se recouper. Ils orientent la relecture
# des refus sans attribuer automatiquement une cause à l'échec.
INDICES = {
    "pourcentage": r"%|відсот|процент",
    "fraction": r"\d\s*/\s*\d|половин|третин|чверт",
    "décimale": r"\d[,.]\d{1,2}(?!\d)",
    "prix": r"[$€₴]|долар|грив|євро|\bцент(?!р)|кошту|ціна",
    "temps": r"\b(?:годин|хвилин|секунд|тиж|місяц|рокі?в|роки|день|днів|дні)",
    "comparaison": r"\b(?:більш|менш|старш|молодш|вдвіч|удвіч|втрич|утрич)",
}


def indices(texte):
    return [k for k, motif in INDICES.items() if re.search(motif, texte.lower())]


def proposer_ferme(question):
    # Le programme natif confronte les deux textes au même modèle Lean.
    r = subprocess.run(["build/uklean", "ferme", "auto"], input=question,
                       text=True, capture_output=True, timeout=60)
    if r.returncode in (2, 3):
        return None
    r.check_returncode()
    valeur = subprocess.run(["lean", "--stdin", "-DwarningAsError=true"], input=r.stdout,
                            text=True, capture_output=True, timeout=60, check=True)
    return int(valeur.stdout.strip()), "Ferme.resultat"


def essayer_proposition(question):
    # Le proposeur reçoit seulement la question. Un rejet conserve le refus
    # initial. Une panne du vérificateur doit interrompre la mesure.
    from proposer import proposer
    from verifier_proposition import verifier as certifier

    candidat = proposer(question)
    if not candidat:
        return proposer_ferme(question)
    try:
        module = certifier(question, json.dumps(candidat), "build/uklean")
    except (ValueError, subprocess.CalledProcessError) as e:
        if isinstance(e, subprocess.CalledProcessError) and e.returncode not in (1, 2, 3):
            raise
        return None
    resultat = subprocess.run(["lean", "--stdin", "-DwarningAsError=true"], input=module,
                              text=True, capture_output=True, timeout=60, check=True)
    v = Fraction(resultat.stdout.strip())
    valeur = int(v) if v.denominator == 1 else str(v)
    return valeur, "registre " + ",".join(e["action"] for e in candidat["etapes"])


def evaluer(page, cas, pool, propositions=False, examen=None):
    # Le navigateur ne reçoit ni les solutions ni les identifiants.
    # Une restitution de texte et un refus ne sont pas des réponses numériques.
    reponses = page.evaluate("""async ([questions, examen]) => {
      const lot = [];
      for (const texte of questions) {
        const champ = document.getElementById("uk");
        champ.value = texte;
        champ.dispatchEvent(new Event("input"));
        await compiler();
        let modification = false, donnee = null;
        if (examen) {
          const panneau = document.getElementById("bases");
          if (!panneau.hidden && panneau.dataset.mode === "?examen") {
            // Le banc choisit la seconde branche pour chaque conflit, avant toute notation.
            await document.getElementById("solde").onclick();
            if (relationLue !== "?examen non") throw Error("Décision non appliquée.");
            modification = true;
          } else if (!document.getElementById("manque").hidden) {
            const grandeur = /кілометр/iu.test(texte) && /мілілітр|мл/iu.test(texte) ? "km_tour" :
                             /долар/iu.test(texte) && /годин/iu.test(texte) ? "salaire_horaire" : null;
            if (grandeur && examen[grandeur]) {
              const valeur = examen[grandeur];
              await compiler(false, false, valeur);
              if (parametre !== valeur) throw Error("Donnée non appliquée.");
              donnee = {grandeur, valeur};
            }
          }
        }
        const code = document.getElementById("code").textContent;
        const nature = !code ? "refus" : code.includes("namespace Texte") ? "texte" : "calcul";
        lot.push({nature, modification, donnee, scolaire: typeof relationLue !== "undefined" && relationLue === "?scolaire",
                  code: nature === "calcul" ? code : ""});
      }
      return lot;
    }""", [[x["question"] for x in cas], examen])
    calculs = [(x["id"], "règles", r["code"]) for x, r in zip(cas, reponses, strict=True)
               if r["nature"] == "calcul"]
    lots = [calculs[i:i+32] for i in range(0, len(calculs), 32)]
    controles = {r["id"]: r for lot in pool.map(lambda bloc: list(verifier(bloc)), lots) for r in lot}
    for entree, sortie in zip(cas, reponses, strict=True):
        valeur = None
        nature = sortie["nature"]
        if nature == "calcul":
            controle = controles[entree["id"]]
            nature, valeur = controle["statut"], controle["valeur"]
            if nature == "nombre":
                v = Fraction(valeur)
                valeur = int(v) if v.denominator == 1 else str(v)
                nature = "exact" if valeur == entree["answer"] else "erreur"
        commande = next((l for l in sortie["code"].splitlines() if l.startswith("#eval ")), None)
        origine = None
        motif = re.search(r"^-- Convention scolaire[.] (.+)$", sortie["code"], re.M)
        if sortie["scolaire"] != bool(motif):
            raise ValueError(f"Convention sans provenance pour {entree['id']}.")
        if motif:
            origine = "scolaire"
        changement = re.search(r"^-- Modification examinée[.] (.+)$", sortie["code"], re.M)
        if sortie["modification"] != bool(changement) or (changement and motif):
            raise ValueError(f"Modification sans provenance pour {entree['id']}.")
        if changement:
            motif, origine = changement, "modification"
        if sortie["donnee"]:
            if motif or not examen or not commande:
                raise ValueError("Origine de la donnée incohérente.")
            origine = "complément"
        if propositions and nature == "refus":
            lecture = essayer_proposition(entree["question"])
            if lecture:
                valeur, commande = lecture
                origine = "proposition"
                nature = "exact" if valeur == entree["answer"] else "erreur"
        ligne = dict(id=entree["id"], statut=nature, obtenu=valeur, attendu=entree["answer"],
                     commande=commande, indices=indices(entree["question"]),
                     annotations=entree.get("annotations"))
        if motif:
            ligne["convention"] = motif[1]
            question = re.search(r"^-- Question[.] (.+)$", sortie["code"], re.M)
            if question:
                ligne["question_posee"] = question[1]
            paire = re.search(r"^theorem montants : (\w+) = \(\((\d+) : Rat\) / (\d+)\) ∧ "
                              r"(\w+) = \(\((\d+) : Rat\) / (\d+)\)", sortie["code"], re.M)
            if paire:
                lectures = {paire[k]: str(Fraction(int(paire[k+1]), int(paire[k+2])))
                            for k in (1, 4)}
                if len(set(lectures.values())) != 2 or str(valeur) not in lectures.values():
                    raise ValueError(f"Lecture incohérente pour {entree['id']}.")
                ligne["lectures"] = lectures
        if changement and (not question or not paire or lectures.get("seconde") != str(valeur)
                           or "theorem lecture : Registre.solution = Registre.seconde " not in sortie["code"]):
            raise ValueError(f"Seconde lecture sans preuve pour {entree['id']}.")
        if sortie["donnee"]:
            ligne["donnee"] = sortie["donnee"]
        if origine:
            ligne["origine"] = origine
        yield ligne


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("corpus", type=Path)
    parser.add_argument("journal", type=Path)
    parser.add_argument("--page", type=Path, default=Path("demo/Atelier.html"))
    parser.add_argument("--strict", action="store_true", help="Exiger chaque résultat de référence.")
    parser.add_argument("--travailleurs", type=int, choices=range(1, 5), default=4,
                        help="Nombre maximal de processus Lean simultanés.")
    profil = parser.add_mutually_exclusive_group()
    profil.add_argument("--scolaire", action="store_true",
                        help="Autoriser les conventions scolaires, consignées dans le journal.")
    profil.add_argument("--propositions", action="store_true",
                        help="Essayer le proposeur externe après un refus du lecteur autonome.")
    profil.add_argument("--examen", action="store_true",
                        help="Activer les conventions et la seconde branche des calculs contestés.")
    parser.add_argument("--km-tour", help="Distance d’un tour en kilomètres, fournie séparément.")
    parser.add_argument("--salaire-horaire", help="Rémunération horaire en dollars, fournie séparément.")
    opts = parser.parse_args()
    complements = {"km_tour": opts.km_tour, "salaire_horaire": opts.salaire_horaire}
    for texte in complements.values():
        if texte is not None and (not opts.examen or not re.fullmatch(r"[0-9]{1,6}(?:[.][0-9]{1,2})?", texte)
                                  or Fraction(texte) <= 0):
            parser.error("Réserver les données positives à deux décimales au mode --examen.")
    cas = [json.loads(l) for l in opts.corpus.read_text(encoding="utf-8").splitlines()]
    if not cas or len({x["id"] for x in cas}) != len(cas):
        parser.error("Corpus vide ou identifiants dupliqués.")
    if opts.corpus.resolve() == opts.journal.resolve() or opts.page.resolve() == opts.journal.resolve():
        parser.error("Le journal doit être distinct des entrées.")
    bilan = Counter()
    origines = Counter()
    conventions = Counter()
    groupes = {k: Counter() for k in INDICES}
    annotations = Counter()
    with (sync_playwright() as moteur, opts.journal.open("w", encoding="utf-8") as journal,
          ThreadPoolExecutor(max_workers=opts.travailleurs) as pool):
        # Retirer physiquement les exercices annotés du document avant son chargement.
        contenu = opts.page.read_text(encoding="utf-8")
        contenu = re.sub(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";', contenu)
        if "const exercicesGzip=" in contenu and 'const exercicesGzip="";' not in contenu:
            raise RuntimeError("Impossible de retirer le cahier.")
        # Isoler les lots pour libérer les ressources du navigateur et les choix de session.
        for i in range(0, len(cas), 128):
            navigateur = moteur.chromium.launch(executable_path=os.getenv("CHROMIUM"))
            page = navigateur.new_page()
            page.route(re.compile("^https?://"), lambda route: route.abort())
            page.goto("about:blank#libre")
            page.set_content(contenu)
            page.evaluate("""() => {
                if (typeof proposerCahier === "function") proposerCahier = async () => {};
            }""")
            if opts.examen:
                page.check("#examen")
            if opts.scolaire or opts.examen:
                page.check("#scolaire")
            for r in evaluer(page, cas[i:i + 128], pool, opts.propositions,
                             complements if opts.examen else None):
                if r.get("origine") == "scolaire":
                    if not (opts.scolaire or opts.examen):
                        raise ValueError("Convention inattendue en mode strict.")
                    conventions[r["statut"]] += 1
                origines[r.get("origine", "ordinaire")] += 1
                journal.write(json.dumps(r) + "\n")
                bilan[r["statut"]] += 1
                if r["annotations"] is not None and r["annotations"] >= 4:
                    annotations[r["statut"]] += 1
                for cle in r["indices"]:
                    groupes[cle][r["statut"]] += 1
            journal.flush()
            navigateur.close()
    print(len(cas), "questions", dict(bilan))
    if opts.examen:
        print("Origines du rejeu conditionnel", dict(origines))
    if opts.scolaire:
        print("Dont conventions scolaires", dict(conventions))
    for nom, groupe in groupes.items():
        print(nom, sum(groupe.values()), dict(groupe))
    if annotations:
        print("Au moins quatre calculs annotés", sum(annotations.values()), dict(annotations))
    if opts.strict and bilan["exact"] != len(cas):
        raise SystemExit("Examiner les écarts dans " + str(opts.journal))


if __name__ == "__main__":
    main()

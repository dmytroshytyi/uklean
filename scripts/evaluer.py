# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les questions dans la page autonome. Vérifier les réponses avec Lean."""
import argparse
from fractions import Fraction
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess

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


def executer_lean(code):
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1024", "-T2000000", "-DwarningAsError=true"],
                       input=code, text=True, capture_output=True, timeout=60)
    if p.returncode or not re.fullmatch(r"-?\d+(?:/[1-9]\d*)?\n?", p.stdout):
        raise RuntimeError("Module sans résultat unique. " + (p.stdout + p.stderr)[:200])
    valeur = Fraction(p.stdout.strip())
    return int(valeur) if valeur.denominator == 1 else str(valeur)


def evaluer(page, cas):
    # Le navigateur ne reçoit ni les solutions ni les identifiants.
    # Une restitution de texte et un refus ne sont pas des réponses numériques.
    reponses = page.evaluate("""async questions => {
      const lot = [];
      for (const texte of questions) {
        const champ = document.getElementById("uk");
        champ.value = texte;
        champ.dispatchEvent(new Event("input"));
        await compiler();
        const code = document.getElementById("code").textContent;
        const nature = !code ? "refus" : code.includes("namespace Texte") ? "texte" : "calcul";
        lot.push({nature, code: nature === "calcul" ? code : ""});
      }
      return lot;
    }""", [x["question"] for x in cas])
    for entree, sortie in zip(cas, reponses, strict=True):
        valeur = None
        nature = sortie["nature"]
        if nature == "calcul":
            valeur = executer_lean(sortie["code"])
            nature = "exact" if valeur == entree["answer"] else "erreur"
        commande = next((l for l in sortie["code"].splitlines() if l.startswith("#eval ")), None)
        yield dict(id=entree["id"], statut=nature, obtenu=valeur, attendu=entree["answer"],
                   commande=commande, indices=indices(entree["question"]),
                   annotations=entree.get("annotations"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("corpus", type=Path)
    parser.add_argument("journal", type=Path)
    parser.add_argument("--page", type=Path, default=Path("demo/Atelier.html"))
    opts = parser.parse_args()
    cas = [json.loads(l) for l in opts.corpus.read_text(encoding="utf-8").splitlines()]
    if not cas or len({x["id"] for x in cas}) != len(cas):
        parser.error("Corpus vide ou identifiants dupliqués.")
    if opts.corpus.resolve() == opts.journal.resolve() or opts.page.resolve() == opts.journal.resolve():
        parser.error("Le journal doit être distinct des entrées.")
    bilan = Counter()
    groupes = {k: Counter() for k in INDICES}
    annotations = Counter()
    with sync_playwright() as moteur, opts.journal.open("w", encoding="utf-8") as journal:
        navigateur = moteur.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        # Retirer physiquement les exercices annotés du document avant son chargement.
        contenu = opts.page.read_text(encoding="utf-8")
        contenu = re.sub(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";', contenu)
        if "const exercicesGzip=" in contenu and 'const exercicesGzip="";' not in contenu:
            raise RuntimeError("Impossible de retirer le cahier.")
        page.goto("about:blank#libre")
        page.set_content(contenu)
        page.evaluate("""() => {
            if (typeof proposerCahier === "function") proposerCahier = async () => {};
        }""")
        for i in range(0, len(cas), 50):
            for r in evaluer(page, cas[i:i + 50]):
                journal.write(json.dumps(r) + "\n")
                bilan[r["statut"]] += 1
                if r["annotations"] is not None and r["annotations"] >= 4:
                    annotations[r["statut"]] += 1
                for cle in r["indices"]:
                    groupes[cle][r["statut"]] += 1
            journal.flush()
        navigateur.close()
    print(len(cas), "questions", dict(bilan))
    for nom, groupe in groupes.items():
        print(nom, sum(groupe.values()), dict(groupe))
    if annotations:
        print("Au moins quatre calculs annotés", sum(annotations.values()), dict(annotations))


if __name__ == "__main__":
    main()

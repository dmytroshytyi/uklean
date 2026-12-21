# Author : Dmytro Shytyi , date 21:12:2026
"""Exécuter les exercices annotés et comparer séparément leurs résultats."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import json
import os
from pathlib import Path
import re
import subprocess

from cahier import charger

DOSSIER = Path("build/exercices")
JOURNAL = DOSSIER / "resultats.jsonl"


def modules():
    from playwright.sync_api import sync_playwright
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        page.goto(Path("demo/Atelier.html").resolve().as_uri() + "#cahier/1")
        page.locator("#lancer:enabled").wait_for()
        codes = []
        for debut in range(1, 1320, 40):
            codes.extend(page.evaluate("""async debut => {
              const lot = [];
              for (let i=debut; i<debut+40 && i<=1319; ++i) {
                await ouvrirExercice(i);
                if (el("lancer").disabled || !source) throw Error(i+" "+el("etat").textContent);
                lot.push([el("uk").value, el("equation").value, source]);
              }
              return lot;
            }""", debut))
        # Une question collée doit proposer son propre exercice sans le sélectionner.
        page.select_option("#exemple", "libre")
        page.evaluate("""async questions => {
          for (const [i, texte] of questions.entries()) {
            el("uk").value = texte;
            await proposerCahier();
            if (correspondance !== i+1 || el("feuilleter").hidden || exercice)
              throw Error("Renvoi incorrect pour la question " + (i+1));
          }
        }""", [texte for texte, _, _ in codes])
        navigateur.close()
    return codes


def verifier_lot(lot):
    # Mutualiser uniquement l'import de Std. Chaque exercice garde son espace
    # de noms, ses preuves et son évaluation. Conserver les modules individuels.
    texte = "import Std\n"
    for i, code in lot:
        entete, marque, corps = code.partition("import Std\n")
        if not marque or not entete.startswith("-- Author") or "theorem resultat" not in corps:
            raise ValueError(f"Source incomplète à l’exercice {i}.")
        texte += f"namespace Cas{i}\n{corps}\nend Cas{i}\n"
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1024", "-T2000000", "-DwarningAsError=true"],
                       input=texte, text=True, capture_output=True, timeout=120)
    valeurs = p.stdout.splitlines()
    if p.returncode or len(valeurs) != len(lot):
        raise RuntimeError(f"Lot à partir de {lot[0][0]}. " + (p.stdout + p.stderr)[:600])
    return [dict(id=i, valeur=str(Fraction(v))) for (i, _), v in zip(lot, valeurs, strict=True)]


def executer():
    DOSSIER.mkdir(parents=True, exist_ok=True)
    JOURNAL.unlink(missing_ok=True)
    liste = []
    for ligne, (texte, formule, code) in zip(charger(), modules(), strict=True):
        i = int(ligne[0])
        if [texte, formule] != ligne[1:3]:
            raise ValueError(f"Exercice affiché différent de la source à la ligne {i}.")
        (DOSSIER / f"Exercice{i}.lean").write_text(code, encoding="utf-8")
        liste.append((i, code))
    lots = [liste[i:i+32] for i in range(0, len(liste), 32)]
    with ThreadPoolExecutor(max_workers=3) as pool:
        resultats = [r for reponses in pool.map(verifier_lot, lots) for r in reponses]
    JOURNAL.write_text("".join(json.dumps(r)+"\n" for r in resultats), encoding="utf-8")
    print(len(resultats), "formules du cahier vérifiées et exécutées par Lean.")


def comparer():
    temoins = Path("build/corpus-uk/gsm8k.jsonl")
    references = (json.loads(l) for l in temoins.read_text(encoding="utf-8").splitlines())
    sorties = (json.loads(l) for l in JOURNAL.read_text(encoding="utf-8").splitlines())
    ecarts, differences = [], []
    for ligne, r, s in zip(charger(), references, sorties, strict=True):
        i = int(ligne[0])
        if r["id"] != i or s["id"] != i or r["question"] != ligne[1]:
            raise ValueError(f"Énoncé différent à la ligne {i}.")
        ecart = Fraction(s["valeur"]) != r["answer"]
        if ecart:
            print(i, "calcul", s["valeur"], "référence", r["answer"])
            ecarts.append(i)
        if ecart != (ligne[-1] == "écart"):
            differences.append(i)
    print(1319-len(ecarts), "concordances et", len(ecarts), "écarts sur 1 319 exercices annotés.")
    if differences:
        raise ValueError(f"Écarts à réexaminer aux lignes {differences}.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--comparer", action="store_true", help="Comparer le dernier journal.")
    if parser.parse_args().comparer:
        comparer()
    else:
        executer()

# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les choix documentés dans la page sans consulter de formule."""
import argparse
from collections import Counter
from fractions import Fraction
import json
import os
from pathlib import Path
import re
import sys

from playwright.sync_api import sync_playwright

sys.path.insert(0, "scripts")
from resoudre import verifier


def decisions():
    choix = {}
    for ligne in Path("tests/choix.tsv").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, mode, description = ligne.split("\t")
        assert int(numero) not in choix and description
        assert mode in {"?semaines 4", "?semaines 5", "?base oui", "?base non",
                        "?lecture oui", "?lecture non", "?condition oui"}
        choix[int(numero)] = mode
    return choix


def produire(questions, choix):
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        contenu = Path("demo/Atelier.html").read_text(encoding="utf-8")
        page.goto("about:blank#libre")
        page.set_content(re.sub(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";', contenu))
        for numero, mode in choix.items():
            page.fill("#uk", questions[numero])
            page.evaluate("compiler()")
            assert page.is_visible("#initiale") and not page.inner_text("#code"), numero

            def cliquer(bouton):
                page.click("#" + bouton)
                page.wait_for_function("!document.getElementById('compiler').disabled")

            if mode == "?condition oui":
                cliquer("solde")
                assert not page.inner_text("#code"), numero
            cliquer("initiale" if mode.endswith(("oui", "4")) else "solde")
            assert page.evaluate("relationLue") == mode, numero
            code = page.inner_text("#code")
            assert "theorem lecture" in code and "def solution" in code, numero
            yield numero, mode, code
        navigateur.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("journal", type=Path, help="Mesure avec le proposeur, sans clic.")
    args = parser.parse_args()
    corpus = Path("build/corpus-uk/gsm8k.jsonl")
    questions = {x["id"]: x["question"] for x in map(json.loads, corpus.read_text(encoding="utf-8").splitlines())}
    choix = decisions()
    assert len(questions) == 1319 and len(choix) == 26
    modules = list(produire(questions, choix))
    validations = {v["id"]: v for v in verifier(modules)}
    assert validations.keys() == choix.keys()

    # Les références ne servent qu'à comparer les résultats déjà produits.
    references = map(json.loads, corpus.read_text(encoding="utf-8").splitlines())
    mesures = map(json.loads, args.journal.read_text(encoding="utf-8").splitlines())
    reserves = {int(l.split("\t")[0]) for l in Path("exemples/lectures.tsv")
                .read_text(encoding="utf-8").splitlines() if not l.startswith("#")}
    restants = set()
    bilan = Counter()
    for i, (q, m) in enumerate(zip(references, mesures, strict=True), 1):
        assert q["id"] == m["id"] == i and q["answer"] == m["attendu"], i
        if i in choix:
            assert m["statut"] == "refus" and i not in reserves, i
            assert Fraction(validations[i]["valeur"]) == q["answer"], i
            bilan["confirmation" if choix[i] == "?condition oui" else "choix"] += 1
        elif m["statut"] == "exact":
            assert m["obtenu"] == q["answer"], i
            bilan[m.get("origine", "autonome")] += 1
        else:
            restants.add(i)
    assert restants == reserves, restants ^ reserves
    print(dict(bilan), "total", sum(bilan.values()), "relectures séparées", len(restants))


if __name__ == "__main__":
    main()

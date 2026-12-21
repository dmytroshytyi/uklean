# Author : Dmytro Shytyi , date 21:12:2026
"""Comparer les lectures, vérifier les modules et distinguer l'origine de chaque calcul."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import json
import os
from pathlib import Path
import re
import subprocess

from cahier import charger, lectures


def produire(questions, notes, *, reserves_seules=False):
    from playwright.sync_api import sync_playwright
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        page.goto(Path("demo/Atelier.html").resolve().as_uri() + "#libre")
        # Le banc de mesure autorise ici un recours explicite aux annotations.
        lignes = charger()
        for i, texte in enumerate(questions, 1):
            note = notes.get(str(i))
            if reserves_seules and not note:
                continue
            ligne = lignes[i-1]
            code = None
            if not note:
                code = page.evaluate("""async texte => {
                  el("uk").value = texte;
                  actualiser();
                  await compiler();
                  return !integrale && source ? source : null;
                }""", texte)
            if code:
                yield i, "règles", code
            else:
                formule = note[5] if note and note[5] != "-" else ligne[2]
                yield i, "cahier", page.evaluate("s => compilerRecit(s,false,5)", formule+"\n"+texte)
            if note:
                formule = note[4] if note[4] != "-" else ligne[2]
                ajout = "" if ligne[5] == "-" else "\n" + ligne[5]
                yield i, "corrigé", page.evaluate("s => compilerRecit(s,false,5)", formule+"\n"+texte+ajout)
        navigateur.close()


def verifier(lot):
    # L'import est mutualisé. Chaque module a son propre espace de noms.
    texte = "import Std\n"
    for j, (i, origine, code) in enumerate(lot):
        if not code.startswith("-- Author") or "theorem " not in code or "#eval " not in code:
            raise ValueError(f"Module incomplet pour {i}, origine {origine}.")
        texte += f"namespace Cas{j}\n" + code.replace("import Std\n", "") + f"\nend Cas{j}\n"
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1024", "-T2000000", "-DwarningAsError=true"],
                       input=texte, text=True, capture_output=True, timeout=120)
    if p.returncode:
        raise RuntimeError(f"Lot {lot[0][0]}. " + (p.stdout + p.stderr)[:600])
    valeurs = iter(p.stdout.splitlines())
    for i, origine, code in lot:
        x = next(valeurs)
        if "namespace Variable\n" in code:
            y = next(valeurs)
            if Fraction(x) == Fraction(y):
                raise ValueError(f"Témoins identiques pour {i}.")
            statut, valeur = "variable", [x, y]
        elif x == "false" and "theorem controle" in code:
            statut, valeur = "incompatible", None
        elif re.fullmatch(r"-?\d+(?:/[1-9]\d*)?", x):
            statut, valeur = "nombre", str(Fraction(x))
        else:
            raise ValueError(f"Sortie inattendue pour {i}.")
        yield dict(id=i, origine=origine, statut=statut, valeur=valeur)
    if next(valeurs, None) is not None:
        raise ValueError("Sortie supplémentaire dans le lot.")


def couverture(references, notes, resultats, *, reserves_seules=False):
    """Vérifier une lecture principale par énoncé et les relectures annoncées."""
    flux = iter(resultats)
    for i, reference in enumerate(references, 1):
        note = notes.get(str(i))
        if reserves_seules and not note:
            continue
        lecture = next(flux, None)
        if reference["id"] != i or not lecture or lecture["id"] != i:
            raise ValueError(f"Vérifier la présence et l’ordre de la question {i}.")
        origines = {"cahier"} if note else {"règles", "cahier"}
        if lecture["origine"] not in origines:
            raise ValueError(f"Origine de la lecture incorrecte pour {i}.")
        statut = "nombre"
        if note and note[5].startswith("?"):
            statut = "variable" if note[5].startswith("?libre ") else "incompatible"
        if lecture["statut"] != statut:
            raise ValueError(f"Diagnostic à réexaminer pour {i}.")

        # La liste des relectures est fixée avant tout accès à la réponse.
        # Conserver le diagnostic initial même si le corrigé fournit un nombre.
        rapprochement = lecture
        if note:
            rapprochement = next(flux, None)
            if (not rapprochement or rapprochement["id"] != i
                    or rapprochement["origine"] != "corrigé" or rapprochement["statut"] != "nombre"):
                raise ValueError(f"Lecture du corrigé manquante ou déplacée pour {i}.")
        if Fraction(rapprochement["valeur"]) != reference["answer"]:
            raise ValueError(f"Réponse à réexaminer pour {i}.")
        yield dict(id=i, lecture=lecture, rapprochement=rapprochement["origine"],
                   valeur_rapprochee=rapprochement["valeur"])
    if next(flux, None) is not None:
        raise ValueError("Lecture supplémentaire en fin de journal.")


def main():
    notes = lectures()
    questions = [l[1] for l in charger()]
    modules = list(produire(questions, notes))
    lots = [modules[i:i+32] for i in range(0, len(modules), 32)]
    with ThreadPoolExecutor(max_workers=3) as pool:
        resultats = [r for groupe in pool.map(lambda lot: list(verifier(lot)), lots) for r in groupe]

    # Les réponses de référence n'entrent jamais dans la page.
    source = Path("build/corpus-uk/gsm8k.jsonl")
    references = [json.loads(l) for l in source.read_text(encoding="utf-8").splitlines()]
    if [r["question"] for r in references] != questions:
        raise ValueError("Ordre des énoncés différent de celui du jeu de données.")
    lignes = list(couverture(references, notes, resultats))
    bilan = Counter((r["origine"], r["statut"]) for r in resultats)
    origines = Counter(l["rapprochement"] for l in lignes)
    rapport = source.with_name("couverture.jsonl")
    rapport.write_text("".join(json.dumps(l, ensure_ascii=False)+"\n" for l in lignes), encoding="utf-8")
    journal = source.with_name("resolution.jsonl")
    journal.write_text("".join(json.dumps(r, ensure_ascii=False)+"\n" for r in resultats), encoding="utf-8")
    print(len(questions), "questions contrôlées et", len(notes), "lectures séparées du corrigé.")
    for (origine, statut), n in sorted(bilan.items()):
        print(origine, statut, n)
    print(len(lignes), "références rapprochées, dont", origines["règles"], "par les règles,",
          origines["cahier"], "avec le cahier et", origines["corrigé"], "par relecture du corrigé.")


if __name__ == "__main__":
    main()

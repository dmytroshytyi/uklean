# Author : Dmytro Shytyi , date 21:12:2026
"""Coller les énoncés, vérifier les modules et distinguer l'origine de chaque calcul."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import json
import os
from pathlib import Path
import re
import subprocess

from playwright.sync_api import sync_playwright

from cahier import charger, lectures


def produire(questions, notes):
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        page.goto(Path("demo/Atelier.html").resolve().as_uri() + "#libre")
        for debut in range(0, len(questions), 40):
            # Seule la chaîne source est fournie au champ libre.
            groupes = page.evaluate("""async questions => {
              const lot = [];
              for (const texte of questions) {
                el("uk").value = texte;
                el("uk").dispatchEvent(new Event("input"));
                await compiler();
                if (exercice || !source || integrale || el("lancer").disabled)
                  throw Error(texte.slice(0, 60) + " " + el("etat").textContent);
                if (recours && el("origine").hidden) throw Error("Source non signalée");
                lot.push([recours?.numero || 0, source]);
              }
              return lot;
            }""", questions[debut:debut + 40])
            for i, (renvoi, code) in enumerate(groupes, debut + 1):
                if renvoi and renvoi != i:
                    raise ValueError(f"Renvoi vers le mauvais exercice pour {i}.")
                yield i, "cahier" if renvoi else "règles", code

        # La lecture du corrigé doit être un choix explicite, reproductible à part.
        page.select_option("#exemple", "cahier")
        for cle, note in notes.items():
            i = int(cle)
            code = page.evaluate("""async i => {
              await ouvrirExercice(i);
              if (!el("comparer").hidden) {
                el("comparer").click();
                return null;
              }
              return source;
            }""", i)
            if code is None:
                page.wait_for_function("() => varianteCorrige && !el('lancer').disabled")
                code = page.text_content("#code")
            elif note[4] != "-":
                raise ValueError(f"Seconde lecture manquante pour {i}.")
            yield i, "corrigé", code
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
    bilan = Counter()
    for r in resultats:
        i = r["id"]
        attendu = references[i-1]["answer"]
        note = notes.get(str(i))
        if r["origine"] == "corrigé":
            if r["statut"] != "nombre" or Fraction(r["valeur"]) != attendu:
                raise ValueError(f"Reconstitution du corrigé incorrecte pour {i}.")
        elif r["statut"] == "nombre":
            if not note and Fraction(r["valeur"]) != attendu:
                raise ValueError(f"Réponse à réexaminer pour {i}.")
            if note and note[5].startswith("?"):
                raise ValueError(f"Nombre présenté sans réserve pour {i}.")
        elif not note or not note[5].startswith("?"):
            raise ValueError(f"Résultat non numérique inattendu pour {i}.")
        bilan[r["origine"], r["statut"]] += 1
    journal = source.with_name("resolution.jsonl")
    journal.write_text("".join(json.dumps(r, ensure_ascii=False)+"\n" for r in resultats), encoding="utf-8")
    print(len(questions), "questions collées et", len(notes), "lectures séparées du corrigé.")
    for (origine, statut), n in sorted(bilan.items()):
        print(origine, statut, n)


if __name__ == "__main__":
    main()

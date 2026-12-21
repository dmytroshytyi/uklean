# Author : Dmytro Shytyi , date 21:12:2026
"""Permuter les rôles et les négations sans consulter le corpus de référence."""
from concurrent.futures import ThreadPoolExecutor
from itertools import permutations, product
import os
from pathlib import Path
from playwright.sync_api import sync_playwright
import subprocess

RACINE = Path(__file__).resolve().parents[1]
PORTEES = ("depart", "arrivee", "total")


def deplacements():
    for initial, nombre, stock, sujet, action, origine, but, objet, ici, la in [
        (1, 1, "", "синиця", "перелетіла", "з гілки", "на дах", "синиць", "на гілці", "на даху"),
        (1, 1, "", "учень", "перейшов", "зі школи", "до будинку", "учнів", "у школі", "у будинку"),
        (1, 1, "", "кіт", "стрибнув", "з даху будинку", "на підлогу", "котів", "на даху", "на підлозі"),
        (11, 4, "На дереві сиділо 11 птахів. ", "4 птахи", "перелетіли", "з дерева", "на дах", "птахів", "на дереві", "на даху"),
    ]:
        valeurs = dict(zip(PORTEES, (initial - nombre, nombre, initial)))
        for ordre in permutations((sujet, action, origine, but)):
            fait = stock + " ".join(ordre).capitalize()
            # Sans lieu, les trois portées doivent rester visibles.
            for lieu, cible in zip((ici, la, "загалом", ""), (*PORTEES, "indéterminé")):
                question = f"Скільки {objet} залишилося {lieu}".strip()
                projections = PORTEES if not lieu else (cible,)
                attendu = ",".join(f"{k}={valeurs[k]}" for k in projections)
                yield "trajet-" + cible, attendu, f"{fait}. {question}?"


def declarations():
    for sujet, verbe, complement in [
        ("соловей", "співає", "у садку"),
        ("бджола", "дзижчить", "у гнізді"),
        ("швачка", "підшиває", "сукню"),
        ("учень", "накреслює", "лінію"),
    ]:
        positif = f"{sujet.capitalize()} {verbe} {complement}."
        negatif = f"{sujet.capitalize()} не {verbe} {complement}."
        yield "description", "description", positif
        for i, j in product(range(2), repeat=2):
            action = ("не " if j else "") + verbe
            for ordre in permutations((sujet, action, complement)):
                question = "Чи " + " ".join(ordre) + "?"
                yield f"polarité-{i}{j}", "affirmé" if i == j else "nié", (positif, negatif)[i] + " " + question
                if i == 0:
                    yield "conflit", "conflit", f"{negatif} {positif} {question}"
        yield "autre-sujet", "ouvert", f"{positif} Чи {verbe} лелека {complement}?"
        # La répétition exacte d'un mot inventé ne lui donne aucun rôle certain.
        yield "hors-lexique", "ouvert", f"Сяйвоплинчик {verbe}. Чи {verbe} сяйвоплинчик?"
        yield "verbe-inconnu", "ouvert", f"{sujet.capitalize()} зіркопурхає. Чи зіркопурхає {sujet}?"


def verifier(lot):
    # Chaque module possède son espace de noms. Un seul import suffit par lot.
    texte = "import Std\n"
    attendu = []
    for j, (famille, cible, saisie, code) in enumerate(lot):
        if famille.startswith("trajet-"):
            assert "namespace Trajet" in code, saisie
            attendu.extend(v.split("=")[1] for v in cible.split(","))
        else:
            assert "namespace Discours" in code, saisie
            attendu.append(cible)
        texte += f"namespace Cas{j}\n" + code.replace("import Std\n", "") + f"\nend Cas{j}\n"
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1400", "-T2000000", "-DwarningAsError=true"],
                       input=texte, text=True, capture_output=True, timeout=180)
    if p.returncode:
        raise RuntimeError((p.stdout + p.stderr)[:600])
    if p.stdout.splitlines() != attendu:
        raise ValueError((lot[0][2], attendu, p.stdout))
    return len(lot)


def produire():
    cas = list(deplacements()) + list(declarations())
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page(viewport={"width": 360, "height": 810})
        page.goto((RACINE / "demo/Atelier.html").as_uri() + "#libre")
        page.evaluate("el('avecCahier').checked=false")
        for i in range(0, len(cas), 40):
            lot = cas[i:i + 40]
            sources = page.evaluate("""async saisies => {
              const modules = [];
              for (const saisie of saisies) {
                el("uk").value = saisie;
                el("uk").dispatchEvent(new Event("input"));
                await compiler();
                modules.push(source);
              }
              return modules;
            }""", [t for _, _, t in lot])
            for entree, code in zip(lot, sources, strict=True):
                yield (*entree, code)
        navigateur.close()


if __name__ == "__main__":
    modules = list(produire())
    with ThreadPoolExecutor(3) as pool:
        nombre = sum(pool.map(verifier, [modules[i:i+12] for i in range(0, len(modules), 12)]))
    print(nombre, "lectures vérifiées dans Lean.")

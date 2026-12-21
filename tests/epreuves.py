# Author : Dmytro Shytyi , date 21:12:2026
"""Comparer les réponses logiques de plusieurs pages locales, sans réseau ni cahier.

python3 tests/epreuves.py demo/Atelier.html
python3 tests/epreuves.py --dossier build --jeu 53 --lean build/pr53.html
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess

from playwright.sync_api import sync_playwright

DECISIONS = ("affirmé", "nié")
STATUTS = (*DECISIONS, "conflit", "ouvert")


def lire(fichier):
    lignes = fichier.read_text(encoding="utf-8").splitlines()
    if not lignes or not lignes[0].startswith("# Author : "):
        raise ValueError(f"{fichier} sans en-tête")
    cas = []
    for numero, ligne in enumerate(lignes[1:], 2):
        champs = ligne.split("\t")
        if len(champs) != 3 or not all(champs) or champs[1] not in STATUTS:
            raise ValueError(f"{fichier}, ligne {numero} invalide")
        cas.append(champs)
    if not cas:
        raise ValueError(f"{fichier} vide")
    return cas


def produire(navigateur, fichier, textes):
    # Retirer les données du cahier en mémoire, sans modifier la page sur disque.
    html, n = re.subn(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";',
                      fichier.read_text(encoding="utf-8"))
    if n > 1 or (not n and "const exercicesGzip" in html):
        raise ValueError(f"{fichier}, cahier impossible à désactiver")
    page = navigateur.new_page(offline=True, service_workers="block")
    page.goto("about:blank#libre")
    page.set_content(html)
    # Seuls les textes sont transmis au navigateur.
    resultats = page.evaluate(r"""async textes => {
        if (el("avecCahier")) el("avecCahier").checked = false;
        const sorties = [];
        for (const texte of textes) {
            el("uk").value = texte;
            el("uk").dispatchEvent(new Event("input"));
            clearTimeout(minuterie);
            await compiler();
            if (el("avecCahier")?.checked || (typeof exercicesGzip !== "undefined" && exercicesGzip)) throw Error("Cahier actif");
            const code = el("code").textContent;
            const statut = code.match(/^-- Statut proposé (.+)$/m)?.[1];
            if (!code.includes("namespace Discours") || !statut) {
                sorties.push([code ? "autre" : "refus", ""]);
                continue;
            }
            if (!statut.includes(" / ") &&
                (el("formule").hidden || el("formule").textContent !== m.etatsLogiques[statut]))
                throw Error("Le résultat affiché diffère du statut proposé");
            sorties.push([statut, code]);
        }
        return sorties;
    }""", textes)
    page.close()
    return resultats


def verifier(lot):
    # Lean doit retrouver les statuts affichés, même si la lecture du texte est erronée.
    source = "import Std\n"
    for i, (_, code) in enumerate(lot):
        source += f"namespace Cas{i}\n" + code.replace("import Std\n", "") + f"\nend Cas{i}\n"
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1400", "-T2000000", "-DwarningAsError=true"],
                       input=source, text=True, capture_output=True, timeout=180)
    if p.returncode:
        raise RuntimeError((p.stdout + p.stderr)[:600])
    if p.stdout.splitlines() != [statut for statut, _ in lot]:
        raise ValueError("Les statuts calculés par Lean diffèrent de ceux de la page")
    return len(lot)


def bilan(cas, sorties):
    groupes = {}
    total = []
    for (categorie, attendu, _), (obtenu, _) in zip(cas, sorties, strict=True):
        groupes.setdefault(categorie, []).append((attendu, obtenu))
        total.append((attendu, obtenu))
    print("catégorie\tn\texacts\terreurs\toui/non justes\tfaux oui\tfaux non\tindéterminés\tdont erronés\tfaux conflits\thors logique")
    for nom, paires in [*sorted(groupes.items()), ("Total", total)]:
        exacts = sum(a == b for a, b in paires)
        print(nom, len(paires), exacts, len(paires) - exacts,
              sum(a == b and b in DECISIONS for a, b in paires),
              *(sum(a != b and b == s for a, b in paires) for s in DECISIONS),
              sum(b == "ouvert" for _, b in paires),
              sum(a != b and b == "ouvert" for a, b in paires),
              sum(a != b and b == "conflit" for a, b in paires),
              sum(b not in STATUTS for _, b in paires), sep="\t")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pages", nargs="+", type=Path)
    parser.add_argument("--dossier", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--jeu", choices=("53", "54", "55"), help="Limiter la mesure à un jeu")
    parser.add_argument("--lean", action="store_true", help="Exécuter les modules logiques")
    args = parser.parse_args()
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        for jeu in ([args.jeu] if args.jeu else ["53", "54", "55"]):
            fichier = args.dossier / f"epreuve{jeu}.tsv"
            cas = lire(fichier)
            for page in args.pages:
                print(f"{page} / {fichier.name}")
                sorties = produire(navigateur, page, [texte for _, _, texte in cas])
                bilan(cas, sorties)
                if args.lean:
                    modules = [ligne for ligne in sorties if ligne[1]]
                    lots = [modules[i:i+12] for i in range(0, len(modules), 12)]
                    with ThreadPoolExecutor(2) as pool:
                        print(sum(pool.map(verifier, lots)), "statuts vérifiés par Lean sur", len(cas))
        navigateur.close()


if __name__ == "__main__":
    main()

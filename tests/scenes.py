# Author : Dmytro Shytyi , date 21:12:2026
"""Mesurer les réponses aux scènes quantitatives, hors ligne et sans cahier.

python3 tests/scenes.py demo/Atelier.html
python3 tests/scenes.py --dossier tests --lean build/ancienne.html demo/Atelier.html

Les anciennes pages sans annotation numérique nécessitent aussi Lean.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import os
from pathlib import Path
import re
import subprocess

from playwright.sync_api import sync_playwright

NOMBRE = r"-?\d+(?:\s*/\s*\d+)?"
ANNONCE = re.compile(rf"^-- Résultat ({NOMBRE})$", re.M)


def nombre(texte):
    return Fraction(texte.replace(" ", ""))


def lire(fichier):
    lignes = fichier.read_text(encoding="utf-8").splitlines()
    if not lignes or not lignes[0].startswith("# Author : "):
        raise ValueError(f"{fichier} sans en-tête")
    cas = []
    for numero, ligne in enumerate(lignes[1:], 2):
        champs = ligne.split("\t")
        if len(champs) != 3 or not all(champs):
            raise ValueError(f"{fichier}, ligne {numero} invalide")
        famille, attendu, texte = champs
        cas.append((famille, "?" if attendu == "?" else nombre(attendu), texte))
    if not cas:
        raise ValueError(f"{fichier} vide")
    return cas


def produire(navigateur, fichier, textes):
    html, n = re.subn(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";',
                      fichier.read_text(encoding="utf-8"))
    if n > 1 or (not n and "const exercicesGzip" in html):
        raise ValueError(f"{fichier}, cahier impossible à désactiver")
    page = navigateur.new_page(offline=True, service_workers="block")
    requetes = []
    page.on("request", lambda r: requetes.append(r.url) if r.url.startswith(("http:", "https:")) else None)
    page.goto("about:blank#libre")
    page.set_content(html)
    # Ni les résultats attendus ni les catégories ne sont fournis à la page.
    sorties = page.evaluate("""async textes => {
        if (el("avecCahier")) el("avecCahier").checked = false;
        const sorties = [];
        for (const texte of textes) {
            el("uk").value = texte;
            el("uk").dispatchEvent(new Event("input"));
            clearTimeout(minuterie);
            await compiler();
            if (el("avecCahier")?.checked || (typeof exercicesGzip !== "undefined" && exercicesGzip) || (el("exemple") && el("exemple").value !== "libre"))
                throw Error("Le champ libre sans cahier est requis");
            sorties.push([el("code").textContent, el("formule").hidden ? "" : el("formule").textContent]);
        }
        return sorties;
    }""", textes)
    page.close()
    if requetes:
        raise RuntimeError(f"{len(requetes)} requêtes réseau inattendues")
    return sorties


def verifier(lot):
    # Chaque module a son propre espace de noms et peut produire plusieurs lignes.
    source = "import Std\n"
    for i, code in lot:
        source += f"namespace Cas{i}\n" + code.replace("import Std\n", "")
        source += f'\nend Cas{i}\n#eval IO.println "fin{i}"\n'
    p = subprocess.run(["lean", "--stdin", "-j1", "-M1400", "-T2000000", "-DwarningAsError=true"],
                       input=source, text=True, capture_output=True, timeout=180)
    if p.returncode:
        # Isoler la ligne fautive pour que les autres restent mesurables.
        if len(lot) > 1:
            return {i: verifier([(i, code)])[i] for i, code in lot}
        return {lot[0][0]: "erreur Lean " + (p.stdout + p.stderr).splitlines()[0]}
    sorties = {}
    reste = p.stdout
    for i, _ in lot:
        valeur, fin, reste = reste.partition(f"fin{i}\n")
        if not fin:
            raise ValueError(f"Sortie Lean incomplète à la ligne {i}")
        sorties[i] = valeur.strip()
    return sorties


def executer(sorties, complet):
    modules = [(i, code) for i, (code, _) in enumerate(sorties, 2)
               if code and (complet or not ANNONCE.search(code))]
    lots = [modules[i:i+10] for i in range(0, len(modules), 10)]
    with ThreadPoolExecutor(2) as pool:
        return {i: valeur for lot in pool.map(verifier, lots) for i, valeur in lot.items()}


def reponse(code, formule, sortie):
    if not code:
        return "?"
    if sortie and sortie.startswith("erreur Lean"):
        return sortie
    if "def nombreMots :" in code:
        return "décompte de mots"
    if sortie == "ouvert" and "-- Statut proposé ouvert" in code:
        return "?"
    if re.search(r"^theorem (nonUnicite|deuxPossibilites|ambiguite)\b", code, re.M):
        temoins = (sortie or "").splitlines()
        if len(temoins) == 2 and all(re.fullmatch(NOMBRE, x) for x in temoins):
            if nombre(temoins[0]) != nombre(temoins[1]):
                return "?"
        return "témoins non vérifiés"
    annonce = ANNONCE.search(code)
    if annonce:
        valeur = nombre(annonce[1])
        if sortie is not None and (not re.fullmatch(NOMBRE, sortie) or nombre(sortie) != valeur):
            return f"Lean {sortie!r} en désaccord avec {valeur}"
    elif sortie and re.fullmatch(NOMBRE, sortie):
        valeur = nombre(sortie)
    else:
        return f"sortie non numérique {sortie!r}"
    # Sur les pages précédentes, une expression peut précéder le résultat.
    affichage = formule.rsplit("=", 1)[-1]
    chiffres = re.findall(NOMBRE, affichage.replace("−", "-").replace("⁄", "/"))
    if len(chiffres) != 1 or nombre(chiffres[0]) != valeur:
        return f"affichage {formule!r} en désaccord avec {valeur}"
    return valeur


def bilan(cas, sorties, calculs):
    groupes = {}
    total = []
    for i, ((famille, attendu, texte), (code, formule)) in enumerate(zip(cas, sorties, strict=True), 2):
        obtenu = reponse(code, formule, calculs.get(i))
        groupes.setdefault(famille, []).append((attendu, obtenu))
        total.append((attendu, obtenu))
        if obtenu != attendu:
            print(f"Ligne {i} ({famille}), attendu {attendu}, obtenu {obtenu}. {texte}")
    print("famille\tn\texacts\terreurs\tnombres justes\tinconnus justes\tfaux nombres\tsans réponse\tautres erreurs")
    for nom, paires in [*sorted(groupes.items()), ("Total", total)]:
        exacts = sum(a == b for a, b in paires)
        print(nom, len(paires), exacts, len(paires) - exacts,
              sum(a == b and a != "?" for a, b in paires),
              sum(a == b == "?" for a, b in paires),
              sum(a != b and isinstance(b, Fraction) for a, b in paires),
              sum(a != b and b == "?" for a, b in paires),
              sum(b != "?" and isinstance(b, str) for _, b in paires), sep="\t")
    print(len(calculs), "modules exécutés dans Lean sur", len(cas), "cas")
    return all(a == b for a, b in total)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pages", nargs="+", type=Path)
    parser.add_argument("--dossier", type=Path, default=Path(__file__).resolve().parent)
    parser.add_argument("--lean", action="store_true", help="Vérifier aussi les résultats annotés")
    parser.add_argument("--jeu", choices=("epreuve56", "reserve56", "temoin56", "controle56"), default="epreuve56")
    parser.add_argument("--strict", action="store_true", help="Signaler un échec en cas d’écart")
    args = parser.parse_args()
    cas = lire(args.dossier / (args.jeu + ".tsv"))
    conforme = True
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        for page in args.pages:
            print(page)
            sorties = produire(navigateur, page, [texte for _, _, texte in cas])
            conforme &= bilan(cas, sorties, executer(sorties, args.lean))
        navigateur.close()
    if args.strict and not conforme:
        raise SystemExit(1)


if __name__ == "__main__":
    main()

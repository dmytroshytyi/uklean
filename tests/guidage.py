# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les décisions dans la page puis, sur demande, vérifier les relectures."""
import argparse
from collections import Counter
from fractions import Fraction
import json
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import sys

sys.path.insert(0, "scripts")
from cahier import charger, lectures
from diagnostic import journal
from resoudre import couverture, produire as produire_cahier, verifier


def decisions():
    choix = {}
    for ligne in Path("tests/choix.tsv").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, mode, description = ligne.split("\t")
        assert int(numero) not in choix and description
        assert mode in {"?semaines 4", "?semaines 5", "?base oui", "?base non",
                        "?lecture oui", "?lecture non", "?condition oui"}
        choix[int(numero)] = mode, description
    return choix


def produire(questions, choix):
    from playwright.sync_api import sync_playwright
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        page = navigateur.new_page()
        page.route(re.compile("^https?://"), lambda route: route.abort())
        contenu = Path("demo/Atelier.html").read_text(encoding="utf-8")
        page.goto("about:blank#libre")
        if "exercicesGzip" in contenu or "proposerCahier" in contenu:
            raise ValueError("Utiliser la page sans exercices intégrés.")
        page.set_content(contenu)
        for numero, (mode, detail) in choix.items():
            page.fill("#uk", questions[numero])
            page.evaluate("compiler()")

            def cliquer(bouton):
                page.click("#" + bouton)
                page.wait_for_function("!document.getElementById('compiler').disabled")

            if mode == "?preciser":
                assert page.is_visible("#manque") and "namespace Variable" in page.inner_text("#code")
                page.fill("#valeurLibre", detail)
                cliquer("preciser")
                assert page.evaluate("parametre") == detail
                yield numero, mode, page.inner_text("#code")
                continue
            assert page.is_visible("#initiale") and not page.inner_text("#code"), numero
            if mode == "?condition oui":
                cliquer("solde")
                assert not page.inner_text("#code"), numero
            cliquer("initiale" if mode.endswith(("oui", "4")) else "solde")
            assert page.evaluate("relationLue") == mode, numero
            code = page.inner_text("#code")
            assert "theorem lecture" in code and "def solution" in code, numero
            yield numero, mode, code
        navigateur.close()


def rapprocher(references, mesures, choix, validations, reserves):
    """Conserver le résultat avant tout clic et la décision simulée, le cas échéant."""
    if validations.keys() != choix.keys() or not choix.keys() <= set(range(1, len(references) + 1)):
        raise ValueError("Décision absente ou supplémentaire.")
    for i, (q, m) in enumerate(zip(references, mesures, strict=True), 1):
        if q["id"] != i or m["id"] != i or q["answer"] != m["attendu"]:
            raise ValueError(f"Référence différente pour {i}.")
        origine = m.get("origine", "autonome")
        commande = m["commande"] or ""
        proposee = commande == "Ferme.resultat" or commande.startswith("registre ")
        if (origine != ("proposition" if proposee else "autonome")
                or (m["statut"] == "exact" and not proposee and not commande.startswith("#eval "))):
            raise ValueError(f"Origine de la mesure incorrecte pour {i}.")
        ligne = dict(id=i, statut_sans_clic=m["statut"], obtenu_sans_clic=m["obtenu"])
        if i in choix:
            mode, description = choix[i]
            v = validations[i]
            if (m["statut"] != "refus" or i in reserves or v["origine"] != mode
                    or v["statut"] != "nombre" or v["id"] != i):
                raise ValueError(f"Décision inattendue pour {i}.")
            origine = "confirmation" if mode == "?condition oui" else "choix"
            ligne.update(decision=mode, convention=description, valeur=v["valeur"])
        elif i in reserves:
            if m["statut"] == "exact":
                raise ValueError(f"Relecture superflue pour {i}.")
            yield ligne
            continue
        elif m["statut"] == "exact":
            ligne["valeur"] = str(m["obtenu"])
        else:
            raise ValueError(f"Écart non documenté pour {i}.")
        if Fraction(ligne["valeur"]) != q["answer"]:
            raise ValueError(f"Calcul différent pour {i}.")
        yield dict(ligne, origine=origine)


def completer(references, lignes, destination):
    """Charger les annotations seulement pour les questions encore ouvertes."""
    notes = lectures()
    # Une lecture scolaire déjà vérifiée ne reçoit jamais une seconde réponse.
    for ligne in lignes:
        if ligne.get("origine") == "scolaire":
            notes.pop(str(ligne["id"]), None)
    restants = {str(l["id"]) for l in lignes if "origine" not in l}
    if restants != notes.keys():
        raise ValueError("Les réserves ne correspondent pas aux questions ouvertes.")
    questions = [q["question"] for q in references]
    cahier = charger()
    if questions != [l[1] for l in cahier]:
        raise ValueError("Les questions du cahier et du corpus diffèrent.")
    # Pour une variable déjà reconnue, saisir la donnée du corrigé dans
    # la page. Le lecteur retrouve seul la formule à partir de la question.
    saisies = {l["id"]: ("?preciser", cahier[l["id"]-1][5]) for l in lignes
               if l["statut_sans_clic"] == "variable"}
    if saisies:
        modules = list(produire(dict(enumerate(questions, 1)), saisies))
        for v in verifier(modules):
            i = v["id"]
            if v["statut"] != "nombre" or Fraction(v["valeur"]) != references[i-1]["answer"]:
                raise ValueError(f"Donnée complémentaire à revoir pour {i}.")
            note = notes.pop(str(i))
            lignes[i-1].update(origine="donnée du corrigé", valeur=v["valeur"],
                               donnee=saisies[i][1], grandeur=note[6])
    modules = list(produire_cahier(questions, notes, reserves_seules=True))
    resultats = (r for i in range(0, len(modules), 32) for r in verifier(modules[i:i+32]))
    for r in couverture(references, notes, resultats, reserves_seules=True):
        i = r["id"]
        ligne = lignes[i-1]
        if "origine" in ligne:
            raise ValueError(f"Seconde réponse interdite pour {i}.")
        ligne.update(origine="corrigé", valeur=r["valeur_rapprochee"],
                     lecture=r["lecture"], nature=notes[str(i)][0])
    bilan = Counter(l["origine"] for l in lignes)
    with TemporaryDirectory(dir=destination.parent) as dossier:
        fichier = Path(dossier) / destination.name
        with fichier.open("w", encoding="utf-8") as sortie:
            for ligne in lignes:
                print(json.dumps(ligne, ensure_ascii=False), file=sortie)
        fichier.replace(destination)
    print(dict(bilan), "total avec relectures", sum(bilan.values()), destination)


def main():
    if not __debug__:
        raise RuntimeError("Les assertions du test doivent rester actives.")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("journal", type=Path, help="Mesure avec le proposeur, sans clic.")
    parser.add_argument("--complet", action="store_true", help="Vérifier ensuite les relectures du corrigé.")
    args = parser.parse_args()
    corpus = Path("build/corpus-uk/gsm8k.jsonl")
    references = [json.loads(l) for l in corpus.read_text(encoding="utf-8").splitlines()]
    questions = {q["id"]: q["question"] for q in references}
    choix = decisions()
    assert len(questions) == 1319 and len(choix) == 26
    destination = corpus.with_name("parcours.jsonl")
    if args.complet and destination.resolve() == args.journal.resolve():
        parser.error("Le bilan et la mesure doivent être distincts.")
    mesures = journal(args.journal, len(questions))
    modules = list(produire(questions, choix))
    validations = {v["id"]: v for v in verifier(modules)}

    # Aucun calcul ne dépend de la valeur de référence.
    reserves = {int(l.split("\t")[0]) for l in Path("exemples/lectures.tsv")
                .read_text(encoding="utf-8").splitlines() if not l.startswith("#")}
    lignes = list(rapprocher(references, mesures, choix, validations, reserves))
    restants = {l["id"] for l in lignes if "origine" not in l}
    assert restants == reserves and len(restants) == 22
    bilan = Counter(l["origine"] for l in lignes if "origine" in l)
    print(dict(bilan), "total", sum(bilan.values()), "relectures séparées", len(restants))
    if args.complet:
        completer(references, lignes, destination)


if __name__ == "__main__":
    main()

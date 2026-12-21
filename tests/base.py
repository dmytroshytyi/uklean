# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les décisions dans Chromium sur la page autonome, sans serveur."""
import os
from pathlib import Path

from playwright.sync_api import sync_playwright

lignes = Path("tests/fractions_liees.tsv").read_text(encoding="utf-8").splitlines()
vente = next(l for l in lignes if "своєї землі" in l).split("\t")[1]


def saisir(texte):
    page.fill("#uk", texte)
    page.evaluate("compiler()")


def choisir(bouton):
    page.click("#" + bouton)
    page.wait_for_function("!document.getElementById('compiler').disabled")


with sync_playwright() as outil:
    navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    page = navigateur.new_page(viewport={"width": 390, "height": 830})
    page.goto(Path("demo/Atelier.html").resolve().as_uri())
    saisir(vente)
    assert page.is_visible("#initiale") and not page.inner_text("#code")
    for bouton, valeur in [("initiale", "90"), ("solde", "105")]:
        choisir(bouton)
        assert page.inner_text("#formule") == valeur
        assert "theorem lecture" in page.inner_text("#code")
    page.reload()
    saisir(vente)
    assert page.inner_text("#formule") == "105"
    saisir(vente.replace("60", "68"))
    assert not page.inner_text("#code")
    saisir(vente)
    choisir("oublierBase")
    assert not page.inner_text("#code")
    saisir(vente.replace("своєї", "початкової"))
    assert not page.is_visible("#initiale") and page.inner_text("#formule") == "90"
    lignes = Path("tests/semaines.tsv").read_text(encoding="utf-8").splitlines()
    for ligne in lignes:
        if ligne.startswith("#"):
            continue
        quatre, cinq, recit = ligne.split("\t")
        saisir(recit)
        assert page.is_visible("#initiale") and not page.inner_text("#code"), recit
        assert "чотири" in page.inner_text("#questionBase")
        for bouton, valeur in [("initiale", quatre), ("solde", cinq)]:
            assert f"({valeur})" in page.inner_text("#" + bouton)
            choisir(bouton)
            assert page.inner_text("#formule") == valeur
            assert "theorem lecture" in page.inner_text("#code")
        page.reload()
        saisir(recit)
        assert page.inner_text("#formule") == cinq
        choisir("oublierBase")
        assert not page.inner_text("#code")
    saisir(vente)
    assert "землі" in page.inner_text("#questionBase")
    # Les réserves de lecture suivent la langue de la page et disparaissent
    # dès que la question emploie la forme régulière du mot.
    essais = Path("tests/precisions.tsv").read_text(encoding="utf-8").splitlines()
    for prefixe, note in [("95", "Durée estimée"), ("105", "центах")]:
        recit = next(l for l in essais if l.startswith(prefixe+"\t")).split("\t")[1]
        saisir(recit)
        page.evaluate("traduire('fr')")
        assert page.inner_text("#formule") == prefixe
        assert note in page.inner_text("#explicationCas")
        assert note in page.inner_text("#code")
        page.evaluate("traduire('uk')")
        assert page.is_visible("#explicationCas")
    saisir(recit.replace("центрах", "центах"))
    assert page.inner_text("#formule") == "105" and not page.is_visible("#explicationCas")
    essais = Path("tests/reperes.tsv").read_text(encoding="utf-8").splitlines()
    for resultat, note in [("25", "points de pourcentage"), ("4", "en main"),
                           ("8", "moins cher"), ("79", "50 États"), ("2", "")]:
        recit = next(l for l in essais if l.startswith(resultat+"\t") and
                     (resultat != "2" or "17:00" in l)).split("\t")[1]
        saisir(recit)
        for langue in ["uk", "en", "fr"]:
            page.evaluate("traduire", langue)
            assert page.inner_text("#formule") == (resultat if note else "14:00 (2 PM)")
            assert page.is_visible("#explicationCas") == bool(note)
        assert note in page.inner_text("#explicationCas")
    assert "theorem cadran" in page.inner_text("#code")
    lectures = Path("tests/hypotheses.tsv").read_text(encoding="utf-8").splitlines()
    for ligne in lectures:
        if ligne.startswith("#"):
            continue
        oui, non, recit = ligne.split("\t")
        saisir(recit)
        assert page.is_visible("#initiale") and not page.inner_text("#code"), recit
        question = page.inner_text("#questionBase")
        for bouton, valeur in [("initiale", oui), ("solde", non)]:
            assert f"({valeur})" in page.inner_text("#" + bouton)
            choisir(bouton)
            assert page.inner_text("#formule") == valeur
            assert "-- Question. " + question in page.inner_text("#code")
            assert "theorem lecture" in page.inner_text("#code")
    page.reload()
    saisir(recit)
    assert page.inner_text("#formule") == non
    choisir("oublierBase")
    assert not page.inner_text("#code")
    conditions = Path("tests/conditions.tsv").read_text(encoding="utf-8").splitlines()
    for ligne in conditions:
        if ligne.startswith(("#", "REFUS")):
            continue
        valeur, recit = ligne.split("\t")
        saisir(recit)
        assert not page.inner_text("#code") and page.is_visible("#initiale")
        assert f"({valeur})" in page.inner_text("#initiale")
        choisir("solde")
        assert not page.inner_text("#code") and page.is_visible("#oublierBase")
        choisir("initiale")
        assert "Registre.candidat" in page.inner_text("#code")
        assert page.inner_text("#formule") == valeur
    page.reload()
    saisir(recit)
    assert page.inner_text("#formule") == valeur
    choisir("oublierBase")
    assert not page.inner_text("#code")
    navigateur.close()

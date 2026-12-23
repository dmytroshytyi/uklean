# Author : Dmytro Shytyi , date 23:12:2026
"""Rejouer les décisions dans Chromium avec le moteur autonome de la page."""
import os
from pathlib import Path
import re
from playwright.sync_api import expect, sync_playwright


def verifier(page):
    page.route(re.compile("^https?://"), lambda route: route.abort())
    page.goto(Path("demo/Atelier.html").resolve().as_uri())
    page.locator("[data-lang=uk]").click()
    page.locator("#auto").uncheck()
    texte = page.locator("#uk")
    code = page.locator("#code")
    panneau = page.locator("#reglesProposees")
    guide = Path("docs/raisonnement.md").read_text(encoding="utf-8")
    mixte, deux, *_ = re.findall(r"~~~text\n(.*?)~~~", guide, re.S)

    def cliquer(nom):
        panneau.get_by_role("button", name=nom, exact=True).click()

    def annuler(original):
        cliquer("Повернути попередній текст")
        expect(texte).to_have_value(original)
        expect(code).to_contain_text("-- Statut proposé ouvert")

    texte.fill(mixte)
    page.locator("#analyser").click()
    groupe = panneau.locator(":scope > div").filter(has_text="Спільні умови 2")
    groupe.get_by_text("Як отримано висновок", exact=True).click()
    expect(groupe.locator("details[open]")).to_contain_text("Пакет доставлено R1")
    groupe.get_by_text("Уточнити цю умову", exact=True).first.click()
    expect(groupe.get_by_role("button", name="Додати протилежне")).to_have_count(0)
    cliquer("Додати лише цю умову")
    expect(texte).to_have_value(mixte + "Якщо $x очікує $y і $x активний, то $x отримує $y.")
    annuler(mixte)
    groupe.get_by_role("button", name="Додати весь набір і перевірити").click()
    expect(code).to_contain_text("-- Statut proposé affirmé")
    annuler(mixte)

    texte.fill(deux)
    page.locator("#analyser").click()
    expect(code).to_contain_text("-- Composition 1 3 2 affirmé")
    for langue in ["fr", "en", "uk"]:
        page.locator(f"[data-lang={langue}]").click()
        expect(panneau).not_to_contain_text("undefined")
    for i, fait, contraire in [(0, "R2 активний.", "не R2 активний."),
                               (1, "не R2 заблокований.", "R2 заблокований.")]:
        choix = panneau.get_by_text("Уточнити цю умову", exact=True).nth(i)
        choix.click()
        expect(panneau.locator("details[open]")).to_contain_text(contraire)
        cliquer("Додати протилежне")
        expect(texte).to_have_value(deux + contraire)
        expect(code).not_to_contain_text("-- Composition ")
        annuler(deux)
        choix.click()
        cliquer("Додати лише цю умову")
        expect(texte).to_have_value(deux + fait)
        expect(code).to_contain_text("-- Lacune 3 2 affirmé")
        annuler(deux)

    guide = Path("docs/choix.md").read_text(encoding="utf-8")
    _, choix, libre, _, reparer, garde = re.findall(r"~~~text\n(.*?)~~~", guide, re.S)
    plan = panneau.locator(".plans")
    texte.fill(choix)
    page.locator("#analyser").click()
    expect(plan).to_contain_text("Чи R1 активний?")
    expect(plan).to_contain_text("Однакові відповіді")
    for langue in ["en", "fr", "uk"]:
        page.locator(f"[data-lang={langue}]").click()
        expect(plan).not_to_contain_text("undefined")
    for reponse, ajout in [("Так", "R1 активний."), ("Ні", "не R1 активний.")]:
        cliquer(reponse)
        expect(texte).to_have_value(choix + ajout)
        expect(code).to_contain_text("-- Statut proposé ouvert / ouvert")
        annuler(choix)
    plan.get_by_text("Менше змін", exact=False).click()
    cliquer("Додати й перевірити")
    expect(code).to_contain_text("-- Statut proposé ouvert / affirmé")
    annuler(choix)
    plan.get_by_text("Варіант 1", exact=True).click()
    cliquer("Додати й перевірити")
    expect(code).to_contain_text("-- Statut proposé affirmé / affirmé")
    annuler(choix)
    texte.fill(libre)
    page.locator("#analyser").click()
    expect(plan).to_contain_text("Так 2 / Ні 2")
    texte.fill(reparer)
    page.locator("#analyser").click()
    expect(code).to_contain_text("-- Statut proposé conflit / affirmé")
    plan.get_by_text("Варіант 1", exact=True).click()
    cliquer("Вилучити зазначені речення й перевірити")
    expect(code).to_contain_text("-- Statut proposé affirmé / affirmé")
    assert "R1 вимкнений." not in texte.input_value()
    assert "R1 знеструмлений." not in texte.input_value()
    cliquer("Повернути попередній текст")
    expect(texte).to_have_value(reparer)
    expect(code).to_contain_text("-- Statut proposé conflit / affirmé")
    texte.fill(garde)
    page.locator("#analyser").click()
    expect(plan).to_contain_text("немає допустимого поліпшення")
    expect(plan.get_by_role("button")).to_have_count(0)
    # Les opérations au-delà du 32e bit doivent conserver leur identité.
    large = "Відношення. Якщо $x p, то $x t. " + " ".join(f"Чи A{i} t?" for i in range(52))
    texte.fill(large)
    page.locator("#analyser").click()
    expect(plan).to_contain_text("Локальних комбінацій · 104")
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    plan.get_by_text("Варіант 1", exact=True).click()
    cliquer("Додати й перевірити")
    expect(code).to_contain_text("-- Statut proposé " + " / ".join(["affirmé"] * 52))
    for k in range(52):
        assert texte.input_value().count(f"A{k} p.") == 1
    annuler(large)
    conflits = "Відношення. " + " ".join(f"A{i} p. Не A{i} p. Чи A{i} p?" for i in range(10))
    texte.fill(conflits)
    page.locator("#analyser").click()
    expect(plan).to_contain_text("Показано перші варіанти · 64")
    expect(plan).not_to_contain_text("Однакові відповіді")
    expect(plan).not_to_contain_text("Спільні зміни")
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")


with sync_playwright() as outil:
    navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    for largeur in [375, 1320]:
        onglet = navigateur.new_page(viewport={"width": largeur, "height": 800})
        verifier(onglet)
        onglet.close()
    navigateur.close()

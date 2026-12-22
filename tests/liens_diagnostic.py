# Author : Dmytro Shytyi , date 21:12:2026
"""Contrôler le passage du diagnostic à l’atelier sur un écran étroit."""
import os
from pathlib import Path
from urllib.parse import unquote, urlsplit

from playwright.sync_api import sync_playwright


atelier = Path("demo/Atelier.html").resolve().as_uri()
diagnostic = Path("demo/Diagnostic.html").resolve().as_uri()
with sync_playwright() as outil:
    navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    contexte = navigateur.new_context(viewport={"width": 390, "height": 830})
    page = contexte.new_page()
    page.goto(diagnostic + "#variable")
    assert page.inner_text("#compte") == "1 à 2 sur 2"
    assert page.eval_on_selector("#bilan", "e => e.getBoundingClientRect().right <= innerWidth")
    assert [int("".join(v.split())) for v in page.locator("#bilan td").all_text_contents()] == [
        1271, 1303, 1317, 1319]
    for filtre, n in [("scolaire", 32), ("examen", 14), ("variable", 2)]:
        page.fill("#recherche", "455")
        page.click(f'#bilan button[data-etat="{filtre}"]')
        assert page.input_value("#etat") == filtre and not page.input_value("#recherche")
        assert page.inner_text("#compte") == f"1 à {min(n,20)} sur {n}"
    assert "N° 513 " in page.inner_text("#liste") and "N° 975 " in page.inner_text("#liste")
    page.goto(diagnostic + "#guidage")
    page.reload()
    assert page.inner_text("#compte") == "1 à 20 sur 26"
    page.click("#apres")
    assert page.inner_text("#compte") == "21 à 26 sur 26"
    for filtre, n in [("choix", 21), ("confirmation", 5), ("reserve", 22), ("reste", 48),
                      ("scolaire", 32), ("restant", 16), ("", 786)]:
        page.select_option("#etat", filtre)
        assert page.inner_text("#compte") == f"1 à {min(n,20)} sur {n}"
    # Contrôler chaque lien. Le texte du problème est son unique donnée.
    total = 0
    while True:
        liens = page.locator("article").evaluate_all("""articles => articles.map(a => [
            a.querySelector('p[lang=uk]').textContent, a.querySelector('a').href])""")
        for texte, lien in liens:
            assert lien.split("#")[0] == atelier
            assert unquote(urlsplit(lien).fragment) == "texte=" + texte
            total += 1
        if page.is_disabled("#apres"):
            break
        page.click("#apres")
    assert total == 786

    page.goto(diagnostic + "#revision")
    page.reload()
    assert page.inner_text("#compte") == "1 à 20 sur 48"
    total = 0
    while True:
        liens = page.locator("article").evaluate_all("""articles => articles.map(a => [
            a.querySelector('p[lang=uk]').textContent, a.querySelector('details').open,
            a.querySelector('blockquote').textContent, a.querySelector('details a').href])""")
        for initial, ouvert, texte, lien in liens:
            assert ouvert and initial != texte
            assert lien.split("#")[0] == atelier
            assert unquote(urlsplit(lien).fragment) == "texte=" + texte
            total += 1
        if page.is_disabled("#apres"):
            break
        page.click("#apres")
    assert total == 48
    page.fill("#recherche", "455")
    for lien, valeur in [("article > a", "240"), ("details a", "150")]:
        with contexte.expect_page() as ouverture:
            page.click(lien)
        cible = ouverture.value
        cible.click("#importer")
        cible.click("#compiler")
        cible.wait_for_selector("#lancer:enabled")
        assert not cible.is_checked("#scolaire")
        assert cible.inner_text("#formule").split()[-1] == valeur
        cible.close()
    page.fill("#recherche", "")

    for filtre, n in [("scolaire", 32), ("restant", 16)]:
        page.goto(diagnostic + "#" + filtre)
        page.reload()
        assert page.inner_text("#compte") == f"1 à {min(n,20)} sur {n}"
    assert page.inner_text("#liste").count("Donnée manquante.") == 2
    assert page.inner_text("#liste").count("Écart persistant.") == 14
    page.select_option("#etat", "examen")
    assert page.inner_text("#compte") == "1 à 14 sur 14"
    page.fill("#recherche", "455")
    assert "Première lecture | 240. Avec modification | 150." in page.inner_text("#liste")
    with contexte.expect_page() as ouverture:
        page.click("article > a")
    cible = ouverture.value
    cible.click("#importer")
    assert not cible.is_checked("#examen")
    cible.check("#examen")
    cible.wait_for_selector("#solde")
    assert not cible.inner_text("#code")
    for bouton, valeur in [("initiale", "240"), ("solde", "150")]:
        cible.click("#" + bouton)
        cible.wait_for_selector("#lancer:enabled")
        assert cible.inner_text("#formule").split()[-1] == valeur
    cible.fill("#uk", cible.input_value("#uk").replace("30", "35"))
    cible.click("#compiler")
    cible.wait_for_selector("#solde")
    assert not cible.inner_text("#code")
    cible.close()
    page.select_option("#etat", "scolaire")
    page.fill("#recherche", "douzaines de douze")
    assert page.inner_text("#compte") == "1 à 3 sur 3"
    page.fill("#recherche", "369")
    assert "Appliquer le multiplicateur" in page.inner_text("article")
    with contexte.expect_page() as ouverture:
        page.click("article a[href^='Atelier.html']")
    cible = ouverture.value
    cible.click("#importer")
    cible.click("#compiler")
    cible.wait_for_selector("#lancer:enabled")
    assert cible.inner_text("#formule").split()[-1] == "10"
    cible.check("#scolaire")
    cible.wait_for_selector("#lancer:enabled")
    assert cible.inner_text("#formule").split()[-1] == "18"
    assert "1) 10 2) 18" in " ".join(cible.inner_text("#explicationCas").split())
    cible.uncheck("#scolaire")
    cible.wait_for_selector("#lancer:enabled")
    assert cible.inner_text("#formule").split()[-1] == "10"
    cible.close()
    page.select_option("#etat", "")
    for numero, valeur in [(289, "4"), (61, "17")]:
        page.fill("#recherche", str(numero))
        assert page.inner_text("#compte") == "1 à 1 sur 1"
        texte = page.inner_text("article p[lang=uk]")
        with contexte.expect_page() as ouverture:
            page.click("article a[href^='Atelier.html']")
        cible = ouverture.value
        cible.wait_for_selector("#importer")
        assert cible.evaluate("window.opener === null")
        assert not cible.input_value("#uk") and not cible.inner_text("#code")
        cible.click("#importer")
        assert cible.input_value("#uk") == texte and not cible.inner_text("#code")
        assert not cible.is_visible("#importer") and not cible.is_visible("#initiale")
        cible.click("#compiler")
        cible.wait_for_selector("#initiale")
        assert f"({valeur})" in cible.inner_text("#initiale")
        assert not cible.inner_text("#code")
        assert cible.evaluate("document.getElementById('initiale').getBoundingClientRect().top < innerHeight")
        assert not cible.is_checked("#scolaire")
        cible.check("#scolaire")
        cible.wait_for_selector("#lancer:enabled")
        assert cible.evaluate("relationLue") == "?scolaire"
        assert cible.is_visible("#explicationCas") and not cible.is_visible("#choisi")
        assert cible.inner_text("#formule").split()[-1] == ("3" if numero == 289 else "17")
        cible.uncheck("#scolaire")
        cible.wait_for_selector("#initiale")
        assert not cible.inner_text("#code")
        cible.close()

    # Les deux questions de la ferme suivent le même lien. La réponse
    # doit venir du compilateur local, sans proposition et sans clic de choix.
    for numero, valeur in [(340, "160"), (1318, "5")]:
        page.fill("#recherche", str(numero))
        with contexte.expect_page() as ouverture:
            page.click("article a[href^='Atelier.html']")
        cible = ouverture.value
        cible.click("#importer")
        cible.click("#compiler")
        cible.wait_for_selector("#lancer:enabled")
        assert cible.evaluate("relationLue") == "?ferme"
        assert not cible.is_visible("#initiale")
        assert "theorem reponseUnique" in cible.inner_text("#code")
        for langue, terme in [("uk", "птах"), ("fr", "oiseau"), ("en", "bird")]:
            cible.click(f'[data-lang="{langue}"]')
            assert terme in cible.inner_text("#legende")
            assert cible.inner_text("#formule").split()[-1] == valeur
        cible.close()

    for fragment in ("", "#libre", "#texte=%zz", "#texte=%00", "#texte=a%0Ab", "#texte=" + "a"*16001):
        cible = contexte.new_page()
        # Chaque ouverture doit être une nouvelle navigation.
        cible.goto(atelier + fragment)
        assert not cible.is_visible("#importer") and not cible.input_value("#uk")
        cible.close()
    cible = contexte.new_page()
    cible.goto(atelier + "#texte=Question")
    cible.fill("#uk", "Текст")
    assert not cible.is_visible("#importer") and cible.input_value("#uk") == "Текст"
    navigateur.close()
print("786 liens initiaux, 48 variantes, filtres, import manuel et refus vérifiés.")

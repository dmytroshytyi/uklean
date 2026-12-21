# Author : Dmytro Shytyi , date 21:12:2026
"""Exercer la page autonome avec Chromium en mode tactile."""
from pathlib import Path
import os
import subprocess

from playwright.sync_api import sync_playwright


with sync_playwright() as moteur:
    navigateur = moteur.chromium.launch(executable_path=os.getenv("CHROMIUM"))
    page = navigateur.new_page(viewport={"width": 360, "height": 810},
                               is_mobile=True, has_touch=True)
    erreurs, requetes = [], []
    page.on("pageerror", lambda erreur: erreurs.append(str(erreur)))
    page.on("request", lambda r: requetes.append(r.url) if r.url.startswith("http") else None)
    page.goto(Path("demo/Atelier.html").resolve().as_uri() + "#calculatrice")
    assert not page.locator("#exemple, #avecCahier, #archive, #exercices").count()
    assert not page.input_value("#uk")

    def saisir(texte, attendu, analyse=True):
        page.fill("#uk", texte)
        page.locator("#lancer:enabled").wait_for()
        assert page.is_visible("#voir")
        assert page.is_visible("#analyse") == analyse
        assert page.input_value("#uk") == texte
        code = page.text_content("#code")
        assert ("theorem restitution " in code) == analyse
        resultat = subprocess.check_output(["lean", "--stdin", "-DwarningAsError=true"],
                                           input=code, text=True, timeout=60)
        assert resultat.strip() == str(attendu), texte
        assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")

    def refuser_negation(verbe, negation):
        page.fill("#uk", page.input_value("#uk").replace(verbe, negation))
        page.tap("#compiler")
        page.locator("#compiler:enabled").wait_for()
        assert page.is_disabled("#lancer") and not page.text_content("#code")
        assert page.is_hidden("#modele")

    # Le résultat reste identique avant et après le premier texte descriptif.
    panier = "У кошику лежало 18 груш. До сніданку з нього взяли сім груш, а по обіді поклали ще чотири. Скільки груш тепер у кошику?"
    # Deux mêmes quantités. Le datif inverse le sens du mouvement.
    saisir("В Олени було 12 яблук. Олена віддала Оксані 5 яблук. Скільки яблук тепер має Олена?", 7, False)
    assert "12 - 5 = 7" in page.inner_text("#modele")
    saisir("В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?", 17, False)
    compte = page.inner_text("#modele")
    assert "12 + 5 = 17" in compte and "Олені" in compte
    assert "Оксана" in compte.splitlines()[0] and "Олена" in compte.splitlines()[1]
    assert "Don.verifier original lexique certificat" in page.text_content("#code")
    refuser_negation("віддала", "не віддала")
    saisir("В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Олена віддала Ірині 3 яблука. Скільки яблук тепер має Олена?", 14, False)
    compte = page.inner_text("#modele")
    assert "12 + 5 - 3 = 14" in compte and "Ірині" in compte
    assert compte.index("Оксана") < compte.index("Олена") < compte.index("Ірина")
    assert "Don.suiteCertifiee" in page.text_content("#code")
    refuser_negation("Олена віддала", "Олена не віддала")
    saisir("У Марка було 23 яблука. Марині віддав Марко 6 яблук. Скільки яблук тепер має Марко?", 17, False)
    assert "Марина / Мариня" in page.inner_text("#modele")
    assert "theorem alternatives" in page.text_content("#code")
    saisir(panier, 15, False)
    saisir("Двадцять три каченя крякнули  2 рази. Скільки звуків було?", 46, False)
    assert "23*2" in page.inner_text("#modele").replace(" ", "")
    assert "кожен" in page.inner_text("#legende")
    saisir("Двадцять три каченяти крякнули загалом 2 рази. Скільки звуків було?", 2, False)
    modele = "побудувати математичну модель інтернет протоколу версії чотири"
    saisir(modele, 63, False)
    assert "theorem un_saut" in page.text_content("#code")
    assert page.inner_text("#modele") == "TTL 64 → 63"
    saisir("Змоделюй IPv4 з MTU 68.", 2, False)
    assert "Фрагменти 2" in page.inner_text("#modele")
    saisir(Path("exemples/recits/automate.txt").read_text().splitlines()[1], 2, False)
    assert "бриз" in page.inner_text("#formule").lower()
    # Le numéro d’état vaut 2 pour les deux expressions. Vérifier la valeur affichée.
    calculatrice = Path("exemples/recits/calculatrice.txt").read_text().splitlines()[1]
    for expression, valeur in (("1+1", 2), ("7+5", 12), ("1-1", 0)):
        saisir(calculatrice.replace("1+1", expression), valeur, False)
        assert page.inner_text("#formule") == f"{expression} = {valeur}"
        assert "0 → показу відповіді" in page.inner_text("#modele")
        assert "theorem affichageVerifie" in page.text_content("#code")
    transitions = ("Початковий стан очікування вводу. "
                   "Після введення 9*3 зі стану очікування вводу перейти у стан пауза. "
                   "У стані пауза після події 1-8 перейти до стану кінець. Події 9*3, 1-8.")
    saisir(transitions, -7, False)
    assert page.inner_text("#formule") == "1-8 = -7"
    assert "очікування вводу → пауза → кінець" in page.inner_text("#modele")
    assert "очікування вводу [9*3] → пауза" in page.inner_text("#modele")

    paquet = Path("exemples/recits/paquet.txt").read_text().splitlines()[1]
    for demande, reponse in [("dependances", 24), ("conversions", 140), ("points", 34)]:
        saisir(Path(f"exemples/recits/{demande}.txt").read_text().splitlines()[1], reponse, False)
    for nom, resultat in (("groupes", 3), ("support", 2), ("volume", 1)):
        saisir(Path(f"exemples/recits/{nom}.txt").read_text().splitlines()[1], resultat, False)
        assert "namespace Scene" in page.text_content("#code")
    scene = Path("exemples/recits/groupes.txt").read_text().splitlines()[1]
    saisir(scene.replace("Три коти", "Чотири коти"), 3, False)
    assert "solution ≠ 4" in page.text_content("#code")
    assert "не збігається" in page.inner_text("#modele")
    saisir(scene.split("?")[0] + "?", 3, False)
    assert "theorem proposition" not in page.text_content("#code")
    saisir("У порожню літрову пляшку налили 250 мілілітрів оцту. Скільки ще мілілітрів оцту можна долити до повної пляшки?", 750, False)
    assert "1000 мл - (" in page.inner_text("#modele")
    saisir("Скільки в кошику з 30 яйцями птахів?", "0\n1", False)
    assert "невідома" in page.inner_text("#formule") and "повний" in page.inner_text("#legende")
    saisir("У кошику тільки 30 яєць. Скільки в ньому птахів?", 0, False)
    saisir(Path("exemples/recits/ambiguite.txt").read_text().splitlines()[1], "13\n14", False)
    assert "прогнози" in page.inner_text("#formule")
    saisir(paquet, 8, False)
    assert "some 8" in page.text_content("#code")
    saisir(paquet.replace("=9", "=1"), 0, False)
    assert "відкинуто" in page.inner_text("#formule")
    saisir("Змоделюй IPv4 з TTL 10.", 9, False)
    saisir("Побудуй модель IPv4 з TTL=1.", 0, False)
    assert "відкинуто" in page.inner_text("#modele")
    page.fill("#uk", "Побудуй модель IPv6.")
    page.tap("#compiler")
    page.wait_for_function("document.querySelector('#compiler').disabled === false")
    assert not page.text_content("#code") and page.is_disabled("#lancer")
    original = "Кіт спить. Я читаю книжку."
    saisir(original, "description")
    assert "namespace Discours" in page.text_content("#code")
    assert page.locator("#relations tr").count() == 2
    assert "читати" in page.text_content("#lemmes")
    page.tap("#voir")
    page.tap("#fin")
    assert page.evaluate("document.querySelector('#code').scrollTop > 0")
    for langue in ("fr", "en", "uk"):
        page.tap(f"[data-lang={langue}]")
        assert page.input_value("#uk") == original
    for nom, resultat in (("algebre", "10"), ("fractions", "2"), ("remise", "64"), ("reseau", "19"), ("repetitions", "46")):
        saisir("\n".join(Path(f"exemples/recits/{nom}.txt").read_text().splitlines()[1:]), resultat, False)
        assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
        if nom == "algebre":
            assert "theorem substitution" in page.text_content("#code")
            assert "x = " in page.inner_text("#modele")
            assert "undefined" not in page.inner_text("#modele")
    page.tap("#reset")
    assert not page.input_value("#uk") and not page.text_content("#code")
    saisir(panier, 15, False)
    saisir("Будь який текст", "description")
    saisir("День 2026-12-21.", "description")
    saisir("Привіт, світе!", "description")
    saisir("Олена читає книжку. Чи читає Олена книжку?", "affirmé")
    saisir("Марія не спить. Чи спить Марія?", "nié")
    saisir("Скільки зірок на небі?", "ouvert")
    saisir("Птах летить. Чи летить птах? Чи не летить птах? Чи спить кіт?", "affirmé / nié / ouvert")
    assert "Відповідь не визначено" in page.inner_text("#modele")
    saisir("Робот RX7 працює. Робот RX8 не працює. Хто працює?",
           "робот rx7 = affirmé / робот rx8 = nié")
    assert "робот rx7" in page.inner_text("#formule")
    assert "робот rx8" in page.inner_text("#modele")
    assert "undefined" not in page.inner_text("#modele")
    saisir("Робот RX7 працює в саду. Де працює робот RX7?", "в саду = affirmé")
    saisir("Олена дала Марії книжку. Кому Олена дала книжку? Що Олена дала Марії?",
           "марії = affirmé / книжку = affirmé")
    assert "марії" in page.inner_text("#formule")
    assert "книжку" in page.inner_text("#modele")
    assert "undefined" not in page.inner_text("#modele")
    saisir("«Тиха пристань» спить. Чи спить «Тиха пристань»?", "affirmé")
    saisir("«Тиха пристань» спить. Чи спить «Сусідня пристань»?", "ouvert")
    regles = Path("exemples/recits/discours.txt").read_text().splitlines()[1]
    saisir(regles, "affirmé")
    saisir(regles.split(". ", 1)[1], "ouvert")
    inference = Path("exemples/recits/inference.txt").read_text().splitlines()[1]
    saisir(inference, "affirmé / ouvert")
    assert "Підстави · 1, 2, 3, 4, 5, 6" in page.inner_text("#modele")
    saisir(inference.replace("Олег читає.", "Марія читає."), "ouvert / ouvert")
    saisir("Розрахуйте загальну суму витрат за рік.", "description")
    for precision in ("", " багатоповерхівки"):
        saut = f"Кіт стрибнув з даху{precision} на підлогу. "
        saisir(saut + "Скільки котів залишилось?", "0\n1\n1", False)
        assert "з даху" + precision in page.text_content("#modele")
        saisir(saut + "Скільки котів залишилося на даху?", 0, False)
        saisir(saut + "Скільки котів вижило?", "ouvert")
    saisir("Скільки буде 1 + 1 .", 2, False)
    saisir("У Маші 3 яблука, у Василя 5 яблук. Скільки яблук всього?", 8, False)
    saisir("У мене є 4 яблука і ще 6. Скільки яблук?", 10, False)
    question = "Скільки кутів в прямокутній квартирі?"
    saisir(question, 4, False)
    assert page.inner_text("#formule") == "Кути 4"
    assert "rectangle" in page.input_value("#fr")
    saisir("Ціна 100 грн. Її підвищили на 20%, потім знизили на 20%. Яка тепер ціна?", 96, False)
    saisir("Зошит коштує 9 грн. Знижка 30%. Скільки заплачу?", "63/10", False)
    saisir("Майстриня бере 5 євро за годину. Вона працює 3 години на день протягом 4 днів. Скільки євро вона заробить?", 60, False)
    page.uncheck("#auto")
    page.locator("#lancer:enabled").wait_for()
    assert not page.input_value("#fr") and not page.input_value("#en")
    saisir("Квартира має форму прямокутника. Скільки в ній кутів?", 4, False)
    saisir(question, 4, False)
    page.tap("#compiler")
    page.locator("#lancer:enabled").wait_for()
    assert page.inner_text("#formule") == "Кути 4"
    assert "theorem exhaustif" in page.text_content("#code")
    saisir("Скільки буде 1 + 1?", 2, False)
    saisir("Мені 13 років. Скільки мені буде через 5 років?", 18, False)
    saisir("Я купив 2 яблука по 7 грн і 5 груш по 6 грн. Скільки заплатив?", 44, False)
    saisir("З 4 яблук виходить 6 порцій. Скільки порцій вийде з 12 яблук?", 18, False)
    saisir("Розв'яжи рівняння: 5x - 3 = 12", 3, False)
    saisir("Обчисли: 3/5 + 2,1", "27/10", False)
    saisir("Вирази у хвилинах 4 години й 6 хвилин.", 246, False)
    page.check("#auto")
    # Une erreur doit invalider le module précédent, même pendant la frappe.
    for texte in ("Розв'яжи рівняння: 0x = 0", "Виразіть 12 грамів у хвилинах.", "1/0", "3+3=5", "а" * 16001, "Скільки кутів у квартирі?", "Товар коштує 10 грн і 3 долари. Скільки заплатити?"):
        page.fill("#uk", texte)
        page.tap("#compiler")
        page.locator("#compiler:enabled").wait_for()
        assert page.is_disabled("#lancer") and not page.text_content("#code")
        assert page.input_value("#uk") == texte
    libre = "Мати замок гарний фцшфцш. 1/0."
    page.fill("#uk", libre)
    page.tap("#analyser")
    page.locator("#lancer:enabled").wait_for()
    assert page.input_value("#uk") == libre
    assert "namespace Discours" in page.text_content("#code")
    assert "фцшфцш" in page.text_content("#lemmes")
    assert "undefined" not in page.text_content("#lemmes")
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    page.fill("#uk", '"\n#eval 999')
    page.tap("#texteSeul")
    page.locator("#lancer:enabled").wait_for()
    assert "\n#eval 999" not in page.text_content("#code")
    # Deux longueurs distinctes sont possibles. La longueur réelle vient du lecteur.
    sujets = {l.split("\t")[0]: l.split("\t")[1] for l in
              Path("exemples/cahier.tsv").read_text(encoding="utf-8").splitlines() if not l.startswith("#")}
    saisir(sujets["513"], "480\n960", False)
    assert page.is_visible("#manque") and "513" not in page.inner_text("#origine")
    page.fill("#valeurLibre", "0,4")
    page.tap("#preciser")
    page.locator("#lancer:enabled").wait_for()
    assert "solution = 192 " in page.text_content("#code")
    page.fill("#uk", sujets["183"])
    page.tap("#compiler")
    page.locator("#compiler:enabled").wait_for()
    assert page.is_hidden("#origine") and page.is_disabled("#lancer")
    saisir(sujets["513"].replace("60 мл", "70 мл"), "560\n1120", False)
    assert "кілометрах" in page.inner_text("#uniteLibre")
    saisir(sujets["975"].replace("18 доларів", "23 долари"), "30\n15", False)
    assert "годину" in page.inner_text("#uniteLibre")
    page.fill("#valeurLibre", "6")
    page.tap("#preciser")
    page.locator("#lancer:enabled").wait_for()
    assert "solution = 5 " in page.text_content("#code")
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
    # Interrompre la lecture avant le dictionnaire, puis saisir un texte
    # avant de livrer au navigateur la deuxième partie de la page.
    page.goto("about:blank")
    page.set_viewport_size({"width": 360, "height": 810})
    html = Path("demo/Atelier.html").read_text(encoding="utf-8")
    debut = html.index('<script id="moteur">')
    page.evaluate("s => { document.open(); document.write(s) }", html[:debut])
    page.fill("#uk", original)
    assert not page.is_visible("#compiler")
    page.evaluate("s => { document.write(s); document.close() }", html[debut:])
    page.locator("#lancer:enabled").wait_for()
    assert page.input_value("#uk") == original
    assert page.is_visible("#compiler")
    assert "namespace Discours" in page.text_content("#code")
    assert "nombreMots" not in page.text_content("#code")
    assert not requetes and not erreurs, (requetes, erreurs)
    navigateur.close()
    print("Saisie mobile et exécution des modules vérifiées sans envoi externe.")

# Author : Dmytro Shytyi , date 20:12:2026
"""Rejouer les requêtes de la page avec le compilateur et Lean installés."""
from http.client import HTTPConnection
from pathlib import Path
import socket
import subprocess as sp


def requete(chemin, statut, corps=None, origine="http://127.0.0.1:8765"):
    client = HTTPConnection("127.0.0.1", 8765, timeout=90)
    try:
        entetes = {"Content-Type": "text/plain;charset=UTF-8", "Origin": origine}
        client.request("GET" if corps is None else "POST", chemin, corps, entetes)
        reponse = client.getresponse()
        donnees = reponse.read()
        if reponse.status != statut:
            raise RuntimeError(f"{chemin} a renvoyé {reponse.status}, attendu {statut}.")
        return donnees
    finally:
        client.close()


def verifier_refus():
    # Le refus doit être complet même si le corps arrive après les en-têtes.
    with socket.create_connection(("127.0.0.1", 8765), timeout=5) as client:
        client.sendall(b"POST /texte HTTP/1.1\r\nHost: 127.0.0.1:8765\r\n"
                       b"Origin: http://origine.invalid\r\nContent-Length: 3\r\n\r\n")
        with client.makefile("rb") as flux:
            if flux.readline() != b"HTTP/1.1 403 Forbidden\r\n":
                raise RuntimeError("Refus attendu dès la lecture de l'origine.")
            client.sendall(b"abc")
            if flux.read().partition(b"\r\n\r\n")[2] != b"Origine locale requise.\n":
                raise RuntimeError("Réponse de refus incomplète.")


def verifier(nom, corps, attendu):
    source = requete("/compiler", 200, corps)
    resultat = requete("/executer", 200, corps)
    controle = sp.check_output(["lean", "--stdin", "-DwarningAsError=true"],
                               input=source, timeout=60)
    if resultat != controle or resultat != attendu:
        raise RuntimeError(f"Exécution différente du code affiché pour {nom}.")
    print(nom, *resultat.decode().split())
    return source


with sp.Popen(["build/atelier"], stderr=sp.PIPE) as serveur:
    try:
        annonce = serveur.stderr.readline()
        if b"127.0.0.1:8765/" not in annonce or b"Dmytro Shytyi" not in annonce:
            raise RuntimeError("Atelier indisponible. Vérifier le port local 8765.")
        verifier_refus()
        # La page transmet le texte, sans montant ni signe dans le marqueur.
        for phrase, attendu in (("Олена віддала Оксані", b"7\n"), ("Олені віддала Оксана", b"17\n")):
            don = f"?don\nВ Олени було 12 яблук. {phrase} 5 яблук. Скільки яблук тепер має Олена?".encode()
            assert b"theorem lecture" in requete("/formule", 200, don)
            assert requete("/executer-formule", 200, don) == attendu
        suite = don.replace("Скільки".encode(), "Олена віддала Ірині 3 яблука. Скільки".encode())
        assert b"Don.suiteCertifiee" in requete("/formule", 200, suite)
        assert requete("/executer-formule", 200, suite) == b"14\n"
        negatif = don.replace("віддала".encode(), "не віддала".encode())
        for route in ("/formule", "/executer-formule"):
            requete(route, 422, negatif)
        requete("/formule", 422, don.replace("має Олена".encode(), "має Оксана".encode()))
        probleme = ("?pareto\nНехай x від 0 до 4. Нехай y від 0 до 4. Умова x + y ≤ 4. "
                    "Максимізувати x^2 + y. Мінімізувати x.").encode()
        assert b"theorem optimalite" in requete("/formule", 200, probleme)
        assert requete("/executer-formule", 200, probleme) == b"0 4 | 4 0\n2 2 | 6 2\n3 1 | 10 3\n4 0 | 16 4\n"
        assert requete("/executer-formule", 200, "?pareto\nОбчисли (3-5)^3 + 2.".encode()) == b"-6\n"
        assert requete("/executer-formule", 200, probleme.replace("≤ 4".encode(), b"< 0")) == b"[]\n"
        for route in ("/formule", "/executer-formule"):
            requete(route, 422, probleme.replace(b"x^2", b"1/x"))
        continu = "?pareto\nЗнайди глобальний максимум x*(1-x) для x від 0 до 1 з точністю 0,01?".encode()
        assert b"theorem extensionContinue" in requete("/formule", 200, continu)
        assert requete("/executer-formule", 200, continu) == b"1/2 | 1/4 133/512\n"
        requete("/executer-formule", 422, continu.replace(b"x*(1-x)", b"1/x"))
        lignes = Path("tests/fractions_liees.tsv").read_text(encoding="utf-8").splitlines()
        vente = next(l for l in lignes if "своєї землі" in l).split("\t")[1].encode()
        assert requete("/executer-formule", 200, b"?base\n" + vente) == b"90\n105\n"
        assert requete("/executer-formule", 200, b"?base non\n" + vente) == b"105\n"
        cadences = Path("tests/semaines.tsv").read_text(encoding="utf-8").splitlines()
        papier = next(l for l in cadences if not l.startswith("#")).split("\t")[2].encode()
        assert requete("/executer-formule", 200, b"?semaines\n" + papier) == b"240\n300\n"
        assert requete("/executer-formule", 200, b"?semaines 4\n" + papier) == b"240\n"
        requete("/executer-formule", 422, b"?semaines 4 240\n" + papier)
        lectures = Path("tests/hypotheses.tsv").read_text(encoding="utf-8").splitlines()
        charge = next(l for l in lectures if not l.startswith("#")).split("\t")[2].encode()
        assert requete("/executer-formule", 200, b"?lecture\n" + charge) == b"4\n3\n"
        assert requete("/executer-formule", 200, b"?lecture non\n" + charge) == b"3\n"
        requete("/executer-formule", 422, b"?lecture non 3\n" + charge)
        conditions = Path("tests/conditions.tsv").read_text(encoding="utf-8").splitlines()
        panier = next(l for l in conditions if not l.startswith("#")).split("\t")[1].encode()
        assert requete("/executer-formule", 200, b"?condition\n" + panier) == b"17\n"
        assert requete("/executer-formule", 200, b"?condition oui\n" + panier) == b"17\n"
        requete("/executer-formule", 422, b"?condition non\n" + panier)
        if requete("/", 200) != Path("demo/Atelier.html").read_bytes():
            raise RuntimeError("La page locale diffère de la page distribuée.")
        for nom, attendu in (("poeme", b"100\n1\n"), ("livres", b"75\n75\n"), ("lots", b"21\n21\n"), ("partage", b"8\n")):
            corps = Path(f"exemples/recits/{nom}.txt").read_bytes().split(b"\n", 1)[1]
            verifier(nom, corps, attendu)
        corps = Path("exemples/recits/lots.txt").read_bytes().split(b"\n", 1)[1]
        requete("/compiler", 403, corps, "http://origine.invalid")
        requete("/compiler", 400, b"abc\0")
        requete("/executer", 422, b"#eval 42")
        requete("/executer", 422, corps.replace(b"21.", b"22."))
        requete("/executer", 422, corps.replace(b"9 more.", b"8 more."))

        # L'atelier conserve l'unique évaluation produite pour une question.
        addition = "Скільки буде 1 + 1 .\nCombien font 1 + 1 ?\nWhat is 1 + 1?\n"
        lettres = "Скільки буде один плюс один?\nCombien font un plus un ?\nWhat is one plus one?\n"
        difference = addition.replace("1 + 1", "1 - 3")
        for nom, texte, attendu, evaluation in (
            ("addition", addition, b"2\n", b"#eval (1 + 1 : Nat)"),
            ("en lettres", lettres, b"2\n", b"#eval (1 + 1 : Nat)"),
            ("soustraction", difference, b"-2\n", b"#eval (1 - 3 : Int)"),
        ):
            source = verifier(nom, texte.encode(), attendu)
            if [ligne for ligne in source.splitlines() if ligne.startswith(b"#eval ")] != [evaluation]:
                raise RuntimeError(f"Évaluation inattendue pour {nom}.")

        # Une citation de code reste du texte, même au début d’une ligne.
        for texte, attendu in (("Кіт спить. Я читаю книжку.", b"5\n"),
                               ('"\n#eval 999', b"1\n")):
            brut = texte.encode()
            source = requete("/texte", 200, brut)
            if b"theorem restitution " not in source or b"\n#eval 999" in source:
                raise RuntimeError("Texte mal protégé dans le module.")
            if requete("/executer-texte", 200, brut) != attendu:
                raise RuntimeError("Décompte des mots incorrect.")
        requete("/texte", 403, b"abc", "http://origine.invalid")
        requete("/executer-texte", 422, b"a" * 16001)

        # Une mesure géométrique est contrôlée dans les trois langues.
        figure = ("Скільки кутів в прямокутній квартирі?\n"
                  "Combien de coins dans un rectangle ?\nHow many corners in a rectangle?\n")
        verifier("contour", figure.encode(), b"4\n")
        expression = "?ipv4 32\nЗмоделюй IPv4 з TTL 32.".encode()
        assert b"namespace IPv4" in requete("/formule", 200, expression)
        assert requete("/executer-formule", 200, expression) == b"31\n"
        requete("/formule", 422, "?ipv4 32\nЗмоделюй IPv6.".encode())
        exercice = "(a-3-4)*b\nЄ 16 яєць. По 2 гривні.".encode()
        code = requete("/formule", 200, exercice)
        assert b"theorem resultat : solution = 18" in code
        assert requete("/executer-formule", 200, exercice) == b"18\n"
        assert requete("/executer-formule", 200, b"a/b\n3 4") == b"3/4\n"
        assert requete("/executer-formule", 200, b"?libre a*b*c\n60 8") == b"480\n960\n"
        assert requete("/executer-formule", 200, b"?entier a/b\n39 10") == b"false\n"
        assert requete("/executer-formule", 200, b"?nul a-b\n2 2") == b"true\n"
        for nom, formule, attendu in (("groupes", "0 3 1 0 1 3", 3),
                                        ("support", "1 2 1 0 0 0", 2),
                                        ("volume", "2 1 1000 1000 0 0", 1)):
            texte = Path(f"exemples/recits/{nom}.txt").read_text().splitlines()[1]
            corps = f"?scene {formule}\n{texte}".encode()
            assert requete("/executer-formule", 200, corps) == f"{attendu}\n".encode()
            requete("/formule", 422, corps.replace(b" 0\n", b" 1\n") if nom != "groupes"
                    else corps.replace(b" 1 3\n", b" 1 4\n"))
        trajet = "?trajet 0 0 1 1\nКіт стрибнув з даху на підлогу. Скільки котів залишилось?".encode()
        assert requete("/executer-formule", 200, trajet) == b"0\n1\n1\n"
        requete("/formule", 422, trajet.replace(b" 1 1", b" 1 0"))
        regles = "?discours\nЯкщо Олена читає, то Петро спить. Олена читає. Чи спить Петро?"
        assert requete("/executer-formule", 200, regles.encode()) == "affirmé\n".encode()
        libre = "?discours\nВідношення. A r B. B r C. Якщо $x r $y і $y r $z, то $x r $z. Чи A r $хто?"
        assert requete("/executer-formule", 200, libre.encode()) == "$хто→B = affirmé / $хто→C = affirmé\n".encode()
        requete("/formule", 422, libre.replace("то $x", "то $w").encode())
        but = "?discours\nВідношення. A p B. A q B. C p D. C q D. E p F. Чи E q F?"
        proposition = "Якщо $x p $y, то $x q $y."
        assert proposition.encode() in requete("/formule", 200, but.encode())
        assert requete("/executer-formule", 200, but.encode()) == b"ouvert\n"
        assert requete("/executer-formule", 200, (but + " " + proposition).encode()) == "affirmé\n".encode()
        noms = "?discours\nРобот RX7 працює. Робот RX8 не працює. Хто працює?"
        assert requete("/executer-formule", 200, noms.encode()) == "робот rx7 = affirmé / робот rx8 = nié\n".encode()
        requete("/formule", 422, b"a/b\n1 0")
        requete("/formule", 422, b"a #eval 88\n1")
        requete("/executer", 422, figure.replace("corners", "vertices").encode())

        # Deux traductions identiques ne peuvent remplacer la question ukrainienne.
        desaccord = addition.replace("1 + 1 ?", "1 + 2 ?").replace("1 + 1?", "1 + 2?")
        requete("/compiler", 422, desaccord.encode())
        requete("/executer", 422, desaccord.encode())
    finally:
        serveur.terminate()

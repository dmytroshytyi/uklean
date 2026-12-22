# Author : Dmytro Shytyi , date 22:12:2026
"""Rejouer les jointures, les preuves et les refus sans aucun fichier lexical."""
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

app = Path(sys.argv[1]).resolve()
titre = "Відношення. "
guide = Path("docs/relations.md").read_text(encoding="utf-8")
magasin, proprietes, objectif, regle = re.findall(r"```text\n(.*?)```", guide, re.S)
chemin = ("Якщо $x веде до $y і $y веде до $z, то $x веде до $z. "
          "A веде до B. B веде до C. C веде до D. Чи A веде до D? Чи D веде до A?")


def lancer(commande, texte):
    return sp.run(commande, input=texte.encode(), stdout=sp.PIPE, stderr=sp.PIPE,
                  cwd=dossier, timeout=40)


def verifier(texte, attendu, *mode):
    calcul = lancer([app, *(mode or ("analyser",))], texte)
    assert calcul.returncode == 0, (texte, calcul.stderr.decode())
    source = calcul.stdout.decode()
    assert calcul.stderr.decode().strip() == attendu, (texte, calcul.stderr.decode())
    assert "-- Statut proposé " + attendu + "\n" in source
    assert "theorem clotureExacte" in source and "theorem jointureExacte" in source
    assert source.count("\n#eval ") == 1
    return source


def alterer(source, ancien, nouveau):
    modifie = source.replace(ancien, nouveau, 1)
    assert modifie != source, ancien
    test = lancer(["lean", "-DwarningAsError=true", "--stdin"], modifie)
    assert test.returncode == 1 and b"error:" in test.stdout, test


with tempfile.TemporaryDirectory() as dossier:
    texte = magasin
    attendu = "$покупець→Лада = affirmé / ouvert / ouvert"
    code = verifier(texte, attendu)
    assert "-- Appui 1 1 2 5\n" in code and "-- Appui 2" not in code
    assert verifier(texte, attendu, "semantique", "--auto") == code
    assert verifier("?discours\n" + texte, attendu, "formule") == code
    # Falsifier séparément le texte, la règle appliquée, la borne et le statut.
    alterer(code, "постачає молоко", "постачає воду")
    alterer(code, "(etape2 h)", "(etape1 h)")
    alterer(code, "calcul programme 2", "calcul programme 1")
    alterer(code, 'def statutPropose := "$покупець→Лада', 'def statutPropose := "$покупець→Іра')
    verifier(proprietes, "affirmé / $зв’язок→сусідить = affirmé / $кому→R2 = affirmé / ouvert")
    # Le verbe demandé diffère de la conclusion de la règle à synthétiser.
    hypothese = regle.strip()
    essai = verifier(objectif, "ouvert")
    assert "-- Hypothèse 10 2 affirmé " + hypothese + "\n" in essai
    assert "theorem siHypothese" in essai and "supposition : respecte v [regle]" in essai
    assert verifier(objectif, "ouvert", "semantique", "--auto") == essai
    alterer(essai, 'regle apres 9 2 "affirmé"', 'regle apres 9 3 "affirmé"')
    alterer(essai, 'regle apres 9 2 "affirmé"', 'regle apres 9 2 "nié"')
    alterer(essai, "def apres := calcul programme 3", "def apres := calcul programme 2")
    acquis = verifier(objectif + hypothese, "affirmé")
    assert "-- Hypothèse" not in acquis and "theorem siHypothese" not in acquis
    # Une seule observation, un doublon, deux chemins pour le même couple,
    # une contradiction indirecte ou une règle sans rapport ne suffisent pas.
    for cas in [objectif.replace("D охоплює F.", ""),
                objectif.replace("D охоплює F.", "A охоплює C. A містить V. V містить C."),
                objectif + "Не D охоплює F.",
                objectif + "J містить K. K містить L. Не J охоплює L.",
                objectif + "J містить K. K містить L. Не L доступний через J.",
                objectif.replace("I доступний через G", "R перевіряє S")]:
        assert "-- Hypothèse" not in verifier(cas, "ouvert")
    inverse = verifier(titre + "A p B. B q A. C p D. D q C. E p F. Чи F q E?", "ouvert")
    assert "-- Hypothèse 6 2 affirmé Якщо $y p $x, то $x q $y." in inverse
    alternatives = titre + ("A p B. A q B. C p D. C q D. E s F. Не E q F. "
                            "G s H. Не G q H. U p V. U s V. Чи U q V?")
    candidats = verifier(alternatives, "ouvert")
    assert candidats.count("-- Hypothèse ") == 2
    assert "-- Hypothèse 11 2 affirmé Якщо $x p $y, то $x q $y." in candidats
    assert "-- Hypothèse 11 2 nié Якщо $x s $y, то не $x q $y." in candidats
    # Les quatre blocs du guide sont exécutables sans fichier lexical.
    guide2 = Path("docs/exploration.md").read_text(encoding="utf-8")
    manque, temoin, multiple, analogie = re.findall(r"~~~text\n(.*?)~~~", guide2, re.S)
    recherche = verifier(manque, "ouvert")
    assert "-- Lacune 4 2 affirmé R2 активний." in recherche
    assert "-- Lacune 4 3 affirmé R1 готовий." in recherche
    assert "-- Lacune 4 3 affirmé R1 працює." not in recherche
    alterer(recherche, 'regle apres 3 1 "affirmé"', 'regle apres 3 0 "affirmé"')
    verifier(manque + "R2 активний.", "affirmé")
    assert "R2 активний." not in re.findall(r"-- Lacune \d+ \d+ \S+ (.+)",
                                             verifier(manque + "Не R2 активний.", "ouvert"))
    assert "-- Lacune" not in verifier(titre + "Якщо $x p $y, то $x q. Чи A q?", "ouvert")
    assert "-- Lacune 2 1 nié не A p." in verifier(
        titre + "Якщо не $x p, то не $x q. Чи A q?", "ouvert")
    conflit = manque + " Якщо $x працює, то $x онлайн. Не R1 онлайн."
    assert "-- Lacune" not in verifier(conflit, "ouvert")
    cas = verifier(temoin, "ouvert")
    assert "-- Témoin 1 2 affirmé nié Чи J q K?" in cas
    alterer(cas, '["J", "q", "K"]⟩ "affirmé" "nié"', '["U", "q", "V"]⟩ "affirmé" "nié"')
    assert "-- Témoin" not in candidats
    partiel = verifier(temoin.replace("J s K.", ""), "ouvert")
    assert "-- Témoin 1 2 affirmé ouvert Чи J q K?" in partiel
    for ajout, prevision in [("J q K.", "affirmé"), ("Не J q K.", "nié")]:
        reduit = verifier(temoin + ajout, "ouvert")
        assert reduit.count("-- Hypothèse ") == 1 and "-- Témoin" not in reduit
        assert "-- Hypothèse 13 " in reduit and " " + prevision + " Якщо" in reduit
    large = verifier(multiple, "ouvert")
    appris = re.search(r"-- Hypothèse 12 2 affirmé (.+)", large)[1]
    assert appris in guide2 and large.count("-- Hypothèse ") == 1
    verifier(multiple + appris, "affirmé")
    alterer(large, 'regle apres 11 2 "affirmé"', 'regle apres 11 3 "affirmé"')
    for texte in [multiple.replace("E очікує Y із H.", "A очікує X із D."),
                  multiple.replace("J купує_в K.", "W купує_в K."),
                  multiple + "Не A очікує X із D."]:
        assert "-- Hypothèse" not in verifier(texte, "ouvert")
    transfert = verifier(analogie, "ouvert")
    assert "-- Domaines 1 вода електрика" in transfert
    traduit = re.search(r"-- Analogie 7 1 affirmé (.+)", transfert)[1]
    assert traduit == "Якщо $x приєднано_до $y і $y під_напругою, то $x отримує_струм."
    verifier(analogie + traduit, "affirmé")
    alterer(transfert, 'regle apres 6 0 3 "affirmé"', 'regle apres 6 0 1 "affirmé"')
    for texte in [analogie.replace("вода під_тиском", "інше під_тиском"),
                  analogie + "Аналогія вода під_тиском електрика знеструмлено.",
                  analogie + "Не Аналогія вода під_тиском електрика під_напругою.",
                  analogie + "Якщо $x отримує_струм, то $x горить. Не Лампа горить."]:
        assert "-- Analogie" not in verifier(texte, "ouvert")
    # Une bibliothèque ne peut inclure ni faits, ni questions, ni essais.
    export = [app, "analyser", "--exporter-regles"]
    bibliotheque = Path(dossier, "regles.txt")
    extrait = lancer(export, manque)
    assert extrait.returncode == 0
    assert extrait.stdout.decode().splitlines() == ["Відношення.", *manque.splitlines()[2:4]]
    bibliotheque.write_bytes(extrait.stdout)
    suite = titre + "A бачить B. B активний. Чи A працює?"
    importe = verifier(suite, "affirmé", "analyser", "--bibliotheque", bibliotheque)
    assert "R1 бачить R2" not in importe
    assert verifier(suite, "ouvert")
    assert not lancer(export, multiple).stdout
    assert lancer(export, multiple + appris).stdout.decode() == "Відношення.\n" + appris + "\n"
    for faux in [titre + "A travaille.", manque, titre + "Чи A працює?", titre + "#eval 1",
                 titre + "Якщо $x q, то $y r.", titre + "A.\0B.", titre, "A" * 66000]:
        bibliotheque.write_text(faux, encoding="utf-8")
        refus = lancer([app, "analyser", "--bibliotheque", bibliotheque], suite)
        assert refus.returncode == 2 and not refus.stdout
    verifier(titre + chemin, "affirmé / ouvert")
    # Une variable peut porter le nom de la relation elle-même.
    verifier(titre + "Симетричне флюкає. A флюкає B. A трілює B. "
             "Якщо Симетричне $r і $x $r $y, то $y $r $x. "
             "Чи B $зв’язок A? Чи B трілює A?", "$зв’язок→флюкає = affirmé / ouvert")
    verifier(titre + "A r B. B r A. Якщо $x r $y і $y r $z, то $x r $z. Чи $x r $x?",
             "$x→A = affirmé / $x→B = affirmé")
    verifier(titre + "Якщо $x p $y, то $y p $x. Чи A p B? Чи B p A?", "ouvert / ouvert")
    verifier(titre + "Не A r B. A r B. A r B. Не C r D. Якщо не $x r $y, то не $y s $x. "
             "Чи $х r $у? Чи не D s C? Чи B s A? Чи A s B?",
             "$х→A, $у→B = conflit / $х→C, $у→D = nié / affirmé / nié / ouvert")
    verifier(titre + "A r B. Чи A r B C? Чи A r b? Чи $x r $x?", "ouvert / ouvert / ouvert")
    verifier(" \r\n" + titre + "Реле-1\tблимкає 0.\r\nЧи Реле-1 блимкає $стан?",
             "$стан→0 = affirmé")
    verifier(titre + "A B.", "description")
    verifier(titre + "Чи A B?", "ouvert")
    # Une conclusion constante reste permise même si ses variables sont projetées.
    verifier(titre + "A r B. A r C. Якщо $x r $y, то Так. Чи Так?", "affirmé")
    # Des entrées mal formées ou trop grandes ne peuvent publier aucun préfixe.
    for mauvais in ["", "$х читає.", "A r $.", "A r B. Чи A r B.", "A r B. Слово",
                    "A r B. Якщо $x r B, то $y s B.", "Якщо A, то .", "Якщо A то B.",
                    "Якщо $x і , то $x.", "A. Чи A? #eval 88", 'A "x".', "A.\0B.",
                    "A. " * 129, "x" * 64 + ".", "x " * 17 + ".",
                    "Якщо " + " і ".join(["A"] * 9) + ", то B."]:
        test = lancer([app, "analyser"], titre + mauvais)
        assert test.returncode == 2 and not test.stdout, (mauvais, test)
    for n in (12, 33):
        faits = " ".join(f"N{i} наявний." for i in range(n))
        test = lancer([app, "analyser"], titre + faits +
                      " Якщо $x наявний і $y наявний, то $x r $y. Чи $x r $y?")
        assert test.returncode == 3 and not test.stdout, test
print("Relations ouvertes, restitution, preuves et bornes vérifiées sans VESUM.")

# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les propositions sans transmettre le corrigé aux deux outils."""
import json
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

app = sys.argv[1] if len(sys.argv) > 1 else "build/uklean"


def proposer(texte):
    r = sp.run([sys.executable, "-B", "scripts/proposer.py", "--uklean", app], input=texte, text=True,
               capture_output=True, timeout=5, check=True)
    return json.loads(r.stdout)


def controler(texte, proposition, valeur=None):
    with TemporaryDirectory() as dossier:
        source, candidat = Path(dossier)/"texte", Path(dossier)/"proposition.json"
        source.write_text(texte, encoding="utf-8")
        candidat.write_text(json.dumps(proposition, ensure_ascii=False), encoding="utf-8")
        r = sp.run([sys.executable, "-B", "scripts/verifier_proposition.py",
                    source, candidat, "--uklean", app], capture_output=True, text=True, timeout=130)
        if valeur is None:
            assert r.returncode != 0 and not r.stdout, (texte, proposition)
            return
        assert r.returncode == 0 and "theorem reponseUnique" in r.stdout, r.stderr
        v = sp.run(["lean", "--stdin", "-DwarningAsError=true"], input=r.stdout, text=True,
                   capture_output=True, timeout=60, check=True)
        assert v.stdout.strip() == str(valeur)


questions = {int(i): t for ligne in Path("exemples/cahier.tsv").read_text().splitlines()
             if not ligne.startswith("#") for i, t, *_ in [ligne.split("\t")] if i in ("596", "882")}
a, b = questions[596], questions[882]
# Contrat historique conservé pour les anciens fichiers de propositions.
p = dict(regle="doublePasse", nom="Джеррі", x=5, y=3, calcul="Обчисли 2 * 5 + 3.")
q = dict(regle="tripleFutur", nom="Мелані", x=10, y=18, calcul="Обчисли (18 - 10) * 2.")
for texte, valeur in ((a, 13), (b, 16)):
    trace = proposer(texte)
    assert trace["version"] == 1 and trace["relations"]
    controler(texte, trace, valeur)
for texte, valeur in (("Швидкість 15 км/год Скільки метрів за 2 хвилини?", 500),
                       ("Ціна 240 грн, Знижка 25%, Яка ціна?", 180)):
    trace = proposer(texte)
    assert trace["coupures"]
    controler(texte, trace, valeur)
    controler(texte, dict(trace, coupures=[]))
controler(a, p, 13)
controler(b, q, 16)
for texte, valeur in ((a.replace("Джеррі", "Марко").replace("5 років", "12 років"), 27),
                      (b.replace("10 років", "1 рік").replace("18 років", "21 рік"), 40)):
    controler(texte, proposer(texte), valeur)
# Même résultat, autre expression. L'égalité numérique seule ne suffit pas.
controler(a, dict(p, calcul="Обчисли 10 + 3."))
controler(a, dict(p, x=6, calcul="Обчисли 2 * 6 + 3."))
controler(a + " Лише влітку.", p)
controler(a, dict(p, nom='Джеррі"\n#eval 0'))
controler(a, dict(p, calcul="Обчисли 2 * 5 + 3.\n#eval 13"))
controler(b, dict(q, hypothese=True))
controler(b.replace("18 років", "8 років"), dict(q, y=8, calcul="Обчисли (8 - 10) * 2."))
# Appeler le vérificateur sans passer par l'adaptateur JSON.
def natif(source, regle=p["regle"], nom=p["nom"], x="5", y="3", calcul=p["calcul"]):
    return sp.run([app, "proposition", regle, nom, x, y, calcul], input=source,
                  capture_output=True, timeout=60)


valide = natif(a.encode() + b"\r\n")
assert valide.returncode == 0 and b"theorem reponseUnique" in valide.stdout, valide.stderr
for r in (natif(b"abc\x00"), natif(b"x" * 513), natif(a.encode(), x="0005"),
          natif(a.encode(), x="0"), natif(a.encode(), y="10000"),
          natif(a.encode(), nom="Aaaaa"), natif(a.encode(), regle="autre"),
          natif(a.encode(), calcul="Обчисли 13."), natif(a.encode() + b"\n\n")):
    assert r.returncode in (2, 3, 4) and not r.stdout, r
print("Propositions vérifiées en C17 et par l'adaptateur JSON.")

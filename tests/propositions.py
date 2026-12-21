# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les propositions sans transmettre le corrigé aux deux outils."""
import json
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

app = sys.argv[1] if len(sys.argv) > 1 else "build/uklean"


def proposer(texte):
    r = sp.run([sys.executable, "-B", "scripts/proposer.py"], input=texte, text=True,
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
p, q = proposer(a), proposer(b)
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
print("Deux questions du cahier, deux variantes et sept propositions refusées.")

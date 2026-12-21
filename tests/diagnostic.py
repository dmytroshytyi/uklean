# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les 1 319 questions et vérifier les contrôles du comparateur."""
from io import StringIO
from contextlib import redirect_stdout, redirect_stderr
from pathlib import Path
import sys

sys.path.insert(0, "scripts")
from diagnostic import RAPPORT, charger, comparer, rapport

lignes = charger()
initial = {i: statut for i, statut, *_ in (l.split("\t") for l in
           RAPPORT.read_text(encoding="utf-8").splitlines() if not l.startswith("#"))}
assert len(initial) == 786
bilan = [dict(id=int(i), statut=initial.get(i, "exact"), indices=[]) for i, *_ in lignes]
sortie = StringIO()
with redirect_stdout(sortie), redirect_stderr(StringIO()):
    rapport(Path(sys.argv[1]), lignes, bilan)
    def cas(s):
        return [dict(id=1, attendu=5, obtenu=5 if s == "exact" else 3, statut=s)]
    assert not comparer(cas("refus"), cas("exact"))
    assert comparer(cas("refus"), cas("erreur"))
    assert comparer(cas("exact"), cas("texte"))
traces = [l.split("\t") for l in sortie.getvalue().splitlines() if not l.startswith("#")]
assert [int(r[0]) for r in traces] == sorted(map(int, initial))
assert all(len(r) == 14 and r[2] != "?" and r[5] and r[12] for r in traces)

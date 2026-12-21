# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les frontières de la grammaire et la vérification Lean."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

texte = "Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів."
autre = texte.replace("від 2 до", "від 3 до")


def produire(option, source=texte, valide=True):
    args = ["semantique", "--auto"] if option == "auto" else ["politique", option]
    r = run(["build/uklean", *args], input=source, text=True, capture_output=True, timeout=60)
    if valide:
        assert r.returncode == 0 and r.stdout, (option, r.stderr)
    else:
        assert r.returncode in (2, 3) and not r.stdout, (option, r.stdout)
    return r.stdout


def lean(module, valide=True):
    r = run(["lean", "--stdin", "-DwarningAsError=true"], input=module,
            text=True, capture_output=True, timeout=60)
    assert (r.returncode == 0) == valide, (r.stdout, r.stderr)
    return r.stdout


formes = produire("traduire").splitlines()
assert len(formes) == 4 and formes[0] == texte
for phrase in formes:
    assert produire("traduire", phrase + "\r\n").splitlines() == formes
    produire("traduire", phrase + "\n#eval 0", False)
for faute in ("", "256", "002", "-1", "42949672960", "٢"):
    produire("lean", texte.replace("від 2 до", f"від {faute} до"), False)
produire("lean", texte.replace("1500", "19"), False)
produire("lean", texte + "\0", False)
module = produire("lean")
assert produire("auto") == module
assert formes[3] in module
assert lean(module).replace('"', "").splitlines() == formes[:3]
print("Lectures ukrainienne, française, anglaise et Lean vérifiées.")

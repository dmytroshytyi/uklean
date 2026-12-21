# Author : Dmytro Shytyi , date 21:12:2026
"""Contrôler les lectures des inclusions et les refus sans sortie."""
from pathlib import Path
import subprocess as sp
import sys


def compiler(source, code=0, motif="", options=()):
    r = sp.run([sys.argv[1], "ancrage", *options], input=source.encode(),
               capture_output=True, timeout=60)
    if r.returncode != code or (code and r.stdout) or motif.encode() not in r.stderr:
        raise RuntimeError(f"Code attendu {code}, reçu {r.returncode}. {r.stderr!r}")
    return r.stdout


def arbres(module):
    return [l for l in module.splitlines() if b" : Regle := " in l]


textes = {p.stem: p.read_text(encoding="utf-8") for p in Path("exemples/ancrage").glob("*.txt")}
attendus = {
    "chateau": ("chateau", "batiment", "construction"),
    "serrure": ("serrure", "mecanisme", "objet"),
    "poisson": ("poisson", "animal", "vivant"),
    "appareil": ("instrument", "appareil", "objet"),
    "paquet": ("paquet", "message", "objet"),
}
modules = {}
for nom, (a, b, c) in attendus.items():
    module = compiler(textes[nom])
    modules[nom] = module
    for langue in ("uk", "fr", "en"):
        ligne = f"def {langue} : Regle := ((.{a}, .{b}), (.{b}, .{c}), (.{a}, .{c}))"
        if ligne.encode() not in module.splitlines():
            raise RuntimeError(f"Inclusions incorrectes en {langue} pour {nom}.")
    if b"theorem valide" not in module or b"axiom " in module or b"sorry" in module:
        raise RuntimeError("Preuve absente ou incomplète.")

s = textes["serrure"]
compiler(s.replace("дверний ", "", 1), 3, "Deux sens")
compiler(s.replace("дверний", "дверним", 1), 3, "accord")
compiler(s.replace("механізмом", "механізм"), 3, "accord")
compiler(s.replace("door lock", "feudal castle"), 3, "Désaccord")
compiler(s.replace("serrure de porte", "instrument"), 3, "Désaccord")
compiler(s.replace("дверний замок", "невідомий"), 3, "inconnue")
compiler(s + "autre\n", 2)
compiler(s, 5, options=("--vesum", "/dev/null"))

p = textes["poisson"]
compiler(p.replace("кожна", "кожен", 1), 3, "accord")
autre = p.replace("кожна риба є твариною", "твариною є кожна риба")
if arbres(compiler(autre)) != arbres(modules["poisson"]):
    raise RuntimeError("Le déplacement de l'attribut a changé le sens.")

# La preuve doit lier le texte original aux classes, y compris le qualificatif.
for avant, apres, preuve in (("дверний", "феодальний", "lectureUK"),
                             ("serrure de porte", "instrument", "lectureFR"),
                             ("door lock", "device", "lectureEN")):
    source = modules["serrure"].decode().splitlines()
    for i, ligne in enumerate(source):
        if ligne.startswith("def source") and avant in ligne:
            source[i] = ligne.replace(avant, apres, 1)
    r = sp.run(["lean", "--stdin", "-DwarningAsError=true"], input="\n".join(source),
               capture_output=True, text=True, timeout=60)
    if r.returncode != 1 or "error:" not in r.stdout or "decide" not in r.stdout:
        raise RuntimeError(f"Altération non détectée par {preuve}.")

# Les trois lectures concordent, mais aucune hypothèse ne relie le poisson à un objet.
faux = p.replace("риба є істотою", "риба є предметом")
faux = faux.replace("poisson est un être vivant", "poisson est un objet")
compiler(faux.replace("fish is a living being", "fish is an object"), 4, "Vérification Lean")
print("Cinq triplets, une inversion, trois altérations et onze refus vérifiés.")

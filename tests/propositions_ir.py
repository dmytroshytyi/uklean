# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les propositions et altérer une seule propriété à la fois."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path


def lancer(texte, *arguments, accepter=True):
    p = subprocess.run([sys.argv[1], *arguments], input=texte, capture_output=True)
    if accepter:
        assert not p.returncode and p.stdout, (arguments, texte, p.stderr)
    else:
        assert p.returncode == 2 and not p.stdout, (arguments, texte, p)
    return p.stdout


with tempfile.TemporaryDirectory() as dossier:
    trace = Path(dossier) / "trace.json"

    def verifier(texte, contenu, accepter=False):
        trace.write_bytes(contenu)
        module = lancer(texte, "proposition", trace, accepter=accepter)
        if accepter:
            assert b"theorem reponseUnique" in module
            if not json.loads(contenu)["coupures"]:
                assert module == lancer(texte, "registre")

    lignes = Path("tests/registre.tsv").read_bytes().splitlines()[1:]
    for ligne in lignes:
        attendu, texte = ligne.split(b"\t")
        if attendu == b"REFUS":
            lancer(texte, "proposer", accepter=False)
            continue
        donnees = json.loads(lancer(texte, "proposer"))
        assert bytes.fromhex(donnees["source"]) == texte
        for cle in ("etapes", "calculs", "etats", "relations"):
            for e in donnees[cle]:
                assert 0 <= e["debut"] < e["fin"] <= len(texte)
                texte[e["debut"]:e["fin"]].decode()
        verifier(texte, json.dumps(donnees, indent=1).encode(), True)
        if donnees["relations"]:
            donnees["relations"][0]["x"] = 0
            verifier(texte, json.dumps(donnees).encode())

    texte = lignes[0].split(b"\t")[1]
    normal = lancer(texte, "proposer")
    for cle, indice, champ in [
        ("etapes", 2, "agent"), ("etapes", 2, "autre"), ("etapes", 2, "action"),
        ("calculs", 0, "n"), ("calculs", 0, "d"), ("calculs", 0, "dim"),
        ("calculs", 0, "debut"), ("calculs", 0, "fin"), ("calculs", -1, "b"),
        ("etats", -1, "version"), ("etats", -1, "valeur"),
    ]:
        modifie = json.loads(normal)
        modifie[cle][indice][champ] = 9999
        verifier(texte, json.dumps(modifie).encode())
    for invalide in (normal + b"\0", normal + b"{}", normal[:-2],
                     normal.replace(b'"cible":', b'"cible":1,"cible":'),
                     normal.replace(b'"agent"', b'"ag ent"'),
                     normal.replace(b'"version":1', b'"version":01'),
                     b" " * 131072):
        verifier(texte, invalide)
    verifier(texte + b"\n", normal)
    verifier(texte.replace(b"12", b"13"), normal)
    libre = texte.replace(b". ", b" ")
    coupures = [i - j for j, i in enumerate(k for k, x in enumerate(texte) if x == 46)]
    lancer(libre, "proposer", accepter=False)
    candidat = lancer(libre, "proposer", *map(str, coupures))
    verifier(libre, candidat, True)
    for indices in (["0"], ["1"], ["2"], ["9000"], ["-1"], [str(coupures[0])] * 2):
        lancer(libre, "proposer", *indices, accepter=False)
    lancer(libre.replace(b"12", b"12\0"), "proposer", accepter=False)
print("Registre, ancrages, coupures et altérations contrôlés.")

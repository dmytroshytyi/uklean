# Author : Dmytro Shytyi , date 23:12:2026
"""Découverte, transfert, vérification indépendante et refus sans réseau."""
import gzip
import hashlib
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import tempfile

UKLEAN = sys.argv[1]
PAPIER = r"\[ f(x,y) = 100(y-x^{2})^2 + (1-x)^2. \]"
NOUVEAU = "Знайди глобальний мінімум 7*(b-a^2)^2+(2-a)^2 для a від -3 до 4 і b від -3 до 6?"
INVERSE = NOUVEAU.replace("a від -3 до 4 і b від -3 до 6", "b від -3 до 6 і a від -3 до 4")
DEPART = INVERSE.replace("7*", "100*").replace("2-a", "1-a").replace("до 6", "до 4")


def lancer(cmd, entree="", code=0, env=None):
    p = subprocess.run(cmd, input=entree, text=True, capture_output=True, timeout=70, env=env)
    assert p.returncode == code, (cmd, entree, p.returncode, p.stderr[-2000:])
    if code:
        assert not p.stdout
    return p


def essais(p):
    return int(re.search(r"Essais (\d+)", p.stderr)[1])


with tempfile.TemporaryDirectory() as dossier:
    base = Path(dossier)
    mem = base / "memoire"
    cli = [UKLEAN, "apprendre", "--memoire", mem]
    rejouer = [UKLEAN, "semantique", "--auto", "--memoire", mem, "--rejouer"]
    lancer(rejouer, NOUVEAU, 3)
    lancer(cli, NOUVEAU, 4, dict(os.environ, PATH=dossier))
    lancer(cli + ["--exact"], "Знайди глобальний мінімум 1/x для x від -1 до 1?", 3)
    lancer(cli + ["--source", "a\nb"], NOUVEAU, 2)
    assert not mem.exists()

    fichier = base / "source.tar.gz"
    importer = [sys.executable, "-B", "scripts/apprendre_arxiv.py", "--uklean", UKLEAN,
                "--memoire", mem, "--fichier", fichier, "--borne", "x=-3:4", "--borne", "y=-3:6"]
    for faux in [PAPIER + "\n" + PAPIER, PAPIER.replace("100", r"\input{a}"),
                 PAPIER.replace("100", "3*z+100"), PAPIER.replace("100", "1/2"),
                 PAPIER.replace("100", "x"), PAPIER + r"\[", "f(x,y)=x^2 + y; import Std"]:
        fichier.write_text(faux)
        lancer(importer + ["--sens", "min"], code=2)
    fichier.write_text(r"\[f(x,y)=x^2+1\]")
    lancer(importer + ["--sens", "zero"], code=3)
    assert not mem.exists()

    # Cas bidimensionnel de la section III.2 de arXiv:1705.10822.
    with tarfile.open(fichier, "w:gz") as archive:
        contenu = PAPIER.encode()
        membre = tarfile.TarInfo("article.tex")
        membre.size = len(contenu)
        archive.addfile(membre, io.BytesIO(contenu))
    article = lancer(importer + ["--arxiv", "1705.10822", "--sens", "min"])
    assert "Procédure apprise" in article.stderr and "1 1 | 0 0" in article.stderr
    assert "theorem variation" in article.stdout and "theorem optimumExact" in article.stdout
    assert "def majorant : Rat := 34208" in article.stdout
    chemin, = mem.iterdir()
    initial = chemin.read_bytes()
    assert mem.stat().st_mode & 0o777 == 0o700 and chemin.stat().st_mode & 0o777 == 0o600
    assert hashlib.sha256(fichier.read_bytes()).hexdigest().encode() in initial
    assert hashlib.sha256(article.stdout.encode()).hexdigest().encode() in initial
    assert b"Z0:9 Z1:5" in initial
    transfert = lancer(rejouer, NOUVEAU)
    assert "2 4 | 0 0" in transfert.stderr and "réutilisée" in transfert.stderr
    assert "def majorant : Rat := 2404" in transfert.stdout
    lancer(rejouer, NOUVEAU.replace("до 6", "до 1"), 3)
    assert chemin.read_bytes() == initial
    # Une borne arbitraire, même dans un certificat autrement intact, doit échouer.
    faux = transfert.stdout.replace("def majorant : Rat := 2404", "def majorant : Rat := 0")
    controle = subprocess.run(["lean", "--stdin"], input=faux, text=True, capture_output=True, timeout=60)
    assert controle.returncode != 0 and "error" in controle.stdout
    chemin.write_bytes(initial[:-3] + b"6\n")
    lancer(cli, NOUVEAU, 5)
    chemin.write_bytes(initial)
    assert lancer(cli, NOUVEAU).stdout == transfert.stdout
    assert b" 2 2 2 Z0:9 Z1:5" in chemin.read_bytes()
    fichier.write_bytes(gzip.compress(rb"\[f(x,y)=y-x^2\] \[g(x,y)=2-x\]"))
    racine = lancer(importer + ["--sens", "zero", "--fonction", "f", "--fonction", "g"])
    assert "2 4 | 0 0" in racine.stderr and "theorem residuNul" in racine.stdout

    # Les axes sont maintenant présentés dans l'ordre inverse. Mesurer
    # l'effort avec et sans apprentissage sur exactement la même question.
    froid = lancer([UKLEAN, "apprendre", "--memoire", base / "temoin"], INVERSE)
    lancer(rejouer, INVERSE, 3)
    lancer(cli, DEPART)
    chaud = lancer(rejouer, INVERSE)
    assert essais(froid) > essais(chaud) == 2 and froid.stdout == chaud.stdout
    print(f"Transfert vérifié, {essais(froid)} essais puis {essais(chaud)}.")

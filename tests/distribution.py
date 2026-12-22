# Author : Dmytro Shytyi , date 22:12:2026
"""Exécuter le fichier livré depuis un dossier sans dépôt ni outils dans PATH."""
from http.client import HTTPConnection
from pathlib import Path
import shutil
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

don = "В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?"
politique = "Прийняти пакет IPv4, якщо TTL від 2 до 255 і довжина від 20 до 1500 байтів."


def lancer(*args, texte="", code=0):
    p = sp.run([app, *args], input=texte, env=env, cwd=base, encoding="utf-8",
               capture_output=True, timeout=100)
    if p.returncode != code:
        raise RuntimeError(f"{args} a renvoyé {p.returncode}. {p.stderr}")
    return p.stdout


def atelier():
    with sp.Popen([app, "atelier"], env=env, cwd=base, stderr=sp.PIPE) as serveur:
        try:
            assert b"127.0.0.1:8765/" in serveur.stderr.readline()
            for route, corps, attendu in [
                ("/", None, Path("demo/Atelier.html").read_bytes()),
                ("/executer-formule", ("?don\n" + don).encode(), b"17\n"),
            ]:
                c = HTTPConnection("127.0.0.1", 8765, timeout=90)
                try:
                    c.request("GET" if corps is None else "POST", route, corps,
                              {"Content-Type": "text/plain;charset=UTF-8",
                               "Origin": "http://127.0.0.1:8765"})
                    reponse = c.getresponse()
                    assert reponse.status == 200 and reponse.read() == attendu
                finally:
                    c.close()
        finally:
            serveur.terminate()


if not __debug__:
    raise RuntimeError("Les contrôles doivent rester actifs.")
with TemporaryDirectory() as dossier:
    base = Path(dossier).resolve()
    app = base / "uklean"
    shutil.copy(sys.argv[1], app)
    cache = base / "cache privé"
    env = dict(PATH="", HOME=str(base), XDG_CACHE_HOME=str(cache), LC_ALL="C")
    assert Path("distribution/version").read_text().splitlines()[-1] in lancer("--version")
    assert "atelier" in lancer("--help") and not cache.exists()
    module = lancer("semantique", "--auto", texte=don)
    assert "theorem lecture" in module
    certificat = base / "preuve locale.lean"
    certificat.write_text(module, encoding="utf-8")
    assert lancer("don", "verifier", certificat.name, texte=don) == "17\n"
    certificat.write_text(module + "#eval 17\n", encoding="utf-8")
    assert not lancer("don", "verifier", certificat.name, texte=don, code=3)
    assert "theorem certificat" in lancer(texte=Path("exemples/transitivite.txt").read_text())
    assert "uklean_accepte" in lancer("politique", "c-verifie", texte=politique)
    automate = Path("exemples/recits/automate.txt").read_text()
    assert "uklean_transition" in lancer("automate", "c-verifie", texte=automate)
    assert "CC BY-NC-SA 4.0" in lancer("--licences")
    atelier()
    # La seconde exécution reprend le cache complet sans réinstallation.
    racine, = (cache / "uklean").iterdir()
    assert (racine / "bin/lean").is_file()
    assert not (base / "build").exists()
    (racine / "bin/lean").rename(racine / "bin/absent")
    assert not lancer("semantique", "--auto", texte=don, code=4)
    autre = base / "autre"
    autre.mkdir()
    (autre / "uklean").symlink_to(cache / "uklean", target_is_directory=True)
    env["XDG_CACHE_HOME"] = str(autre)
    assert not lancer("--licences", code=5)
print("Démarrage isolé, preuves, chemins relatifs, C17, atelier et refus vérifiés.")

# Author : Dmytro Shytyi , date 20:12:2026
"""Rejouer les requêtes de la page avec le compilateur et Lean installés."""
from http.client import HTTPConnection
from pathlib import Path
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


with sp.Popen(["build/atelier"], stderr=sp.PIPE) as serveur:
    try:
        if b"127.0.0.1:8765/" not in serveur.stderr.readline():
            raise RuntimeError("Atelier indisponible. Vérifier le port local 8765.")
        if requete("/", 200) != Path("demo/Atelier.html").read_bytes():
            raise RuntimeError("La page locale diffère de la page distribuée.")
        for nom, attendu in (("poeme", b"100\n1\n"), ("livres", b"75\n75\n"), ("lots", b"21\n21\n")):
            corps = Path(f"exemples/recits/{nom}.txt").read_bytes().split(b"\n", 1)[1]
            source = requete("/compiler", 200, corps)
            resultat = requete("/executer", 200, corps)
            controle = sp.check_output(["lean", "--stdin", "-DwarningAsError=true"],
                                       input=source, timeout=60)
            if resultat != controle or resultat != attendu:
                raise RuntimeError(f"Exécution différente du code affiché pour {nom}.")
            print(nom, *resultat.decode().split())
        requete("/compiler", 403, corps, "http://origine.invalid")
        requete("/compiler", 400, b"abc\0")
        requete("/executer", 422, b"#eval 42")
        requete("/executer", 422, corps.replace(b"21.", b"22."))
        requete("/executer", 422, corps.replace(b"9 more.", b"8 more."))
    finally:
        serveur.terminate()

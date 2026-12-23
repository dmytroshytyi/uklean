# Author : Dmytro Shytyi , date 23:12:2026
"""Isoler une définition mathématique, sans exécuter le document TeX."""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import urllib.request
import zlib

LIMITE = 8 * 1024 * 1024
ID = r"[0-9]{4}\.[0-9]{4,5}(?:v[1-9][0-9]{0,3})?"
NOMBRE = r"-?[0-9]{1,18}(?:\.[0-9]{1,15})?"
DELIMITEURS = {
    "$": "$", "$$": "$$", r"\[": r"\]", r"\(": r"\)",
    r"\begin{equation}": r"\end{equation}",
    r"\begin{equation*}": r"\end{equation*}",
    r"\begin{displaymath}": r"\end{displaymath}",
}
OUVERTURE = re.compile("|".join(map(re.escape, sorted(DELIMITEURS, key=len, reverse=True))))


class SansRedirection(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def lire(flux):
    data = flux.read(LIMITE + 1)
    if not data or len(data) > LIMITE:
        raise ValueError("Source vide ou trop volumineuse.")
    return data


def recevoir(fichier, identifiant):
    if identifiant and not re.fullmatch(ID, identifiant):
        raise ValueError("Identifiant arXiv invalide.")
    if fichier:
        with fichier.open("rb") as flux:
            return lire(flux)
    if not identifiant:
        raise ValueError("Indiquer --fichier ou --arxiv.")
    client = urllib.request.build_opener(SansRedirection())
    url = "https://arxiv.org/e-print/" + identifiant
    with client.open(url, timeout=15) as flux:
        if flux.status != 200:
            raise ValueError("Source arXiv indisponible.")
        return lire(flux)


def textes(data):
    if data.startswith(b"\x1f\x8b"):
        with gzip.GzipFile(fileobj=io.BytesIO(data)) as flux:
            data = lire(flux)
    if b"\0" not in data:
        yield data.decode("utf-8")
        return
    # Aucune extraction sur disque, aucun lien suivi, aucune macro évaluée.
    reste = LIMITE
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as archive:
        for i, membre in enumerate(archive):
            if i >= 512:
                raise ValueError("Trop de fichiers.")
            if membre.name.lower().endswith(".tex"):
                if not membre.isreg() or membre.issparse() or not 0 <= membre.size <= reste:
                    raise ValueError("Membre TeX invalide.")
                reste -= membre.size
                with archive.extractfile(membre) as flux:
                    yield flux.read().decode("utf-8")


def blocs(texte):
    texte = re.sub(r"(?<!\\)%[^\n]*", "", texte).strip()
    if not OUVERTURE.search(texte):
        yield texte
        return
    pos = 0
    while debut := OUVERTURE.search(texte, pos):
        fin = DELIMITEURS[debut.group()]
        j = texte.find(fin, debut.end())
        if j < 0:
            raise ValueError("Délimiteur mathématique non fermé.")
        yield texte[debut.end():j].strip()
        pos = j + len(fin)


def expression(rhs, axes):
    rhs = rhs.strip().removesuffix(".").removesuffix(",")
    rhs = re.sub(r"\\(?:left|right)(?=[()])", "", rhs)
    rhs = re.sub(r"\\(?:cdot|times)\b", "*", rhs).replace("−", "-")
    if re.search(r"\^\s*(?:-|[0-9][0-9])", rhs):
        raise ValueError("Mettre un exposant signé ou long entre accolades.")
    rhs = re.sub(r"\^\s*\{(-?[0-9]+)\}", r"^\1", rhs)
    if not re.fullmatch(r"[a-z0-9.()+*/^ \t\n\r-]+", rhs):
        raise ValueError("Notation mathématique non prise en charge.")
    jetons = re.findall(r"[0-9]+(?:\.[0-9]+)?|[^ \t\r\n]", rhs)
    if not jetons or len(jetons) > 240 or "." in jetons:
        raise ValueError("Expression invalide ou trop longue.")
    sortie = []
    avant = ""
    for t in jetons:
        if t.isalpha() and t not in axes:
            raise ValueError("Variable libre.")
        if (avant in axes or avant == ")" or avant[:1].isdigit()) and (
                t in axes or t == "(" or t[:1].isdigit()):
            # Seule la juxtaposition d'un coefficient est admise.
            if not avant[:1].isdigit() or t[:1].isdigit() or "/" in jetons or (
                    len(sortie) >= 2 and sortie[-2] == "^"):
                raise ValueError("Produit ambigu. Utiliser un signe de multiplication.")
            sortie.append("*")
        sortie.append(t)
        avant = t
    return "".join(sortie).replace(".", ",")


def extraire(data, fonction, axes):
    # Ne retenir que les blocs complets de la signature choisie.
    signature = fonction + r"\s*\(\s*([a-z](?:\s*,\s*[a-z]){0,7})\s*\)\s*=\s*(.*)"
    candidats = []
    for texte in textes(data):
        for bloc in blocs(texte):
            match = re.fullmatch(signature, bloc, re.S)
            if match and [x.strip() for x in match[1].split(",")] == axes:
                if candidats or len(bloc) > 2048:
                    raise ValueError("Définition ambiguë ou trop longue.")
                candidats.append(expression(match[2], axes))
    if not candidats:
        raise ValueError("Aucune définition complète de cette signature.")
    return candidats[0]


def lancer(args):
    bornes = {}
    for b in args.borne:
        m = re.fullmatch(rf"([a-z])=({NOMBRE}):({NOMBRE})", b)
        if not m or m[1] in bornes or len(bornes) == 8:
            raise ValueError("Borne absente, invalide ou répétée.")
        bornes[m[1]] = f"{m[1]} від {m[2]} до {m[3]}".replace(".", ",")
    fonctions = args.fonction or ["f"]
    if len(set(fonctions)) != len(fonctions) or len(fonctions) > (8 if args.sens == "zero" else 1):
        raise ValueError("Nombre ou répétition de fonctions invalide.")
    data = recevoir(args.fichier, args.arxiv)
    termes = [extraire(data, f, list(bornes)) for f in fonctions]
    formule = "+".join(f"({t})^2" for t in termes) if args.sens == "zero" else termes[0]
    sens = "мінімум" if args.sens != "max" else "максимум"
    domaine = " і ".join(bornes.values())
    question = f"Знайди глобальний {sens} {formule} для {domaine}?"
    origine = "arxiv:" + args.arxiv if args.arxiv else "local"
    origine += "/" + hashlib.sha256(data).hexdigest()
    print(question, file=sys.stderr, flush=True)
    cmd = [args.uklean, "apprendre", "--memoire", args.memoire, "--source", origine, "--exact"]
    if args.sens == "zero":
        cmd.append("--zero")
    if args.rejouer:
        cmd.append("--rejouer")
    return subprocess.run(cmd, input=question.encode(), timeout=60, check=False).returncode


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    p.add_argument("--arxiv", help="Identifiant moderne, avec version facultative")
    p.add_argument("--fichier", type=Path, help="Source locale, sans requête réseau")
    p.add_argument("--fonction", choices=list("abcdefghijklmnopqrstuvwxyz"), action="append")
    p.add_argument("--borne", action="append", required=True, help="x=-3:4, dans l'ordre des paramètres")
    p.add_argument("--sens", choices=("min", "max", "zero"), required=True)
    p.add_argument("--memoire", required=True)
    p.add_argument("--uklean", default="build/uklean")
    p.add_argument("--rejouer", action="store_true")
    try:
        sys.exit(lancer(p.parse_args()))
    except (OSError, EOFError, ValueError, tarfile.TarError, zlib.error, subprocess.TimeoutExpired) as e:
        p.error(str(e))

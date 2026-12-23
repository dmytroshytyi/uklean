# Author : Dmytro Shytyi , date 20:12:2026
"""Comparer les lectures retenues par uklean aux candidats de TagText."""
import hashlib
from pathlib import Path
import re
import subprocess as sp
import sys
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET

EXEMPLES = ("borne", "egalite", "negation", "somme", "transitivite")
CLASSES = {"число": "quantity", "більший": "size", "менший": "size"}
MAVEN = (
    "https://maven-central.storage-download.googleapis.com/maven2/",
    "https://repo.maven.apache.org/maven2/",
    "https://repo1.maven.org/maven2/",
)


def telecharger(chemin, fichier):
    # GitHub Actions peut partager une limite de débit avec d'autres projets.
    for depot in MAVEN:
        resultat = sp.run(["curl", "--proto", "=https", "-fsSL", "--connect-timeout",
                           "10", "--max-time", "60", "-o", fichier, depot + chemin])
        if resultat.returncode == 0:
            return
    raise SystemExit(f"Téléchargement impossible pour {chemin}.")


def dependances(tmp):
    # Le chemin de classes ne contient que les archives vérifiées.
    cache = Path("build/tagtext")
    cache.mkdir(exist_ok=True)
    archives = []
    for ligne in Path("scripts/tagtext.sha256").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        somme, chemin = ligne.split()
        jar = cache / Path(chemin).name
        fichier = jar if jar.exists() else tmp / jar.name
        if fichier != jar:
            telecharger(chemin, fichier)
        if hashlib.sha256(fichier.read_bytes()).hexdigest() != somme:
            raise SystemExit(f"Empreinte invalide pour {jar}.")
        if fichier != jar:
            fichier.replace(jar)
        archives.append(str(jar))
    return ":".join(archives)


def tagtext(phrases):
    with TemporaryDirectory(dir="build") as dossier:
        tmp = Path(dossier).resolve()
        source, sortie = tmp / "uk.txt", tmp / "resultat.xml"
        source.write_text("\n".join(phrases) + "\n", encoding="utf-8")
        sp.run(["java", "-Xmx1g", "-Dgroovy.grape.enable=false",
                f"-Duser.home={tmp}", f"-Djava.io.tmpdir={tmp}",
                "-cp", dependances(tmp), "ua.net.nlp.tools.tag.TagTextCore",
                "--singleThread", "--sentencePerLine", "--allTokenReadings",
                "--semanticTags", "-i", source, "-o", sortie],
               stdout=sys.stderr, check=True, timeout=90)
        return ET.parse(sortie).findall("sentence")


def compiler(nom, texte, *mode):
    # Les deux étapes de la trace donnent le lemme puis les traits en contexte.
    proc = sp.run(["build/uklean", *mode, "--trace"], input=texte, encoding="utf-8",
                  stdout=sp.DEVNULL, stderr=sp.PIPE, timeout=60)
    if proc.returncode:
        raise SystemExit(f"{nom}, échec de la compilation.\n{proc.stderr}")
    lemmes, traits = {}, {}
    for ligne in proc.stderr.splitlines():
        if not ligne.startswith("  UK "):
            continue
        _, rang, forme, valeur, *suite = ligne.split()
        cible = lemmes if suite else traits
        cle = (int(rang), forme)
        if cle in cible:
            raise SystemExit(f"{nom}, trace dupliquée au mot {rang}.")
        cible[cle] = (valeur, int(suite[0])) if suite else valeur
    return lemmes, traits


def comparer(nom, phrase, lectures, analyse, ecarts):
    lemmes, traits = analyse
    total, multiples = len(lemmes), 0
    mots = re.findall(r"\w+|[^\s\w]", phrase)
    jetons = lectures.findall("tokenReading")
    if len(jetons) != len(mots):
        raise SystemExit(f"{nom}, découpage différent de la phrase.")
    for rang, (mot, jeton) in enumerate(zip(mots, jetons), 1):
        candidats = jeton.findall("token")
        if {c.get("value") for c in candidats} != {mot}:
            raise SystemExit(f"{nom}, mot {rang}, forme attendue « {mot} ».")
        if mot.isascii():
            continue  # Variables, chiffres et ponctuation.
        cle = (rang, mot.lower())
        lemme, nombre = lemmes.pop(cle, (None, 0))
        choix = traits.pop(cle, None)
        if not lemme or not choix:
            raise SystemExit(f"{nom}, mot {rang}, analyse absente pour « {mot} ».")
        # Une ambiguïté conservée est normale si la lecture retenue reste possible.
        if len(candidats) > 1:
            multiples += 1
        if nombre != len(candidats):
            ecarts.add((mot.lower(), nombre, len(candidats)))
        classe = CLASSES.get(lemme)
        if not any(c.get("lemma") == lemme and c.get("tags") == choix
                   and (not classe or classe in c.get("semtags", "").split(":"))
                   for c in candidats):
            raise SystemExit(f"{nom}, mot {rang}, TagText ne confirme pas "
                             f"« {mot} », lemme {lemme}, traits {choix}, classe {classe or '-'}.")
    if lemmes or traits:
        raise SystemExit(f"{nom}, traces sans correspondance.")
    print(f"{nom}, {len(mots)} jetons, {total} lectures confirmées, "
          f"{multiples} mots à plusieurs lectures dans TagText.")


def main():
    phrases, analyses = [], []
    exemples = [(Path(f"exemples/{nom}.txt"), ()) for nom in EXEMPLES]
    exemples.extend((p, ("ancrage",)) for p in sorted(Path("exemples/ancrage").glob("*.txt")))
    for chemin, mode in exemples:
        texte = chemin.read_text(encoding="utf-8")
        analyses.append(compiler(chemin.stem, texte, *mode))
        phrases.append(texte.splitlines()[-3])
    resultats = tagtext(phrases + ["Замок."])
    if len(resultats) != len(phrases) + 1:
        raise SystemExit("Nombre de phrases incorrect dans la sortie de TagText.")
    ecarts = set()
    for i, (chemin, _) in enumerate(exemples):
        comparer(chemin.stem, phrases[i], resultats[i], analyses[i], ecarts)
    print("Toutes les lectures retenues par uklean figurent parmi les candidats.")
    for forme, n, m in sorted(ecarts):
        print(f"Écart de couverture pour « {forme} », VESUM {n}, TagText {m}.")
    sens = {c.get("tags") for c in resultats[-1].findall("tokenReading/token")
            if c.get("lemma") == "замок"}
    if not {"noun:inanim:m:v_naz:xp1", "noun:inanim:m:v_naz:xp2"} <= sens:
        raise SystemExit("Les deux lectures de « замок » sont attendues.")
    print("Homonymie de « замок » confirmée.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, sp.SubprocessError, ET.ParseError, ValueError) as erreur:
        raise SystemExit(f"Contrôle interrompu. {erreur}") from erreur

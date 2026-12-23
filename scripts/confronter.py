# Author : Dmytro Shytyi , date 23:12:2026
"""Comparer hors ligne les dépendances CoNLL-U et les lectures XML de TagText."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

CAS = {"Nom": "v_naz", "Acc": "v_zna", "Gen": "v_rod", "Dat": "v_dav",
       "Ins": "v_oru", "Loc": "v_mis", "Voc": "v_kly"}


def typographie(chaine):
    # TagText peut transcrire ces signes. Une seule position Unicode reste
    # associée à chaque caractère. Ne jamais modifier le texte de référence.
    return chaine.translate(str.maketrans("’ʼ–", "''-"))


def aligner(texte, formes):
    """Positions Unicode dans la phrase, borne finale exclue."""
    i = 0
    for forme in formes:
        while i < len(texte) and texte[i].isspace():
            i += 1
        if not forme or not texte.startswith(forme, i):
            raise ValueError(f"Forme non alignée à la position {i}")
        yield i, i + len(forme)
        i += len(forme)
    if texte[i:].strip():
        raise ValueError("Phrase incomplète")


def lire_ud(bloc):
    lignes = bloc.splitlines()
    textes = [l[9:] for l in lignes if l.startswith("# text = ")]
    if len(textes) != 1 or not textes[0]:
        raise ValueError("Une ligne # text est requise par phrase")
    mots, surfaces, dernier = {}, [], 0
    for ligne in lignes:
        if ligne.startswith("#"):
            continue
        c = ligne.split("\t")
        if len(c) != 10 or not re.fullmatch(r"\d+([.-]\d+)?", c[0]):
            raise ValueError("Ligne CoNLL-U invalide")
        if "." in c[0]:
            continue
        i = len(mots) + 1
        if "-" in c[0]:
            debut, fin = map(int, c[0].split("-"))
            if debut != i or dernier >= i or fin <= debut:
                raise ValueError("Mot composé invalide")
            # Ses composantes syntaxiques ne possèdent pas de bornes fiables.
            surfaces.append((None, c[1]))
            dernier = fin
            continue
        if int(c[0]) != i:
            raise ValueError("Numérotation discontinue")
        mots[i] = c
        if i > dernier:
            surfaces.append((i, c[1]))
    if dernier > len(mots):
        raise ValueError("Mot composé incomplet")
    plages = list(aligner(textes[0], (forme for _, forme in surfaces)))
    return textes[0], mots, dict(zip((i for i, _ in surfaces), plages))


def lire_xml(texte, phrase):
    lectures, formes = [], []
    for jeton in phrase.findall("tokenReading"):
        candidats = jeton.findall("token")
        variantes = {c.get("value") for c in candidats}
        if len(variantes) != 1:
            raise ValueError("Formes TagText divergentes ou absentes")
        formes.append(variantes.pop())
        lectures.append([(c.get("lemma", "").casefold(), c.get("tags", "").split(":"))
                         for c in candidats])
    return dict(zip(aligner(typographie(texte), map(typographie, formes)), lectures))


def diagnostic(mot, plage, index, cas=None):
    candidats = index.get(plage)
    if candidats is None:
        return "non_aligne"
    if mot[2] == "_" or (cas is not None and cas not in CAS):
        return "indetermine"
    for lemme, traits in candidats:
        if typographie(lemme) != typographie(mot[2].casefold()):
            continue
        if cas is not None:
            if traits[0] == "noun" and CAS[cas] in traits:
                return "accord"
        elif traits[0] == ("advp" if "VerbForm=Conv" in mot[5] else "verb"):
            return "accord"
    return "conflit" if any(t[0] not in ("", "unknown", "_") for _, t in candidats) else "indetermine"


def confronter(conllu, phrases):
    blocs = re.split(r"\n\s*\n", conllu.rstrip())
    if len(blocs) != len(phrases):
        raise ValueError("Nombre de phrases différent")
    lignes = []
    for numero, (bloc, phrase) in enumerate(zip(blocs, phrases), 1):
        texte, mots, plages = lire_ud(bloc)
        index = lire_xml(texte, phrase)
        for i, nom in mots.items():
            if nom[7] not in ("nsubj", "obj") or nom[3] not in ("NOUN", "PROPN", "PRON"):
                continue
            j = int(nom[6])
            if j not in mots or j == i:
                raise ValueError("Gouverneur invalide")
            verbe = mots[j]
            if verbe[3] not in ("VERB", "AUX"):
                continue
            cas = next((t[5:] for t in nom[5].split("|") if t.startswith("Case=")), "")
            lignes.append({"phrase": numero, "relation": nom[7], "nom": plages.get(i),
                           "verbe": plages.get(j), "cas": cas,
                           "lecture_nom": diagnostic(nom, plages.get(i), index, cas),
                           "lecture_verbe": diagnostic(verbe, plages.get(j), index)})
    return lignes


def analyser_tagtext(source):
    # L'installation des archives se fait séparément, via make test-tagtext.
    import tagtext
    for ligne in Path("scripts/tagtext.sha256").read_text(encoding="utf-8").splitlines():
        if ligne and not ligne.startswith("#"):
            archive = Path(ligne.split()[1]).name
            if not (Path("build/tagtext") / archive).is_file():
                raise ValueError(f"{archive} absent. Exécuter make test-tagtext.")
    textes = [lire_ud(bloc)[0] for bloc in re.split(r"\n\s*\n", source.rstrip())]
    return tagtext.tagtext(textes)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("conllu", type=Path)
    cli.add_argument("xml", type=Path, nargs="?", help="Sortie de TagText avec --allTokenReadings")
    cli.add_argument("--tagtext", action="store_true", help="Lancer TagText installé localement")
    args = cli.parse_args()
    if args.tagtext == (args.xml is not None):
        cli.error("Fournir le fichier XML ou demander --tagtext.")
    try:
        source = args.conllu.read_text(encoding="utf-8")
        if args.tagtext:
            phrases = analyser_tagtext(source)
        else:
            racine = ET.parse(args.xml).getroot()
            phrases = [racine] if racine.tag == "sentence" else racine.findall("sentence")
        for ligne in confronter(source, phrases):
            print(json.dumps(ligne, ensure_ascii=False))
    except (OSError, ValueError, ET.ParseError, subprocess.SubprocessError) as erreur:
        cli.error(str(erreur))

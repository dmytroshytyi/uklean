# Author : Dmytro Shytyi , date 21:12:2026
"""Extraire les verbes du comptage et les prénoms au datif de VESUM 6.8.6."""
import argparse
import hashlib
from pathlib import Path

from noms import EMPREINTE, EXPORT, VARIANTES, normaliser
from noms import EXCLUS as EXCLUS_NOMS

CIBLE = Path("build/verbes.inc")
DESTINATAIRES = Path("build/destinataires.inc")
GENRES = Path("build/genres.inc")
GENITIFS = Path("build/genitifs.inc")
DATIFS = Path("build/datifs.inc")
ENTETE = """/* Author : Dmytro Shytyi , date 21:12:2026 */
/* Formes extraites de VESUM 6.8.6 par scripts/verbes.py.
   Andriy Rysin, Vasyl Starko et l'équipe BrUK, CC BY-NC-SA 4.0.
   https://github.com/brown-uk/dict_uk
   https://creativecommons.org/licenses/by-nc-sa/4.0/ */
"""
EXCLUS = VARIANTES | {"abbr", "bad", "long", "short", "subst"}

# Le dictionnaire atteste les flexions. Les rôles viennent des règles de comptage.
# Le lecteur doit encore identifier le stock suivi et les quantités. Pour une
# répartition, il doit vérifier que les parts sont égales.
LEMMES = {
    "+": """
        додати додавати додатися додаватися збільшити збільшитися
        збільшувати збільшуватися побільшати поповнити поповнитися
        докласти покласти долити налити насипати
        принести приносити привезти привозити завезти внести доставити
        купити купувати докупити докуповувати придбати придбавати
        отримати отримувати одержати одержувати дістати виграти заробити
        зібрати збирати назбирати
        накопичити заощадити знайти виростити посадити виготовити
        прибути приїхати прийти прилетіти прибігти припливти приплисти
        приєднатися долучитися з'явитися народитися
    """,
    "-": """
        відняти віднімати зменшити зменшитися зменшувати зменшуватися
        поменшати віддати віддавати відрізати відлити
        забрати забирати взяти узяти зняти прибрати викинути вилучити
        віднести відвезти продати продавати розпродати
        загубити загубитися втратити втрачати згубити зникнути зникати
        витратити витрачати використати спожити сплатити заплатити
        з'їсти з'їдати випити випивати пропасти пропадати
        відлетіти полетіти піти поїхати виїхати вибути втекти утекти
        відплисти від'їхати
    """,
    "=": """
        бути мати лежати стояти висіти сидіти рости жити мешкати
        зберігатися знаходитися перебувати залишатися залишитися
        містити міститися вміщати вміщувати налічувати налічуватися
        дорівнювати становити коштувати важити стати вийти
    """,
    "/": """
        ділити поділити розділити розділяти розподілити розподіляти
        роздати роздавати розкласти розкладати
    """,
    "*": "множити помножити перемножити перемножувати",
    "?": """
        порахувати підрахувати полічити обчислити обрахувати розрахувати
        визначити порівняти порівнювати рахувати обчислювати підраховувати
    """,
}

# Le récit suit le bénéficiaire dans « мені подарували » et le donateur
# dans « я подарував ». Le pluriel seul ne prouve pas qui a reçu le don.
DONS = {"дати", "давати", "подарувати", "дарувати", "вручити", "вручати"}
RESULTATS = {"стати": {"стало", "стане"}, "вийти": {"вийде", "вийшло"}}


def action(lemme, forme, signe, traits):
    # Dans « скільки вийде », le verbe désigne le résultat du calcul.
    if lemme in RESULTATS and forme not in RESULTATS[lemme]:
        return None
    if lemme in DONS:
        if "impers" in traits or {"past", "p"} <= traits:
            return "+"
        if "past" in traits and traits & {"m", "f"}:
            return "-"
        return None
    # « Знайди » demande un calcul, « знайшов » décrit un gain.
    consigne = traits & {"impr", "inf"}
    if lemme == "знайти" and consigne:
        return "?"
    if (signe == "?" and not consigne) or (signe == "=" and "impr" in traits):
        return None
    return signe


def inscrire_datif(index, lemme, ligne):
    mot, balises = ligne.split(maxsplit=2)[:2]
    traits = balises.decode("utf-8").split(":")
    if (len(traits) < 6 or traits[:2] != ["noun", "anim"]
            or traits[2] not in ("m", "f", "n") or traits[3] != "v_dav"
            or "prop" not in traits or "fname" not in traits or EXCLUS_NOMS.intersection(traits)):
        return
    forme = normaliser(mot)
    if not forme:
        return
    # Une graphie courante prime sur une variante. À rang égal, deux prénoms
    # différents empêchent de désigner un destinataire unique.
    priorite = 1 if VARIANTES.intersection(traits) else 0
    rang, noms = index.get(forme, (2, None))
    if priorite < rang:
        index[forme] = (priorite, {lemme})
    elif priorite == rang:
        noms.add(lemme)


def extraire():
    roles = {mot: signe for signe, mots in LEMMES.items() for mot in mots.split()}
    attendus = set(roles) | DONS
    retenus = set()
    formes = {}
    datifs = {}
    genitifs = {}
    genres = {}
    empreinte = hashlib.sha256()
    with EXPORT.open("rb") as flux:
        for ligne in iter(lambda: flux.readline(512), b""):
            empreinte.update(ligne)
            if not ligne.endswith(b"\n"):
                raise ValueError("Ligne VESUM trop longue ou incomplète.")
            # Seule la ligne sans retrait donne le lemme du groupe.
            if not ligne.startswith(b" "):
                lemme = normaliser(ligne.split(b" ", 1)[0])
            if lemme and b":fname" in ligne and b":v_naz" in ligne:
                traits = ligne.split(maxsplit=2)[1].decode().split(":")
                if (traits[:2] == ["noun", "anim"] and traits[2] in ("m", "f", "n")
                        and not EXCLUS_NOMS.intersection(traits)):
                    genres.setdefault(lemme, set()).add(traits[2])
            if lemme and b":fname" in ligne and b":v_dav" in ligne:
                inscrire_datif(datifs, lemme, ligne)
            if lemme and b":fname" in ligne and b":v_rod" in ligne:
                mot, balises = ligne.split(maxsplit=2)[:2]
                traits = balises.decode().split(":")
                forme = normaliser(mot)
                if (forme and traits[:2] == ["noun", "anim"] and traits[2] != "p"
                        and not EXCLUS_NOMS.intersection(traits)):
                    genitifs.setdefault(forme, set()).add(lemme)
            if lemme not in attendus:
                continue
            mot, balises = ligne.split(maxsplit=2)[:2]
            if not balises.startswith(b"verb:"):
                continue
            traits = set(balises.decode("utf-8").split(":"))
            forme = normaliser(mot)
            if not forme or traits & EXCLUS:
                continue
            signe = action(lemme, forme, roles.get(lemme), traits)
            if signe:
                retenus.add(lemme)
                formes.setdefault(forme, set()).add((signe, lemme))

    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM 6.8.6 incorrecte. Relancer make vesum.")
    if attendus != retenus:
        raise ValueError("Lemmes sans forme admissible. " + " ".join(sorted(attendus - retenus)))
    # Si deux analyses produisent des opérations différentes, écarter la forme.
    lignes = []
    for mot, analyses in sorted(formes.items()):
        signes = {signe for signe, _ in analyses}
        if len(signes) == 1:
            signe, = signes
            # Deux verbes de même signe peuvent décrire deux actions distinctes.
            lemme = next(iter(analyses))[1] if len(analyses) == 1 else ""
            lignes.append(f"""{{"{mot}", '{signe}', "{lemme}"}},\n""")
    prenoms = [f'{{"{mot}", "{lemme}"}},\n'
               for mot, (_, noms) in sorted(datifs.items()) if len(noms) == 1 for lemme in noms]
    # Les prénoms de même datif restent disponibles pour le journal.
    homonymes = [f'{{"{mot}", "{lemme}"}},\n'
                 for mot, (_, noms) in sorted(datifs.items()) if len(noms) > 1 for lemme in sorted(noms)]
    # Le contexte peut départager deux prénoms de même génitif.
    ambigus = [f'{{"{mot}", "{lemme}"}},\n'
               for mot, noms in sorted(genitifs.items()) if len(noms) > 1 for lemme in sorted(noms)]
    # Conserver les deux lectures d'un prénom masculin et féminin.
    accords = [f"""{{"{mot}", '{next(iter(valeurs)) if len(valeurs) == 1 else 'b'}'}},\n"""
               for mot, valeurs in sorted(genres.items()) if len(valeurs) == 1 or valeurs == {'m', 'f'}]
    return lignes, prenoms, ambigus, accords, homonymes


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("--verifier", action="store_true", help="Comparer sans écrire.")
    args = options.parse_args()
    try:
        verbes, prenoms, ambigus, accords, homonymes = extraire()
        for cible, lignes in ((CIBLE, verbes), (DESTINATAIRES, prenoms),
                              (GENITIFS, ambigus), (GENRES, accords), (DATIFS, homonymes)):
            contenu = (ENTETE + "".join(lignes)).encode("utf-8")
            if not cible.exists() or cible.read_bytes() != contenu:
                if args.verifier:
                    options.error(f"{cible} est absent ou diffère de la version calculée.")
                cible.write_bytes(contenu)
            elif not args.verifier:
                cible.touch()
            print(f"{len(lignes)} formes vérifiées dans {cible}.")
    except (OSError, ValueError) as erreur:
        options.error(str(erreur))


if __name__ == "__main__":
    main()

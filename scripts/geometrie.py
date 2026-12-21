# Author : Dmytro Shytyi , date 21:12:2026
"""Extraire de VESUM les formes ukrainiennes du vocabulaire géométrique."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

from noms import EMPREINTE, EXPORT, EXCLUS, VARIANTES, normaliser

CIBLE = Path("build/geometrie.inc")
ENTETE = """/* Author : Dmytro Shytyi , date 21:12:2026 */
/* Formes extraites de VESUM 6.8.6 par scripts/geometrie.py.
   Andriy Rysin, Vasyl Starko et l'équipe BrUK, CC BY-NC-SA 4.0.
   https://github.com/brown-uk/dict_uk
   https://creativecommons.org/licenses/by-nc-sa/4.0/ */
"""

# Chaque ligne associe un modèle, le nombre de côtés, les noms et les
# adjectifs de la forme. Zéro indique que le nombre de côtés est inconnu
# ou que le modèle ne décrit pas un polygone.
FORMES = (
    ("TRIANGLE", 3, "трикутник", "трикутний"),
    ("CARRE_GEO", 4, "квадрат квадратик", "квадратний"),
    ("RECTANGLE", 4, "прямокутник", "прямокутний"),
    ("LOSANGE", 4, "ромб ромбик", "ромбічний ромбоподібний"),
    ("TRAPEZE", 4, "трапеція", "трапецієподібний"),
    ("PARALLELOGRAMME", 4, "паралелограм", "паралелограмний"),
    ("POLYGONE", 0, "багатокутник", "багатокутний"),
    ("POLYGONE", 4, "чотирикутник", "чотирикутний"),
    ("POLYGONE", 5, "п'ятикутник пентагон", "п'ятикутний пентагональний"),
    ("POLYGONE", 6, "шестикутник гексагон", "шестикутний гексагональний"),
    ("POLYGONE", 7, "семикутник", "семикутний"),
    ("POLYGONE", 8, "восьмикутник октагон", "восьмикутний"),
    ("POLYGONE", 9, "дев'ятикутник", "дев'ятикутний"),
    ("POLYGONE", 10, "десятикутник", "десятикутний"),
    ("POLYGONE", 11, "одинадцятикутник", ""),
    ("POLYGONE", 12, "дванадцятикутник", "дванадцятикутний"),
    ("CERCLE", 0, "коло круг", "круглий"),
    ("OVALE", 0, "овал еліпс", "овальний еліптичний"),
    ("CUBE", 0, "куб кубик", "кубічний"),
    ("PAVE", 0, "паралелепіпед", "паралелепіпедний"),
    ("TETRAEDRE", 0, "тетраедр", "тетраедричний тетраедральний"),
)

PROPRIETES = {
    "ANGLES": "кут куток",
    "SOMMETS": "вершина",
    "COTES": "сторона бік",
    "DIAGONALES": "діагональ",
    "FACES": "грань",
    "ARETES": "ребро",
}

# Un objet ne fournit aucune forme par défaut. La phrase doit indiquer
# explicitement celle de son contour, de son plan ou de son volume.
SUPPORTS = """
    квартира кімната спальня вітальня кухня коридор зал зала кабінет приміщення
    будинок дім хата будівля споруда гараж склад офіс клас аудиторія школа
    стіна стеля підлога дах балкон вікно двері рама рамка дзеркало
    сад город двір подвір'я ділянка поле газон клумба майданчик парк
    стадіон басейн озеро ставок територія паркан
    стіл столик стільниця парта лавка ліжко полиця шафа килим килимок
    дошка плитка цеглина брусок блок коробка скринька ящик контейнер
    аркуш лист папір сторінка зошит книжка книга конверт картка листівка
    плакат картина зображення фотографія фото малюнок екран монітор прапор
    тарілка таця серветка скатертина рушник торт піца печиво монета
    фігура предмет об'єкт поверхня основа контур план форма деталь
"""


# Seules ces graphies servent à la syntaxe des questions. Les autres
# flexions du même lemme ne sont pas automatiquement interchangeables.
LIAISONS = set("""
    скільки яка якою кількість чому дорівнює дорівнюють число скільком
    визнач визначте порахуй порахуйте обчисли обчисліть знайди знайдіть
    скажи скажіть підкажи підкажіть будь ласка всього усього загалом разом
    у в на з із зі для по та а якщо є буде має мають містить містять
    налічує налічують можна нарахувати побачити що як і їх ній ньому них
    неї нього такого такої ця цьому цій цей даній даному кожній кожному
    один одній одному одного двох обох трьох чотирьох п'яти шести семи
    восьми дев'яти десяти сума суму внутрішніх градусів градусах
""".split())


def dictionnaire():
    regles = {}

    def inscrire(mots, role, valeur="0", ordre=0):
        for mot in mots.split():
            if mot in regles:
                raise ValueError(f"Rôle défini deux fois pour {mot}.")
            regles[mot] = (role, valeur, ordre)

    for valeur, ordre, noms, adjectifs in FORMES:
        inscrire(noms, "FIGURE", valeur, ordre)
        inscrire(adjectifs, "QUALIFICATIF", valeur, ordre)
    for propriete, noms in PROPRIETES.items():
        inscrire(noms, "PROPRIETE", propriete)
    inscrire(SUPPORTS, "SUPPORT")
    inscrire("прямий", "DROIT")
    inscrire("правильний", "REGULIER")
    return regles


def extraire(source):
    regles = dictionnaire()
    vus = set()
    liaisons = {mot.encode() for mot in LIAISONS}
    index = {}
    empreinte = sha256()
    lemme = None
    with source.open("rb") as flux:
        for ligne in iter(lambda: flux.readline(512), b""):
            empreinte.update(ligne)
            if not ligne.endswith(b"\n"):
                raise ValueError("Ligne VESUM trop longue ou incomplète.")
            champs = ligne.split(maxsplit=2)
            if len(champs) < 2:
                raise ValueError("Entrée VESUM incomplète.")
            mot, balises = champs[:2]
            if not ligne.startswith(b" "):
                lemme = normaliser(mot)
            if mot in liaisons:
                traits = balises.decode().split(":")
                if not (VARIANTES | {"abbr", "bad", "prop"}).intersection(traits):
                    index.setdefault(mot.decode(), {})[("LIAISON", "0", 0)] = set()
            if lemme not in regles:
                continue
            regle = regles[lemme]
            traits = balises.decode().split(":")
            if EXCLUS.intersection(traits) or VARIANTES.intersection(traits) or "prop" in traits:
                continue
            if regle[0] in ("QUALIFICATIF", "DROIT", "REGULIER"):
                if traits[0] != "adj":
                    continue
                nombre = traits[1]
            else:
                if traits[:2] != ["noun", "inanim"]:
                    continue
                nombre = traits[2]
            forme = normaliser(mot)
            if forme and nombre in ("m", "f", "n", "p"):
                vus.add(lemme)
                index.setdefault(forme, {}).setdefault(regle, set()).add(nombre)

    if empreinte.hexdigest() != EMPREINTE:
        raise ValueError("Empreinte de VESUM 6.8.6 incorrecte. Relancer make vesum.")
    manquants = {mot for mot in LIAISONS if set(index.get(mot, {})) != {("LIAISON", "0", 0)}}
    if manquants:
        raise ValueError("Liaisons absentes ou ambiguës. " + " ".join(sorted(manquants)))
    if regles.keys() != vus:
        raise ValueError("Lemmes absents de VESUM. " + " ".join(sorted(regles.keys() - vus)))

    lignes = []
    for mot, lectures in sorted(index.items()):
        # Écarter les lectures concurrentes. Une forme comme « квартири »
        # peut être un génitif singulier ou un nominatif pluriel.
        if len(lectures) != 1:
            continue
        ((role, valeur, ordre), nombres), = lectures.items()
        pluriel = "true" if nombres == {"p"} else "false"
        lignes.append(f'{{"{mot}", {role}, {valeur}, {ordre}, {pluriel}}},\n')
    return lignes


if __name__ == "__main__":
    lignes = extraire(EXPORT)
    with TemporaryDirectory(dir=CIBLE.parent) as dossier:
        fichier = Path(dossier) / "geometrie.inc"
        fichier.write_text(ENTETE + "".join(lignes), encoding="utf-8")
        fichier.replace(CIBLE)
    print(f"{len(lignes)} formes géométriques vérifiées dans {CIBLE}.")

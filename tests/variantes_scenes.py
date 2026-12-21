# Author : Dmytro Shytyi , date 21:12:2026
"""Comparer les scènes composées en mémoire au champ libre de la démonstration.

python3 tests/variantes_scenes.py demo/Atelier.html
python3 tests/variantes_scenes.py --lean demo/Atelier.html

Les données attendues proviennent des opérations ci-dessous. Le navigateur
reçoit uniquement les énoncés ukrainiens, sans catégorie ni réponse.
"""
import argparse
from fractions import Fraction
import os
from pathlib import Path

from playwright.sync_api import sync_playwright

if __package__:
    from . import scenes
else:
    import scenes


def groupes():
    # Chaque effectif de 5 à 19 exige le génitif pluriel.
    personnes = [
        ("учнів", "читають", "пишуть", "малюють"),
        ("туристів", "відпочивають", "фотографують", "обідають"),
        ("спортсменів", "біжать", "стрибають", "тренуються"),
        ("музикантів", "грають", "співають", "танцюють"),
        ("школярів", "рахують", "слухають", "відповідають"),
    ]
    for i, (nom, a, b, c) in enumerate(personnes):
        x, y, z = 5 + i, 11 + 2 * i, 15 - i
        premier = f"{x} {nom} {a}"
        autre = f"ще {y} {nom} {b}"
        total = f"Скільки всього {nom}?"
        # Une personne peut faire plusieurs choses. Une même action peut
        # aussi être accomplie par plusieurs groupes explicitement distincts.
        yield x, f"{premier}. Скільки {nom} {a}?"
        yield x, f"{premier} і {b}. {total}"
        yield x + y, f"{premier}, а {autre}. {total}"
        yield x + y, f"{premier}, а {y} інших {nom} також {a}. {total}"
        yield x + y, f"Скільки {nom} разом, якщо {premier}, а {autre}?"
        yield x + y, f"{y} {nom} {b}, решта {x} {nom} {a}. {total}"
        yield x + y + z, f"{premier}, {autre}, а решта {z} {nom} {c}. {total}"
        yield x, f"{premier}, а {y} інших {nom} {b}. Скільки {nom} {a}?"
        yield "?", f"{premier}, а решта {b}. {total}"
        yield "?", f"{premier}. Кілька інших {nom} {b}. {total}"
        yield "?", f"{premier}, {y} {nom} {b}. Дехто {a} і {b}. Скільки різних {nom}?"
        yield "?", f"Зранку {premier}, увечері {y} {nom} {b}. Скільки різних {nom} за день?"


def supports():
    objets = [
        ("листівок", "столі", "полиці"),
        ("олівців", "парті", "лавці"),
        ("зошитів", "стільці", "столі"),
        ("ґудзиків", "таці", "блюдці"),
        ("монет", "полиці", "парті"),
    ]
    for i, (nom, lieu, voisin) in enumerate(objets):
        x, y = 6 + i, 11 + 2 * i
        observation = f"На {lieu} лежать {x} {nom}"
        cible = f"Скільки {nom} на {lieu}?"
        deux = f"{observation}, а на {voisin} лежать {y} {nom}."
        yield x, f"{observation}. {cible}"
        yield x, f"{cible} {observation}."
        yield x, f"{x} нових {nom} лежать на {lieu}. Скільки на {lieu} {nom}?"
        yield x, f"{deux} {cible}"
        yield y, f"{deux} Скільки {nom} на {voisin}?"
        yield x + y, f"На {lieu} лежать {x} нових і {y} старих {nom}. {cible}"
        yield y, f"На {lieu} лежать {x} нових і {y} старих {nom}. Скільки старих {nom} на {lieu}?"
        yield x, f"{observation} та {y} конвертів. {cible}"
        yield "?", f"{observation}. Скільки {nom} на {voisin}?"
        yield "?", f"{observation}. Частину забрали. Скільки {nom} залишилося на {lieu}?"
        yield "?", f"На {lieu} лежать {x} коробок із наборами {nom}. {cible}"
        yield "?", f"На {lieu} лежить кілька {nom}, з них {x} нових. {cible}"


def liquides():
    # Quantités et capacité sont indépendantes. Les retraits se contrôlent
    # dès leur apparition, même si le solde final paraît admissible.
    recipients = [
        ("банку", "банці", "води"),
        ("пляшку", "пляшці", "соку"),
        ("каструлю", "каструлі", "молока"),
        ("каністру", "каністрі", "олії"),
        ("миску", "мисці", "компоту"),
    ]
    for i, (accusatif, lieu, liquide) in enumerate(recipients):
        x, y = 250 + 75 * i, 110 + 20 * i
        destination = f"у порожню {accusatif}"
        ajout = f"{destination.capitalize()} налили {x} мл {liquide}."
        debut = f"У {lieu} було {x} мл {liquide}."
        ml = f"Скільки мілілітрів {liquide} у {lieu}?"
        litres = f"Скільки літрів {liquide} у {lieu}?"
        yield x, f"{ajout} {ml}"
        yield Fraction(x, 1000), f"{ajout} {litres}"
        yield 1000, f"Літр {liquide} перелили {destination}. {ml}"
        yield x + y, f"{ajout} Долили ще {y} мл. {ml}"
        yield x - y, f"{debut} З неї відлили {y} мл. {ml}"
        yield 0, f"{debut} Відлили {x} мл. {ml}"
        yield Fraction(1000 + x - y, 1000), f"{ajout} Долили літр і відлили {y} мл. {litres}"
        yield 1500 - x, f"{destination.capitalize()} влили 1,5 л {liquide}. Відлили {x} мл. {ml}"
        yield "?", f"У {accusatif} налили {x} мл {liquide}. {ml}"
        yield "?", f"{debut} Відлили {x + y} мл. Долили {y} мл. {ml}"
        yield "?", f"У порожню літрову {accusatif} налили літр {liquide}. Долили {y} мл. {ml}"
        yield "?", f"{ajout} Долили трохи {liquide}. {ml}"


def variantes():
    cas = []
    for categorie, generer in (("groupes", groupes), ("support", supports), ("liquide", liquides)):
        for valeur, texte in generer():
            cas.append((categorie, valeur if valeur == "?" else Fraction(valeur), texte))
    if len({texte for _, _, texte in cas}) != len(cas):
        raise ValueError("Énoncé généré plusieurs fois")
    return cas


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("page", type=Path)
    parser.add_argument("--lean", action="store_true", help="Vérifier aussi les réponses annotées")
    args = parser.parse_args()
    cas = variantes()
    with sync_playwright() as outil:
        navigateur = outil.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        sorties = scenes.produire(navigateur, args.page, [texte for _, _, texte in cas])
        navigateur.close()
    calculs = scenes.executer(sorties, args.lean)
    if not scenes.bilan(cas, sorties, calculs):
        raise SystemExit(1)


if __name__ == "__main__":
    main()

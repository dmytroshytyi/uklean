# Author : Dmytro Shytyi , date 21:12:2026
"""Exemple de proposeur indépendant du vérificateur, sans accès au cahier."""
import json
import re
import sys


def proposer(texte):
    nom = r"([А-ЯІЇЄҐ][а-яіїєґ]+)"
    nombre = r"([1-9][0-9]{0,3}) (?:рік|роки|років)"
    passe = re.fullmatch(
        rf"{nom} вдвічі старший, ніж він був {nombre} тому\. Скільки років буде \1 через {nombre}\?", texte)
    if passe:
        personne, x, y = passe.groups()
        return dict(regle="doublePasse", nom=personne, x=int(x), y=int(y),
                    calcul=f"Обчисли 2 * {x} + {y}.")
    futur = re.fullmatch(
        rf"Через {nombre} {nom} буде {nombre}\. Через скільки років її вік буде втричі більшим за її теперішній вік\?", texte)
    if futur:
        x, personne, y = futur.groups()
        return dict(regle="tripleFutur", nom=personne, x=int(x), y=int(y),
                    calcul=f"Обчисли ({y} - {x}) * 2.")
    return None


if __name__ == "__main__":
    proposition = proposer(sys.stdin.read(4097).removesuffix("\n"))
    if not proposition:
        sys.exit("Aucune proposition.")
    print(json.dumps(proposition, ensure_ascii=False))

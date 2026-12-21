# Author : Dmytro Shytyi , date 21:12:2026
"""Faire varier les nombres de dix constructions sans lire le corrigé d'un corpus."""
from fractions import Fraction
import json
from random import Random
from math import gcd
from pathlib import Path


def variantes():
    hasard = Random(21)
    for i in range(1, 21):
        a, b = 5*i + 2, 3*i + 4
        yield f"Знайди x: {a}x + {b} = {a*i+b}", i
        yield f"Розв'яжи рівняння: {a*i+b} = {a}(х + {i}) + {b}", 0
        yield f"Обчисли: {a}² + {b} : 2", a*a + Fraction(b, 2)
        yield f"Знайди остачу від ділення {a} на {b}.", a % b
        yield f"Обчисліть НСД({a*2}, {b*2}).", gcd(a*2, b*2)
        yield f"Перетвори {a} хвилин на години.", Fraction(a, 60)
        yield f"Вирази у хвилинах {a} год і {i} хв.", 60*a + i
        yield (f"Рамка прямокутна. Її периметр {2*(a+b)} см, довжина {a} см. Яка площа рамки?", a*b)
        yield f"Обчисли: {i},05 + {a}/{b}", i + Fraction(5, 100) + Fraction(a, b)
        yield (f"У ящику було {a+b} яблук. Коли кілька яблук взяли, там залишилося {a} яблук. "
               "Скільки яблук узяли?", b)

        # Les noms et les positions des données changent avec chaque essai.
        # Le résultat de référence vient directement des tirages.
        noms = ["".join(hasard.choices("bcdfghjklmnprstvwxz", k=7)) for _ in range(4)]
        x, y, z, t = noms
        relations = [f"{x} = {a}.", f"{y} = {b}.", f"{z} = {x} + {y}.",
                     f"{t} = {z} * {x}.", f"Чому дорівнює {t}?"]
        hasard.shuffle(relations)
        yield " ".join(relations), (a+b)*a
        relations = [f"1 {x} = {a} {y}.", f"1 {y} = {b} {z}.", f"Скільки {z} у {i} {x}?"]
        hasard.shuffle(relations)
        yield " ".join(relations), a*b*i
        yield (f"За зелену фішку дають {a} очок, за жовту — {b}. "
               f"Маю {i} жовтих і {i+2} зелених. Скільки очок я набрала?", a*(i+2)+b*i)


if __name__ == "__main__":
    with Path("build/variantes.jsonl").open("w", encoding="utf-8") as sortie:
        for i, (texte, valeur) in enumerate(variantes(), 1):
            attendu = int(valeur) if valeur.denominator == 1 else str(valeur)
            print(json.dumps(dict(id=i, question=texte, answer=attendu), ensure_ascii=False), file=sortie)

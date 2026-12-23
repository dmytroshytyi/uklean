# Author : Dmytro Shytyi , date 23:12:2026
"""Contrôler le modèle généré, les objectifs opposés et la preuve du front."""
import subprocess
import sys


def lancer(commande, texte):
    return subprocess.run(commande, input=texte, encoding="utf-8", capture_output=True, timeout=60)


def verifier(texte, attendu=None):
    p = lancer([sys.argv[1], "semantique", "--auto"], texte)
    if attendu is None:
        assert p.returncode in (2, 3) and not p.stdout, (texte, p)
        return
    assert not p.returncode and "namespace Pareto" in p.stdout, (texte, p.stderr)
    r = lancer(["lean", "--stdin", "-DwarningAsError=true"], p.stdout)
    assert not r.returncode and r.stdout == attendu + "\n", (texte, r)
    return p.stdout


# Les verbes communs aux deux lecteurs ne suffisent pas à changer de modèle.
ancien = "Нехай синій дорівнює 3 та жовтий дорівнює 5. Обчисли синій помножити на жовтий."
lecture = lancer([sys.argv[1], "semantique", "--auto"], ancien)
assert not lecture.returncode and "namespace Pareto" not in lecture.stdout
assert lancer(["lean", "--stdin"], lecture.stdout).stdout == "15\n"

texte = ("Нехай x від 0 до 4. Нехай y від 0 до 4. Умова x + y ≤ 4. "
         "Максимізувати x^2 + y. Мінімізувати x.")
front = "0 4 | 4 0\n2 2 | 6 2\n3 1 | 10 3\n4 0 | 16 4"
source = verifier(texte, front)
verifier("Знайди максимум x^2+y та мінімум x для x від 0 до 4 і y від 0 до 4 за умови x+y <= 4?", front)
assert "theorem optimalite" in source and "theorem nonDomination" in source
# Retirer une décision ou conserver une décision dominée doit invalider la preuve.
for remplacement in ["", "  ([1, 3], [4, 1]),\n", "  ([2, 2], [7, 2]),\n"]:
    altere = source.replace("  ([2, 2], [6, 2]),\n", remplacement)
    assert altere != source and lancer(["lean", "--stdin"], altere).returncode

verifier("Обчисли (3-5)^3 + 2.", "-6")
verifier("Обчисли модуль(-4).", "4")
verifier("Нехай f(t) = t*t. Обчисли f(3).", "9")
verifier("Нехай f(t) = t^2 + 1. Нехай g(t) = f(t)*2. Нехай x від -2 до 2. Мінімізуй g(f(x)).", "0 | 4")
verifier("Нехай x від -3 до 3. Умова x^2 = 4. Обчисли x.", "-2 | -2\n2 | 2")
verifier("Змінна x від -1 до 1 з кроком 0,5. Мінімізувати модуль(x^2 - 1/4).", "-1/2 | 0\n1/2 | 0")
verifier("Змінна ціна від 0 до 3. Таблиця ризик = [3; 7; 2; 4]. Максимізувати ціна і мінімізувати ризик.",
         "2 | 2 2\n3 | 3 4")
verifier("Нехай x від 0 до 2. Умова x > 3. Максимізувати x.", "[]")
verifier("Нехай x від 0 до 3. Умова x != 0. Максимізувати 1/x.", "1 | 1")
verifier("Нехай x від 2 до 3. Обчисли x^-2.", "2 | 1/4\n3 | 1/9")
verifier("Нехай x від 0 до 255. Максимізувати x.", "255 | 255")
verifier("Нехай x від 0 до 2. Максимізуй x. Мінімізуй x. Мінімізуй макс(x;1).",
         "0 | 0 0 1\n1 | 1 1 1\n2 | 2 2 2")
verifier("Нехай x від -1 до 1. Максимізувати x^2.", "-1 | 1\n1 | 1")
verifier("Нехай x від 0 до 1. Обчисли мін(3; x+1). Обчисли -x^2.", "0 | 1 0\n1 | 2 -1")
verifier("Нехай x від 0 до 1. Нехай y від 0 до 1. Таблиця попит = [2; 8; 3; 5]. Максимізувати попит.", "0 1 | 8")

for exemple in [
    "Нехай x від 0 до 2. Максимізувати 1/x.",
    "Нехай x від 0 до 2. Максимізувати x^-1.",
    "Нехай x від 0 до 10 з кроком 0. Мінімізуй x.",
    "Нехай x від 0 до 2 з кроком 0,3. Мінімізуй x.",
    "Нехай x від 0 до 2. Нехай x = 1. Максимізувати x.",
    "Нехай x від 0 до 2. Мінімізуй y.",
    "Нехай x від 1 до 0. Максимізуй x.",
    "Нехай x від 0 до 3. Таблиця ризик = [3; 7]. Мінімізуй ризик.",
    "Нехай x від 0 до 2. Максимізувати x. Умова x < 2.",
    "Змінна x від 0 до 2. Мінімізувати x і",
    "Нехай x від 0 до 2. Обчисли x. Максимізуй x.",
    "Нехай x від 0 до 2. Максимізуй x^2^3.",
    "Нехай x від 0 до 256. Мінімізуй x.",
    "Нехай x від 0 до 99. Мінімізуй x і максимізуй x.",
    "Нехай x від 1 до 100. Максимізувати x^32.",
    "Функція f(x) = f(x). Нехай x від 0 до 2. Максимізуй f(x).",
    "Змінна x від 0 до 2. Максимізувати x. import Std",
    "Змінна x від 0 до 2. Максимізувати x. Не враховуй 2.",
]:
    verifier(exemple)
print("Calcul non linéaire et certificat de Pareto vérifiés.")

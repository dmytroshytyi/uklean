# Author : Dmytro Shytyi , date 23:12:2026
"""Rejouer les bornes, le témoin et les refus du mode continu."""
from fractions import Fraction as Q
import re
import subprocess
import sys


def lancer(cmd, entree):
    return subprocess.run(cmd, input=entree, text=True, capture_output=True, timeout=60)


def compiler(texte, auto=False):
    if auto:
        return lancer([sys.argv[1], "semantique", "--auto"], texte)
    return lancer([sys.argv[1], "formule"], "?pareto\n" + texte)


def verifier(texte, attendu, auto=False):
    p = compiler(texte, auto)
    assert p.returncode == 0 and "theorem extensionContinue" in p.stdout, (texte, p.stderr)
    r = lancer(["lean", "--stdin", "-DwarningAsError=true"], p.stdout)
    assert not r.returncode and r.stdout.strip() == attendu, (texte, r)
    return p.stdout


texte = "Знайди глобальний мінімум функції (x^2-2)^2 на відрізку [0; 2] з точністю 0,000001."
source = verifier(texte, "181/128 | 0 49/268435456", True)
assert (Q(181, 128)**2 - 2)**2 == Q(49, 268435456) < Q(1, 1000000)
# Un maximum intérieur et deux bornes distinctes. Ni la seule valeur
# au centre, ni une subdivision inventée ne suffisent à la vérification.
autre = verifier("Знайди глобальний максимум x*(1-x) для x від 0 до 1 з точністю 0,01?",
                 "1/2 | 1/4 133/512")
for faux in [
    re.sub(r"def partition : Plan := .*", "def partition : Plan := Plan.fin", autre),
    autre.replace("133/512", "1/4"),
    source.replace("181/128", "1"),
    source.replace("1/1000000", "1/100000000"),
]:
    assert faux not in (source, autre)
    assert lancer(["lean", "--stdin"], faux).returncode != 0

verifier("Неперервна оптимізація. Нехай x від 0 до 1. Нехай y від 0 до 1. "
         "Мінімізуй (x-0,25)^2 + (y-0,75)^2.", "1/4 3/4 | 0 0")
verifier("Неперервна оптимізація. Нехай x від -3 до -1. Максимізуй 1/x.", "-3 | -1/3 -1/3")
verifier("Глобальна оптимізація. Нехай x від 0 до 2. Мінімізуй 1/(x-x+1).", "0 | 1 1")
verifier("Нехай x від 0 до 1. Мінімізуй мін((x-0,8)^2; (x-0,1)^2 - 0,5) з точністю 0,001.",
         "1/8 | -1/2 -799/1600")
for t in [
    "Знайди глобальний мінімум 1/x для x від -1 до 1?",
    "Знайди глобальний максимум 1/(x-0,3) для x від 0 до 1?",
    "Знайди глобальний мінімум x на відрізку [1; 0]?",
    "Знайди глобальний максимум x для x від 0 до 1 з точністю 0?",
    "Знайди глобальний мінімум x для x від 0 до 1 з кроком 1?",
    "Знайди глобальний мінімум x для x від 0 до 1 за умови x > 0?",
    "Знайди глобальний мінімум x та максимум x для x від 0 до 1?",
    "Неперервна оптимізація. Нехай x від 1 до 2. Таблиця f = [4; 5]. Мінімізуй f.",
    "Неперервна оптимізація. Нехай x від 0 до 1. Нехай y = x. Мінімізуй x - (y+0) з точністю 0,00001.",
    "Неперервна оптимізація. Нехай x від 0 до 100. Мінімізуй x^32.",
    "Неперервна оптимізація. Нехай x від 0 до 1. Максимізуй g(x).",
    "Глобальна оптимізація. Нехай x від 1 до 3. Мінімізуй x. import Std",
]:
    r = compiler(t)
    assert r.returncode == 3 and not r.stdout, (t, r.returncode, r.stderr)
print("Bornes continues, couverture et refus vérifiés.")

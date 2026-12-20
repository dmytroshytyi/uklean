# Author : Dmytro Shytyi , date 20:12:2026
"""Comparer les réponses de Lean aux six opérations de Python sur 0, 1 et 2."""
from concurrent.futures import ThreadPoolExecutor
from itertools import product
from operator import eq, ge, gt, le, lt, ne
from subprocess import run

OPERATIONS = (
    (lt, "менше за число", "inférieur au", "less than"),
    (gt, "більше від числа", "supérieur au", "greater than"),
    (eq, "дорівнює числу", "égal au", "equal to"),
    (ne, "не дорівнює числу", "différent du", "not equal to"),
    (le, "не більше за число", "inférieur ou égal au", "not greater than"),
    (ge, "не менше від числа", "supérieur ou égal au", "not less than"),
)


def verifier(cas):
    (operation, ukrainien, francais, anglais), a, b = cas
    phrases = (
        f"Число {a} {ukrainien} {b}.\n"
        f"Le nombre {a} est {francais} nombre {b}.\n"
        f"The number {a} is {anglais} the number {b}.\n"
    )
    resultat = run(["build/uklean"], input=phrases, encoding="utf-8",
                   capture_output=True, timeout=90)
    if operation(a, b):
        valide = resultat.returncode == 0 and "theorem valide " in resultat.stdout
    else:
        # Un échec de démarrage de Lean ne compte pas comme un refus de preuve.
        valide = (resultat.returncode == 4 and not resultat.stdout
                  and "omega" in resultat.stderr)
    if not valide:
        raise SystemExit(f"Résultat inattendu pour les phrases\n{phrases}{resultat.stderr}")


if __name__ == "__main__":
    cas = product(OPERATIONS, range(3), range(3))
    with ThreadPoolExecutor(max_workers=2) as groupe:
        nombre = len(list(groupe.map(verifier, cas)))
    print(f"{nombre} comparaisons vérifiées.")

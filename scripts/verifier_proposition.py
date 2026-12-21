# Author : Dmytro Shytyi , date 21:12:2026
"""Vérifier la proposition d'un outil externe et compiler le calcul avec uklean."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


def donnees(fichier):
    with fichier.open("rb") as f:
        contenu = f.read(4097)
    if not 0 < len(contenu) <= 4096 or b"\0" in contenu:
        raise ValueError("Taille ou octet nul.")
    return (contenu[:-2] if contenu.endswith(b"\r\n") else contenu.removesuffix(b"\n")).decode("utf-8")


def sans_doublons(paires):
    objet = dict(paires)
    if len(objet) != len(paires):
        raise ValueError("Clé répétée.")
    return objet


def octets(ligne):
    return "[" + ",".join(map(str, ligne.encode("utf-8"))) + "]"


def verifier(original, proposition, executable):
    p = json.loads(proposition, object_pairs_hook=sans_doublons)
    if (not isinstance(p, dict) or set(p) != {"regle", "nom", "x", "y", "calcul"}
            or p["regle"] not in ("doublePasse", "tripleFutur")
            or any(type(p[k]) is not int or not 1 <= p[k] <= 9999 for k in ("x", "y"))
            or not isinstance(p["nom"], str) or not re.fullmatch(r"[А-ЯІЇЄҐ][а-яіїєґ]{1,39}", p["nom"])
            or not isinstance(p["calcul"], str)
            or not re.fullmatch(r"Обчисли [0-9()+* -]{1,48}\.", p["calcul"])
            or not 1 <= len(original.encode()) <= 512):
        raise ValueError("Proposition hors grammaire.")

    # Aucun code du proposeur ne passe dans Lean. Le calcul contrôlé passe
    # par le compilateur habituel sans --cahier. Le module reste privé.
    calcul = subprocess.run([executable, "semantique", "--auto"], input=p["calcul"],
                            text=True, capture_output=True, timeout=60, check=True).stdout
    if "namespace Calcul\n" not in calcul:
        raise ValueError("Calcul arithmétique attendu.")
    module = Path("lean/Proposition.lean").read_text(encoding="utf-8") + "\n" + calcul
    module += f"""
namespace Controle
def original : List UInt8 := {octets(original)}
def candidat : List UInt8 := {octets(p["calcul"])}
def probleme : Ages.Probleme := .{p["regle"]} "{p["nom"]}" {p["x"]} {p["y"]}

theorem lecture : Ages.conforme original candidat probleme = true := by decide +kernel
theorem accord : (Calcul.ukrainien : Int) = (Ages.resultat probleme : Int) := by decide +kernel
theorem reponseUnique (r : Nat) :
    (∃ age, Ages.modele probleme age r) ↔ (r : Int) = Calcul.ukrainien :=
  (Ages.certifier _ _ _ lecture _ accord).2.2 r
end Controle
"""
    subprocess.run(["lean", "--stdin", "-j1", "-M1024", "-T2000000", "-DwarningAsError=true"],
                   input=module, text=True, capture_output=True, timeout=60, check=True)
    return module


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("proposition", type=Path)
    parser.add_argument("--uklean", default="build/uklean")
    args = parser.parse_args()
    try:
        module = verifier(donnees(args.original), donnees(args.proposition), args.uklean)
    except (ValueError, RecursionError, OSError, subprocess.SubprocessError) as e:
        sys.exit(f"Proposition refusée. {e}")
    sys.stdout.write(module)

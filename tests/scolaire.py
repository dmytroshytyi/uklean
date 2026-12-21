# Author : Dmytro Shytyi , date 21:12:2026
"""Comparer les deux journaux une fois les calculs terminés."""
import argparse
import json
from pathlib import Path
import sys

sys.path.insert(0, "scripts")
from diagnostic import journal
from guidage import completer


def controler(avant, apres):
    for a, b in zip(avant, apres, strict=True):
        i = a["id"]
        if i != b["id"] or a["attendu"] != b["attendu"] or "origine" in a:
            raise ValueError(f"Provenance ou référence incorrecte pour {i}.")
        if "origine" not in b:
            if a != b:
                raise ValueError(f"Résultat modifié sans convention pour {i}.")
            continue
        if (b["origine"] != "scolaire" or not b.get("convention") or
                a["statut"] not in {"refus", "erreur"} or b["statut"] != "exact"):
            raise ValueError(f"Convention à examiner pour {i}.")
        if a["statut"] == "erreur" and b.get("lectures") != {
                "premiere": str(a["obtenu"]), "seconde": str(b["obtenu"])}:
            raise ValueError(f"Lecture initiale perdue pour {i}.")


def parcours(references, avant, apres):
    """Séparer les modules déjà validés des exercices qui restent à relire."""
    controler(avant, apres)
    lignes = []
    for q, a, b in zip(references, avant, apres, strict=True):
        i = a["id"]
        if q["id"] != i or q["answer"] != a["attendu"]:
            raise ValueError(f"Corpus différent pour {i}.")
        ligne = dict(id=i, statut_sans_clic=a["statut"], obtenu_sans_clic=a["obtenu"])
        if b["statut"] == "exact":
            if b["obtenu"] != q["answer"] or not (b["commande"] or "").startswith("#eval "):
                raise ValueError(f"Calcul absent ou différent pour {i}.")
            ligne.update(origine=b.get("origine", "autonome"), valeur=str(b["obtenu"]))
            for champ in ("convention", "lectures", "question_posee"):
                if champ in b:
                    ligne[champ] = b[champ]
        lignes.append(ligne)
    return lignes


def publier(profil, ecrire):
    """Le diagnostic reçoit les conventions seulement après la mesure."""
    chemin = Path("docs/conventions.tsv")
    lignes = ["# Author : Dmytro Shytyi , date 21:12:2026",
              "# Numéro, valeur sous hypothèse, convention retenue."]
    for r in profil:
        if r.get("origine") == "scolaire":
            lignes.append(f"{r['id']}\t{r['obtenu']}\t{r['convention']}")
    texte = "\n".join(lignes) + "\n"
    if ecrire:
        chemin.write_text(texte, encoding="utf-8")
    elif texte != chemin.read_text(encoding="utf-8"):
        raise ValueError("Vérifier la liste des conventions dans docs/conventions.tsv.")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Les assertions du test doivent rester actives.")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ecrire", action="store_true", help="Reconstruire la liste des conventions.")
    parser.add_argument("--complet", action="store_true", help="Relire ensuite les cas en suspens.")
    args = parser.parse_args()
    dossier = Path("build/corpus-uk")
    simple = journal(dossier / "resultats.jsonl", 1319)
    profil = journal(dossier / "scolaire.jsonl", 1319)
    references = [json.loads(l) for l in (dossier / "gsm8k.jsonl").read_text(encoding="utf-8").splitlines()]
    lignes = parcours(references, simple, profil)
    gains = [r["id"] for r in lignes if r.get("origine") == "scolaire"]
    total = sum(l["statut"] == "exact" for l in profil)
    print("Gains sous hypothèse", len(gains), gains, "total", total)
    if sum(l["statut"] == "exact" for l in simple) < 1271 or total < 1303:
        raise SystemExit("Couverture autonome ou scolaire en recul.")
    publier(profil, args.ecrire)
    if args.complet:
        completer(references, lignes, dossier / "parcours-scolaire.jsonl")

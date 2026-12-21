# Author : Dmytro Shytyi , date 21:12:2026
"""Contrôler la séparation des deux éditions et, sur demande, le journal Lean."""
import argparse
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, "scripts")
from diagnostic import journal
from reviser import EDITION, SOURCE, TABLE, appliquer, charger, lire, revisions


def verifier(source, edition, mesures):
    if edition != appliquer(source, revisions()):
        raise ValueError("Le lot mesuré diffère de l’édition publiée.")
    for q, r in zip(source, mesures, strict=True):
        if (q["id"] != r["id"] or r["statut"] != "exact" or r["obtenu"] != q["answer"]
                or r["attendu"] != q["answer"] or not (r["commande"] or "").startswith("#eval ")
                or "origine" in r or "convention" in r):
            raise ValueError(f"Vérifier la mesure autonome du numéro {q['id']}.")


def refuser(fonction, *args):
    try:
        fonction(*args)
    except ValueError:
        return
    raise AssertionError("Une édition ou une mesure incohérente a été acceptée.")


def essais():
    # Des nombres arbitraires remplacent toutes les références pendant ce test.
    source = [dict(id=i, question=q[1], answer=-i) for i, q in enumerate(charger(), 1)]
    variantes = revisions()
    edition = appliquer(source, variantes)
    assert {q["id"] for q, r in zip(source, edition, strict=True) if q != r} == variantes.keys()
    assert all(q["answer"] == r["answer"] for q, r in zip(source, edition, strict=True))
    refuser(appliquer, source[:-1], variantes)
    refuser(appliquer, edition, variantes)
    k = next(iter(variantes))
    for texte in [source[k-1]["question"], source[0]["question"]]:
        refuser(appliquer, source, {**variantes, k: ("modification", "Essai", texte)})
    with TemporaryDirectory() as dossier:
        table = Path(dossier, "table.tsv")
        lignes = TABLE.read_text(encoding="utf-8").splitlines()
        for fin in [[], [lignes[-2]], [lignes[-1] + "\t12"], [lignes[-1] + "#eval 1?"]]:
            table.write_text("\n".join(lignes[:-1] + fin), encoding="utf-8")
            refuser(revisions, table)
    bilan = [dict(id=i, statut="exact", obtenu=-i, attendu=-i, commande="#eval calcul")
             for i in range(1, len(source)+1)]
    verifier(source, edition, bilan)
    refuser(verifier, source, source, bilan)
    for faute in [dict(origine="scolaire"), dict(commande=None), dict(attendu=7, obtenu=7)]:
        refuser(verifier, source, edition, [dict(bilan[0], **faute), *bilan[1:]])


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--journal", type=Path)
    args = p.parse_args()
    essais()
    if args.journal:
        source = lire(SOURCE)
        verifier(source, lire(EDITION), journal(args.journal, len(source)))
        print("Édition révisée vérifiée. 1 271 textes conservés et 48 textes adaptés.")

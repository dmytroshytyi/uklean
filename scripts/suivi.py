# Author : Dmytro Shytyi , date 21:12:2026
"""Reproduire le relevé hors ligne à partir des deux mesures sur questions seules."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from reviser import revisions
from diagnostic import FAMILLES, RAPPORT, charger, familles, journal

PAGE = Path("demo/Diagnostic.html")
BALISE = '<script id="donnees" type="application/json">\n'
BILAN = Path("docs/corpus.md")
STATUTS = ("exact", "erreur", "variable", "refus", "texte")


def actualiser(texte, simple, assiste, corpus):
    """Mettre à jour uniquement les trois champs issus du dernier rejeu."""
    cahier = charger()
    n = len(cahier)
    avant, apres = journal(simple, n), journal(assiste, n)
    exercices = [json.loads(l) for l in corpus.read_text(encoding="utf-8").splitlines()]
    resultats = {}
    for i, (a, b, q, ligne) in enumerate(zip(avant, apres, exercices, cahier, strict=True), 1):
        if (q["id"] != i or q["question"] != ligne[1] or q["answer"] != a["attendu"]
                or q["answer"] != b["attendu"] or "origine" in a
                or b.get("origine") not in {None, "proposition"}):
            raise ValueError(f"Vérifier la question, la référence et les modes pour {i}.")
        sortie = (a["statut"], a["obtenu"]) != (b["statut"], b["obtenu"])
        if sortie != (b.get("origine") == "proposition") or (sortie and a["statut"] != "refus"):
            raise ValueError(f"La proposition a changé une lecture existante pour {i}.")
        valeur = str(b["obtenu"]) if b["statut"] in {"exact", "erreur"} else "—"
        resultats[str(i)] = [a["statut"], b["statut"], valeur, str(q["answer"])]
    nouveau = []
    for ligne in texte.splitlines():
        if ligne.startswith("#"):
            nouveau.append(ligne)
            continue
        r = ligne.split("\t")
        valeurs = resultats.pop(r[0])
        if r[20] != valeurs[3]:
            raise ValueError(f"Corrigé modifié pour {r[0]}.")
        if "exact" in r[17:19] and any(x == "exact" and y != x for x, y in zip(r[17:19], valeurs)):
            raise ValueError(f"Régression sur la question {r[0]}.")
        r[17:20] = valeurs[:3]
        nouveau.append("\t".join(r))
    if any(v[:2] != ["exact", "exact"] for v in resultats.values()):
        raise ValueError("Régression parmi les questions résolues dès le départ.")
    return "\n".join(nouveau) + "\n"


def donnees(texte, bilan):
    cahier = charger()
    groupes = familles(len(cahier))
    # La page publie le type de clarification. La décision et les
    # réponses du test restent hors du compilateur et du lien de saisie.
    choix = {}
    for ligne in Path("tests/choix.tsv").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, mode, _ = ligne.split("\t")
        if numero in choix or mode not in {"?lecture oui", "?lecture non", "?condition oui",
                                          "?base oui", "?base non", "?semaines 4", "?semaines 5"}:
            raise ValueError(f"Vérifier la décision pour {numero}.")
        choix[numero] = "confirmation" if mode == "?condition oui" else "choix"
    conventions = {}
    for ligne in Path("docs/conventions.tsv").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, valeur, motif = ligne.split("\t")
        if numero in conventions or not motif.strip():
            raise ValueError(f"Vérifier la convention pour {numero}.")
        conventions[numero] = valeur, motif
    examens = {}
    for ligne in Path("docs/examen.tsv").read_text(encoding="utf-8").splitlines():
        if ligne.startswith("#"):
            continue
        numero, premier, second, raison, question = ligne.split("\t")
        if (numero in examens or premier == second or not raison or not question.endswith("?")
                or not re.fullmatch(r"[0-9]+(?:/[1-9][0-9]*)?", premier)):
            raise ValueError(f"Vérifier la paire de calculs du numéro {numero}.")
        examens[numero] = premier, second, raison, question
    variantes = revisions()
    lignes = []
    for ligne in texte.splitlines():
        if ligne.startswith("#"):
            continue
        r = ligne.split("\t")
        identifiant = r[0]
        cas = cahier[int(identifiant) - 1]
        if (len(r) != 21 or identifiant != cas[0] or r[11:13] != cas[2:4]
                or not re.fullmatch(r"(prose|tarifs)\.c#L[1-9][0-9]*", r[14])
                or not r[16] or r[1] not in STATUTS[1:] or r[17] not in STATUTS
                or r[18] not in STATUTS or (r[17] != r[18] and r[17] != "refus")
                or (r[18] == "exact") != (r[19] == r[20])
                or not re.fullmatch(r"-?\d+", r[20])
                or not re.fullmatch(r"-?\d+(/[1-9]\d*)?" if r[18] in ("exact", "erreur") else "—", r[19])):
            raise ValueError(f"Vérifier la ligne {identifiant} du relevé.")
        guidage = choix.pop(identifiant, "")
        if guidage and (r[18] != "refus" or r[13] != "-"):
            raise ValueError(f"Relire le diagnostic avant de proposer un choix pour {identifiant}.")
        valeur, motif = conventions.pop(identifiant, ("", ""))
        if ((motif and (r[17] not in {"erreur", "refus"} or valeur != r[20]))
                or (guidage and not motif)):
            raise ValueError(f"Convention incompatible pour {identifiant}.")
        variante = variantes.pop(int(identifiant), None)
        if bool(variante) != (r[17] != "exact") or (variante and variante[2] == cas[1]):
            raise ValueError(f"Vérifier la révision du numéro {identifiant}.")
        paire = examens.pop(identifiant, None)
        if bool(paire) != (r[17] in {"refus", "erreur"} and not motif) or (
                paire and (paire[1] != r[20] or (r[17] == "erreur" and paire[0] != r[19]))):
            raise ValueError(f"Vérifier les deux lectures du numéro {identifiant}.")
        lignes.append([*r, cas[1], guidage, motif, variante, paire])
    if examens:
        raise ValueError("Paire de calculs sans fiche de diagnostic.")
    if variantes:
        raise ValueError("Révision sans fiche de diagnostic.")
    if choix or conventions:
        raise ValueError("Décision ou convention sans fiche de diagnostic.")
    if (len(groupes) != 786 or len({r[14] for r in lignes}) != 40
            or [int(r[0]) for r in lignes] != sorted(map(int, groupes))):
        raise ValueError("Le périmètre historique du relevé a changé.")
    # Les questions déjà résolues dès le départ ne figurent pas dans le tableau.
    for indice, nom in [(17, "Lecteur autonome"), (18, "Lecteur puis proposition après refus"),
                        (23, "Profil scolaire")]:
        if indice == 23:
            comptes = Counter("exact" if r[23] else r[17] for r in lignes)
        else:
            comptes = Counter(r[indice] for r in lignes)
        comptes["exact"] += len(cahier) - len(lignes)
        valeurs = " | ".join(str(comptes[k]) for k in STATUTS)
        if f"| {nom} | {valeurs} |" not in bilan.splitlines():
            raise ValueError(f"Vérifier les cinq comptes publiés pour {nom}.")
    # Un énoncé ne doit pas pouvoir fermer le bloc de données du document.
    return json.dumps([FAMILLES, lignes], ensure_ascii=False).replace("<", r"\u003c")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    groupe = p.add_mutually_exclusive_group()
    groupe.add_argument("--ecrire", action="store_true", help="Reconstruire la page depuis le relevé.")
    groupe.add_argument("--actualiser", type=Path, nargs=2, metavar=("AUTONOME", "ASSISTE"),
                        help="Contrôler les deux journaux puis mettre à jour le relevé et la page.")
    p.add_argument("--corpus", type=Path, default=Path("build/corpus-uk/gsm8k.jsonl"))
    args = p.parse_args()
    texte = RAPPORT.read_text(encoding="utf-8")
    page = PAGE.read_text(encoding="utf-8")
    if args.actualiser:
        texte = actualiser(texte, *args.actualiser, args.corpus)
    avant, suite = page.split(BALISE)
    _, apres = suite.split("</script>", 1)
    bloc = donnees(texte, BILAN.read_text(encoding="utf-8"))
    resultat = avant + BALISE + bloc + "\n</script>" + apres
    if args.actualiser:
        RAPPORT.write_text(texte, encoding="utf-8")
    if args.ecrire or args.actualiser:
        PAGE.write_text(resultat, encoding="utf-8")
    elif resultat != page:
        raise SystemExit("Exécuter python3 -B scripts/suivi.py --ecrire.")


if __name__ == "__main__":
    main()

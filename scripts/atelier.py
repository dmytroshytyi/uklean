# Author : Dmytro Shytyi , date 20:12:2026
"""Préparer la page autonome ou vérifier les données déjà intégrées."""
from pathlib import Path
import hashlib
import json
import subprocess as sp
import sys
import cahier

page = Path("demo/Atelier.html")
html = page.read_text(encoding="utf-8")
regles = Path("regles/recits.tsv").read_bytes()
exemples = {}
journaux = {}
if sp.check_output(["lean", "-g"], text=True).strip() != "6be762c4573d467cf3159beda61a8e74cc269a36":
    raise SystemExit("Lean 4.37.1 requis.")
automatiques = ("geometrie", "prose", "algebre", "fractions", "remise", "reseau", "repetitions", "ipv4", "mtu", "automate", "calculatrice", "paquet", "dependances", "conversions", "points", "synthese", "ambiguite", "contraintes", "trajet", "discours", "inference", "groupes", "support", "volume")
for nom in ("poeme", "calcul", "partage", "pommes", "livres", "lots", *automatiques):
    lignes = Path(f"exemples/recits/{nom}.txt").read_text(encoding="utf-8").splitlines()[1:]
    commande = ["build/uklean", "semantique"]
    if nom in automatiques:
        commande.append("--auto")
    source = sp.check_output(commande, text=True,
                             input="\n".join(lignes) + ("" if nom in ("discours", "inference", "groupes", "support", "volume") else "\n"), timeout=60)
    if "\n#eval " not in source:
        cible = " ⟨0, by decide⟩" if "theorem cible_possible " in source else ""
        source += f"\n#eval Deduction.quantite\n#eval Deduction.decompte{cible}\n"
    sortie = sp.check_output(["lean", "--stdin", "-DwarningAsError=true"],
                             text=True, input=source, timeout=40)
    journaux[hashlib.sha256(source.encode()).hexdigest()] = sortie.strip()
    if nom in automatiques:
        exemples[nom] = ["\n".join(lignes), "", ""]
        continue
    n = len(lignes) // 3
    if n == 0 or n * 3 != len(lignes):
        raise SystemExit(f"Trois blocs attendus pour {nom}.")
    exemples[nom] = ["\n".join(lignes[i:i+n]) for i in range(0, len(lignes), n)]

formes = [l.split("\t")[4:] for l in regles.decode().splitlines()
          if not l.startswith("#") and l.count("\t") == 6]


def injecter(texte, cle, contenu):
    balise = f'<script id="{cle}">\n'
    if texte.count(balise) != 1 or "</script" in contenu.lower():
        raise SystemExit(f"Bloc de script incorrect pour {cle}.")
    avant, suite = texte.split(balise)
    _, apres = suite.split("</script>", 1)
    return avant + balise + contenu.rstrip() + "\n</script>" + apres


donnees = ("const journaux=" + json.dumps(journaux, indent=2) + ";\n" +
           "const exemples=" + json.dumps(exemples, ensure_ascii=False, indent=2) +
           ";\nconst formules=" + json.dumps(formes, ensure_ascii=False) + ";\n")
resultat = injecter(html, "donnees", donnees)
if sys.argv[1:] == ["--ecrire"]:
    moteur = Path("build/wasm/uklean.js").read_text(encoding="utf-8")
    resultat = injecter(resultat, "moteur", moteur)
    resultat = injecter(resultat, "exercices", 'const exercicesGzip="' + cahier.compacter() + '";')
elif sys.argv[1:] or resultat != html:
    raise SystemExit("Recréer les données avec make atelier-web.")
cahier.verifier(resultat)
if "// SHA-256 de regles/recits.tsv " + hashlib.sha256(regles).hexdigest() not in resultat:
    raise SystemExit("Recompiler les règles avec make atelier-web.")
if resultat != html:
    page.write_text(resultat, encoding="utf-8")

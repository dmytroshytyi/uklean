# Author : Dmytro Shytyi , date 21:12:2026
"""Mesurer hors ligne l'accord entre les réponses de l'atelier et un corpus NLI local."""
import argparse
from collections import Counter
from hashlib import sha256
import json
import os
from pathlib import Path
import re

from playwright.sync_api import sync_playwright


CLASSES = {"0": "affirmé", "1": "ouvert", "2": "nié"}
DECISIONS = ("affirmé", "nié")


def lire(source):
    """Lire le TSV ukrainien, l'export de validation SNLI ou les questions déjà préparées."""
    lignes = source.decode("utf-8-sig").splitlines()
    if not lignes:
        raise ValueError("Corpus vide")
    entete = lignes[0] == "premise\thypothesis\tlabels"
    textes, references = [], []
    for i, ligne in enumerate(lignes[int(entete):], 1):
        champs = ligne.split("\t")
        if len(champs) != 3 or not all(c.strip() for c in champs):
            raise ValueError(f"Trois champs non vides attendus pour la paire {i}")
        if not entete and champs[1] in CLASSES.values():
            numero, classe, texte = champs
            if numero != str(i):
                raise ValueError(f"Numéro incorrect pour la paire {i}")
        else:
            if entete:
                p, h, etiquette = champs
            else:
                etiquette, p, h = champs
            classe = CLASSES[etiquette]
            # Préserver la casse des noms propres et éviter une double interrogation.
            p, h = p.rstrip(" .!?…"), h.rstrip(" .!?…")
            question = h if h.startswith("Чи ") else "Чи " + h
            texte = f"{p}. {question}?"
        textes.append(texte)
        references.append(classe)
    if not textes:
        raise ValueError("Aucune paire")
    return textes, references


# Le navigateur reçoit les textes seuls et renvoie le statut proposé avant exécution de Lean.
LOT = r"""async textes => {
  const reponses = [];
  for (const texte of textes) {
    const champ = document.getElementById("uk");
    champ.value = texte;
    champ.dispatchEvent(new Event("input"));
    clearTimeout(minuterie);
    await compiler();
    if (document.getElementById("avecCahier")?.checked) throw Error("Cahier actif");
    const code = document.getElementById("code").textContent;
    const statut = code.match(/^-- Statut proposé (.+)$/m)?.[1];
    if (!code) reponses.push("refus");
    else if (!statut || !code.includes("namespace Discours")) reponses.push("autre");
    else if (statut.includes(" / ")) reponses.push("multiple");
    else {
      const formule = document.getElementById("formule");
      if (formule.hidden || formule.textContent !== m.etatsLogiques[statut])
        throw Error("Désaccord entre le statut et le résultat affiché");
      reponses.push(statut);
    }
  }
  return reponses;
}"""


def interroger(html, textes):
    # Retirer physiquement le cahier de la copie en mémoire avant le chargement.
    contenu, n = re.subn(r'const exercicesGzip="[^"]*";', 'const exercicesGzip="";', html.decode())
    if n > 1 or (not n and "const exercicesGzip" in contenu):
        raise ValueError("Impossible de désactiver le cahier")
    with sync_playwright() as moteur:
        navigateur = moteur.chromium.launch(executable_path=os.getenv("CHROMIUM"))
        version = navigateur.version
        page = navigateur.new_page(offline=True, service_workers="block")
        page.goto("about:blank#libre")
        page.set_content(contenu)
        page.evaluate("""() => {
          if (document.getElementById("avecCahier")) document.getElementById("avecCahier").checked = false;
          proposerCahier = async () => {};
        }""")
        sorties = []
        for i in range(0, len(textes), 128):
            sorties.extend(page.evaluate(LOT, textes[i:i + 128]))
        navigateur.close()
    return sorties, version


def scores(paires):
    exact = sum(a == b for a, b in paires)
    decisions = sum(b in DECISIONS for a, b in paires)
    justes = sum(a == b and b in DECISIONS for a, b in paires)
    matrice = {a: dict(Counter(y for x, y in paires if x == a)) for a in CLASSES.values()}
    return dict(n=len(paires), exact=exact, decisions=decisions, justes=justes,
                couverture=decisions / len(paires), precision=justes / decisions if decisions else None,
                attendu_obtenu=matrice)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("corpus", type=Path, help="Fichier TSV local")
    parser.add_argument("--page", type=Path, default=Path("demo/Atelier.html"))
    args = parser.parse_args()
    source, html = args.corpus.read_bytes(), args.page.read_bytes()
    textes, references = lire(source)
    sorties, version = interroger(html, textes)
    paires = list(zip(references, sorties, strict=True))
    premiers, divergences = {}, set()
    for texte, paire in zip(textes, paires, strict=True):
        reference, sortie = premiers.setdefault(texte, paire)
        if sortie != paire[1]:
            raise ValueError("Réponses différentes pour une même entrée")
        if reference != paire[0]:
            divergences.add(texte)
    entrees = "".join(t + "\n" for t in textes).encode()
    journal = "".join(f"{i}\t{s}\n" for i, s in enumerate(sorties, 1)).encode()
    bilan = dict(chromium=version, page_sha256=sha256(html).hexdigest(),
                 source_sha256=sha256(source).hexdigest(), entrees_sha256=sha256(entrees).hexdigest(),
                 sorties_sha256=sha256(journal).hexdigest(), annotations_divergentes=len(divergences),
                 complet=scores(paires), distinct=scores(list(premiers.values())))
    print(json.dumps(bilan, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()

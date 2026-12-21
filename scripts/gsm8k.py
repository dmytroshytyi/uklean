# Author : Dmytro Shytyi , date 21:12:2026
"""Préparer les questions ukrainiennes et les réponses entières du test GSM8K."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

import pyarrow.parquet as pq

REVISION = "bb184cdb7b0d7abc91f544bd37a16cc193327a04"
URL = ("https://huggingface.co/datasets/INSAIT-Institute/gsm8k_ukr/"
       f"resolve/{REVISION}/data/test-00000-of-00001.parquet")
EMPREINTE = "130067a5444d11189aac97986a90f4de1d6e4e58e0fbd2763b4096d42fb305b8"
DOSSIER = Path("build/corpus-uk")


def entier(solution):
    # Seul le champ final fait foi. Les milliers utilisent une virgule
    # ou une espace. Un point final apparaît dans une des réponses.
    _, marque, texte = solution.rpartition("####")
    texte = texte.strip()
    if not marque or not re.fullmatch(r"-?(?:[0-9]+|[0-9]{1,3}(?:[ ,][0-9]{3})+)\.?", texte):
        raise ValueError(f"Réponse finale invalide {texte!r}.")
    return int(texte.rstrip(".").replace(",", "").replace(" ", ""))


def preparer():
    DOSSIER.mkdir(parents=True, exist_ok=True)
    source = DOSSIER / "gsm.parquet"
    with TemporaryDirectory(dir=DOSSIER) as dossier:
        if not source.exists():
            recu = Path(dossier) / "gsm.parquet"
            subprocess.run(["curl", "--proto", "=https", "--retry", "2", "-fsSL",
                            "--max-time", "90", "-o", recu, URL], check=True)
        else:
            recu = source
        if hashlib.sha256(recu.read_bytes()).hexdigest() != EMPREINTE:
            raise ValueError("Empreinte du fichier GSM8K ukrainien incorrecte.")
        if recu != source:
            recu.replace(source)
        lignes = pq.read_table(source, columns=["question", "answer"]).to_pylist()
        if len(lignes) != 1319 or len({l["question"] for l in lignes}) != 1319:
            raise ValueError("Jeu de questions incomplet ou dupliqué.")
        fichier = Path(dossier) / "gsm8k.jsonl"
        with fichier.open("w", encoding="utf-8", newline="\n") as sortie:
            for i, ligne in enumerate(lignes, start=1):
                solution = ligne["answer"]
                objet = {"id": i, "question": ligne["question"], "answer": entier(solution),
                         "annotations": len(re.findall(r"<<[^<>]+>>", solution))}
                print(json.dumps(objet, ensure_ascii=False), file=sortie)
        fichier.replace(DOSSIER / fichier.name)


if __name__ == "__main__":
    preparer()

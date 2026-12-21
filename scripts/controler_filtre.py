# Author : Dmytro Shytyi , date 21:12:2026
"""Rejouer les octets et contrôler le C sans lancer uklean ni son module Lean."""
import argparse
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory


def certificat(texte):
    # La seule interpolation externe est une suite d'entiers 0..255.
    debut = Path("politique/Certificat.lean").read_text(encoding="utf-8")
    fin = Path("politique/Extraction.lean").read_text(encoding="utf-8")
    return debut + f"""
def brut : List UInt8 := [{','.join(map(str, texte))}]
def politique := (Grammaire.lireUkrainien brut).getD ⟨0, 0, 0, 0⟩
theorem lecture : verifier brut politique = true := by decide +kernel
theorem morphologie : verifierLexique brut lexiqueAttendu = true := by decide +kernel
theorem sens (t l : Nat) :
    analyserAvecLexique brut lexiqueAttendu t l ↔ accepte politique t l :=
  sensCertifie _ _ _ lecture morphologie t l

""" + fin


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("filtre", type=Path)
    args = parser.parse_args()
    with args.original.open("rb") as f:
        source = f.read(256)
    if not 0 < len(source) < 256:
        parser.error("Une ligne ukrainienne attendue.")
    ligne = source[:-2] if source.endswith(b"\r\n") else source.removesuffix(b"\n")
    with TemporaryDirectory() as dossier:
        module = Path(dossier)/"Controle.lean"
        module.write_text(certificat(ligne), encoding="utf-8")
        r = run(["lean", "-DwarningAsError=true", "--run", module, args.filtre.resolve()], timeout=60)
        raise SystemExit(r.returncode)

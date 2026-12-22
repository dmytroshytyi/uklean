# Author : Dmytro Shytyi , date 22:12:2026
"""Préparer les données compressées et la liste fermée de fichiers du lanceur C."""
from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess

dossier = Path("build/distribution")
lean = Path("build/lean-4.37.1-linux")
version = Path("distribution/version").read_text().splitlines()[-1]
if not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+", version):
    raise ValueError("Version attendue de la forme v1.2.3.")
revision = subprocess.check_output([lean / "bin/lean", "-g"], text=True).strip()
if revision != "6be762c4573d467cf3159beda61a8e74cc269a36":
    raise ValueError("Révision de Lean inattendue.")

with (dossier / "LICENCES").open("wb") as sortie:
    for source in ["NOTICE", "LICENSE", "docs/dependances.md", "tiers/cbmc/LICENSE",
                   lean / "LICENSE", lean / "LICENSES", "/usr/share/doc/libssl-dev/copyright",
                   "/usr/share/doc/libzstd-dev/copyright", "/usr/share/doc/zlib1g-dev/copyright"]:
        sortie.write(f"\n{source}\n\n".encode())
        sortie.write(Path(source).read_bytes())

fichiers = {nom: Path(nom) for nom in [
    "build/dict_corp_vis.txt", "build/noms.tsv", "build/lemmes.tsv",
    "tiers/dict_uk/data/sem/adj.csv", "tiers/dict_uk/data/sem/noun.csv",
    "regles/recits.tsv", "exemples/cahier.tsv", "exemples/lectures.tsv", "demo/Atelier.html"]}
fichiers["LICENCES"] = dossier / "LICENCES"
fichiers["bin/cbmc"] = Path("build/verificateur-c")
fichiers["bin/gcc"] = dossier / "preprocesseur"
fichiers["include/clang/assert.h"] = Path("distribution/assert.h")

# Le projet importe Std et Init. Lake, les sources et les objets de
# compilation de Lean ne sont pas utilisés pour vérifier les modules.
for nom in ["bin/lean", "bin/clang", "lib/libclang-cpp.so.23.1", "lib/libLLVM.so.23.1",
            "lib/libc++.so.1", "lib/libc++abi.so.1", "lib/libunwind.so.1",
            "lib/libgcc_s.so.1", "lib/libz.so.1", "lib/libatomic.so.1",
            "lib/lean/libInit_shared.so", "lib/lean/libleanshared*.so", "include/clang/*.h",
            "lib/lean/Init.*", "lib/lean/Std.*", "lib/lean/Init/**/*", "lib/lean/Std/**/*"]:
    sources = list(lean.glob(nom))
    if not sources:
        raise FileNotFoundError(nom)
    for source in sources:
        if source.is_file() and source.suffix != ".ilean":
            fichiers[str(source.relative_to(lean))] = source

archive = dossier / "donnees.zst"
lignes = []
with subprocess.Popen(["zstd", "-q", "-T2", "-6", "-f", "-o", archive],
                      stdin=subprocess.PIPE) as zstd:
    with zstd.stdin as flux:
        for nom, source in sorted(fichiers.items()):
            if not re.fullmatch("[a-zA-Z0-9_+./-]+", nom) or nom.startswith("/") or ".." in nom:
                raise ValueError(nom)
            taille = source.stat().st_size
            lignes.append(f'    {{"{nom}", {taille}, {0o700 if nom.startswith("bin/") else 0o600}}},\n')
            with source.open("rb") as f:
                shutil.copyfileobj(f, flux, 1024 * 1024)
    if zstd.wait():
        raise RuntimeError("Échec de la compression.")

empreinte = sha256()
with archive.open("rb") as f:
    for bloc in iter(lambda: f.read(1024 * 1024), b""):
        empreinte.update(bloc)
liste = "".join(lignes)
cle = sha256(empreinte.digest() + liste.encode()).hexdigest()
(dossier / "inventaire.inc").write_text(
    f'#define VERSION "{version}"\n#define CLE "{cle}"\n'
    f'#define EMPREINTE "{empreinte.hexdigest()}"\n'
    'static const Fichier fichiers[] = {\n' + liste + '};\n', encoding="utf-8")
print(len(lignes), "fichiers intégrés.")

#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
# Exécuter avec sh demo/wasm/construire.sh après make vesum.
set -eu
ici=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
cd "$ici/../.."
dossier=$PWD/build/wasm
mkdir -p "$dossier"
tmp=$(mktemp -d "$dossier/preparation.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM

# Utiliser un instantané des règles pour la validation et la génération.
make build/relations.inc build/don.inc build/ferme.inc build/pareto.inc build/continu.inc build/ipv4.inc build/inference.inc build/geometrie.inc build/noms.tsv build/lemmes.tsv build/verbes.inc build/destinataires.inc build/datifs.inc build/genitifs.inc build/genres.inc
cp regles/recits.tsv "$tmp/recits.tsv"
options="-std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror"
cc $options -O2 -Isrc -Ibuild src/geometrie.c src/numeraux.c "$ici/navigateur.c" src/mots.c src/morpho.c src/noms.c -lcrypto -o "$tmp/valider"
"$tmp/valider" "$tmp/recits.tsv" build/dict_corp_vis.txt
python3 - "$tmp" <<'PY'
from pathlib import Path
import sys
dossier = Path(sys.argv[1])
octets = (dossier / "recits.tsv").read_bytes()
(dossier / "regles.inc").write_text("static char regles[] = {" + ",".join(map(str, octets)) + "};\n")
PY

# La première construction télécharge le compilateur officiel pour Linux x86_64.
sdk=${WASI_SDK_PATH:-"$dossier/sdk"}
if test ! -x "$sdk/bin/clang"; then
    test -z "${WASI_SDK_PATH:-}" && test "$(uname -sm)" = "Linux x86_64" || {
        echo "Indiquer un dossier WASI_SDK_PATH contenant WASI SDK 35.0." >&2
        exit 1
    }
    url=https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-35/wasi-sdk-35.0-x86_64-linux.tar.gz
    somme=92848e3c1e3ba924d88489232ab916af7e7ff143ae9dd5f0e437ee0ba4e88d72
    curl --proto '=https' --retry 2 -fsSL "$url" -o "$tmp/sdk.tar.gz"
    printf '%s  %s\n' "$somme" "$tmp/sdk.tar.gz" | sha256sum --check
    mkdir "$tmp/sdk"
    tar -xzf "$tmp/sdk.tar.gz" --strip-components=1 -C "$tmp/sdk"
    mv -T "$tmp/sdk" "$sdk"
fi
test "$(head -n 1 "$sdk/VERSION")" = '35.0+m' || {
    echo "WASI SDK 35.0 requis." >&2
    exit 1
}

"$sdk/bin/clang" $options -I"$tmp" -Isrc -Oz -flto -mexec-model=reactor \
    -Wl,--strip-all,-z,stack-size=524288,--export=saisie,--export=source,--export=capacite,--export=generer_source,--export=reserver_noms \
    "$ici/navigateur.c" src/mots.c src/dag.c src/deduction.c src/calcul.c src/probleme.c \
    src/geometrie.c src/figure.c src/traduire_figure.c \
    src/noms.c -Ibuild src/libre.c src/relations.c src/relations_*.c src/texte.c src/prose.c src/ferme.c src/ages.c src/tarifs.c src/ir_*.c src/registre_*.c src/formule.c src/parts.c src/ventes.c \
    src/comparaisons.c src/achats.c src/durees.c src/groupes.c src/moyennes.c src/mesures.c \
    src/trajets.c src/scene.c src/distribution.c src/volume.c src/discours.c src/dependances.c src/classes.c src/inference.c src/synthese.c src/exemples.c src/induction.c src/faits.c \
    src/definitions.c src/conversions.c src/poids.c \
    src/ecole.c src/intention.c src/automate.c src/paquets.c src/egalites.c src/dimensions.c src/divisibilite.c src/situations.c \
    src/reformuler.c src/don.c src/transferts.c src/reseau.c src/repartition.c src/cadences.c src/commerce.c \
    src/inventaire.c src/numeraux.c src/etiquettes.c -o "$tmp/uklean.wasm"

# Joindre le module, le lexique et leurs notices au même script autonome.
python3 -B - "$tmp" "$ici" <<'PY'
from pathlib import Path
import base64
import gzip
import hashlib
import sys
sys.path.insert(0, "scripts")
from compacter import EMPREINTE, VERBES, compacter

dossier, sources = map(Path, sys.argv[1:])
noms, taille = compacter()
verbes, taille_verbes = compacter(Path("build/lemmes.tsv"), VERBES)
octets = (dossier / "uklean.wasm").read_bytes()
binaire = base64.b64encode(gzip.compress(octets, mtime=0)).decode()
empreinte = hashlib.sha256((dossier / "recits.tsv").read_bytes()).hexdigest()
texte = (sources / "interface.js").read_text().replace("__MODULE_WASM__", binaire)
texte = texte.replace("__NOMS_GZIP__", base64.b64encode(noms).decode())
texte = texte.replace("__TAILLE_NOMS__", str(taille))
texte = texte.replace("__VERBES_GZIP__", base64.b64encode(verbes).decode())
texte = texte.replace("__TAILLE_VERBES__", str(taille_verbes))
texte += "// SHA-256 de build/lemmes.tsv " + VERBES + "\n"
texte += "// Index extrait, normalisé et compressé à partir de VESUM 6.8.6 sous CC BY-NC-SA 4.0.\n"
texte += "// SHA-256 de build/noms.tsv " + EMPREINTE + "\n"
texte += "// SHA-256 de regles/recits.tsv " + empreinte + "\n"
for chemin in (Path("NOTICE"), sources / "LICENCES.txt"):
    texte += "".join(("// " + ligne).rstrip() + "\n" for ligne in chemin.read_text().splitlines())
if "</script" in texte.lower():
    raise SystemExit("Fin de script inattendue.")
(dossier / "uklean.js").write_text(texte)
PY
mv -T "$tmp/uklean.wasm" "$dossier/uklean.wasm"
mv -T "$tmp/uklean.js" "$dossier/uklean.js"
echo "Compilateur généré dans build/wasm/uklean.js"

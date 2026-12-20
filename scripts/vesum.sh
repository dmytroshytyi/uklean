#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
# Récupère les données externes. Voir docs/vesum.md avant toute utilisation.
set -eu
mkdir -p build
tmp=$(mktemp -d build/vesum.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
url=https://github.com/brown-uk/dict_uk/releases/download/v6.8.6/dict_corp_vis.txt.bz2
digest=e33803783ac138e6f3af2cf0e9428ba146c0ecfda7f5c41fe83ae00c7af24be9
curl --proto '=https' -fsSL --retry 2 -o "$tmp/dict.bz2" "$url"
printf '%s  %s\n' "$digest" "$tmp/dict.bz2" | sha256sum --check --status
bzip2 -dc "$tmp/dict.bz2" > "$tmp/dict.txt"
mv -f "$tmp/dict.txt" build/dict_corp_vis.txt

#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
# Installer la distribution officielle dans le dossier du projet.
set -eu
test "$(uname -sm)" = 'Linux x86_64' || { echo "Linux x86_64 requis." >&2; exit 1; }
mkdir -p build
tmp=$(mktemp -d build/lean.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
version=4.37.1
nom=lean-$version-linux
test ! -e "build/$nom" || { echo "Dossier build/$nom déjà présent." >&2; exit 1; }
url=https://github.com/leanprover/lean4/releases/download/v$version/$nom.tar.zst
somme=dd354d8f12414de3ca9c53290c70c38f4272bd6d6c9b659da24fd3438873bea1
curl --proto '=https' --retry 2 -fsSL "$url" -o "$tmp/lean.tar.zst"
printf '%s  %s\n' "$somme" "$tmp/lean.tar.zst" | sha256sum --check
tar --zstd -xf "$tmp/lean.tar.zst" -C "$tmp"
test "$("$tmp/$nom/bin/lean" -g)" = 6be762c4573d467cf3159beda61a8e74cc269a36
mv -T "$tmp/$nom" "build/$nom"

#!/bin/sh
# Author : Dmytro Shytyi , date 21:12:2026
# Distribution officielle pour le travail de vérification sous Ubuntu 24.04.
set -eu
mkdir -p build
tmp=$(mktemp -d build/cbmc.XXXXXXXX)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
url=https://github.com/diffblue/cbmc/releases/download/cbmc-6.11.0/ubuntu-24.04-cbmc-6.11.0-Linux.deb
curl --proto '=https' --proto-redir '=https' --retry 2 -fsSL "$url" -o "$tmp/cbmc.deb"
printf '%s  %s\n' b3721aa541038384d7801ea3aeabbcddc3e8845ac8f1cbff637cf8dec7481ac8 "$tmp/cbmc.deb" | sha256sum --check
dpkg-deb -x "$tmp/cbmc.deb" "$tmp/paquet"
install -m 755 "$tmp/paquet/usr/bin/cbmc" build/verificateur-c

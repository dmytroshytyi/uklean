#!/usr/bin/env bash
# Author : Dmytro Shytyi , date 22:12:2026
# Installer la publication officielle et son atelier sur une machine systemd.
set -euo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
umask 077

version=v0.1.1
empreinte=daa0b963a230576cba2ffdb1ce92308f8a3dc6f1f347df8564d399d8edf1627b
signature="uklean | Auteur : Dmytro Shytyi"
# L’ancienne unité et son exécutable doivent tous deux être intacts.
unite_v010=4efc636f1b0b2373a29f45b7a1ca6bcc1f97db55edc1985175d6040f2fbfd005
binaire_v010=4146fb196444cb590728d4e04a48ad1883361814922721f376f6786f11bc8a6a
programme=/usr/local/bin/uklean
service=uklean.service
unite=/etc/systemd/system/$service

erreur() { printf '%s\n' "$*" >&2; exit 1; }
present() { [[ -e $1 || -L $1 ]]; }
verifier() {
    printf '%s  %s\n' "$empreinte" "$1" | sha256sum --check --status ||
        erreur "Empreinte SHA-256 incorrecte pour uklean $version."
}

decrire() {
    cat <<'UNITE'
# Author : Dmytro Shytyi , date 22:12:2026
# Géré par install-service.sh du projet uklean.
[Unit]
Description=Atelier local uklean | Auteur : Dmytro Shytyi
StartLimitIntervalSec=300
StartLimitBurst=3

[Service]
Type=exec
DynamicUser=yes
User=uklean-atelier
CacheDirectory=uklean-atelier
CacheDirectoryMode=0700
Environment=XDG_CACHE_HOME=/var/cache/uklean-atelier
ExecStart=/usr/local/bin/uklean atelier
ExecStartPost=/usr/bin/curl --disable --noproxy * --silent --fail --retry 90 --retry-connrefused --retry-delay 1 --max-time 10 --output /dev/null http://127.0.0.1:8765/
TimeoutStartSec=120
Restart=on-failure
RestartSec=5
UMask=0077
NoNewPrivileges=yes
CapabilityBoundingSet=
PrivateDevices=yes
PrivateTmp=yes
ProtectHome=yes
ProtectSystem=strict
RestrictAddressFamilies=AF_UNIX AF_INET

[Install]
WantedBy=multi-user.target
UNITE
}

usage="$signature
Usage : sudo bash install-service.sh [uklean-linux-x86_64 | --uninstall]
        bash install-service.sh --unit"
(( $# <= 1 )) || erreur "$usage"
case ${1:-} in
    --help|-h) echo "$usage"; exit 0 ;;
    --unit) decrire; exit 0 ;;
    --uninstall) ;;
    -*) erreur "$usage" ;;
    ?*) [[ -f $1 ]] || erreur "Fichier introuvable." ;;
esac
printf '%s\n' "$signature" >&2
(( EUID == 0 )) || erreur "Exécuter le script avec sudo."
[[ $(uname -sm) == 'Linux x86_64' && -d /run/systemd/system ]] ||
    erreur "Linux x86-64 avec systemd actif est requis."
exec 9>/run/uklean-install.lock
flock -n 9 || erreur "Une installation est déjà en cours."

# Ne jamais remplacer une installation manuelle ou un lien.
existant=0
migration=0
if present "$unite"; then
    [[ -f $unite && ! -L $unite && -f $programme && ! -L $programme ]] ||
        erreur "Installation différente. Vérifier $unite et $programme."
    if decrire | cmp -s - "$unite"; then
        verifier "$programme"
    elif printf '%s  %s\n' "$unite_v010" "$unite" "$binaire_v010" "$programme" |
         sha256sum --check --status; then
        migration=1
    else
        erreur "Unité ou exécutable modifié. Vérifier $unite et $programme."
    fi
    existant=1
fi

retirer() {
    systemctl disable --now "$service"
    systemctl clean --what=cache "$service"
    rm -f -- "$unite" "$programme"
    systemctl daemon-reload
}

if [[ ${1:-} == --uninstall ]]; then
    if (( existant )); then retirer; fi
    echo "Service uklean désinstallé."
    exit 0
fi

if (( (! existant || migration) && ! $# )); then
    [[ -f ./uklean-linux-x86_64 ]] ||
        erreur "Télécharger $version depuis GitHub Releases puis exécuter sudo bash install-service.sh ./uklean-linux-x86_64"
    set -- ./uklean-linux-x86_64
fi
[[ -x /usr/bin/curl ]] || erreur "Installer curl."
if (( ! existant )); then
    if present "$programme" || systemctl cat "$service" >/dev/null 2>&1 ||
        present /var/cache/uklean-atelier || present /var/cache/private/uklean-atelier ||
        getent passwd uklean-atelier >/dev/null; then
        erreur "Le programme, le service, le cache ou le compte existe déjà."
    fi
fi
actif=0
if systemctl is-active --quiet "$service"; then
    actif=1
else
    ecoute=$(ss -H -ltn 'sport = :8765')
    [[ -z $ecoute ]] || erreur "Libérer le port 8765 avant de démarrer l’atelier."
fi

# Valider la copie privée avant de rendre le programme exécutable.
[[ -d /usr/local/bin ]] || install -d -m 0755 /usr/local/bin
travail=$(mktemp -d /usr/local/bin/.uklean.XXXXXXXX)
annuler=0
nettoyer() {
    if (( annuler )); then
        echo "Échec du démarrage. Consulter journalctl -u uklean.service." >&2
        if (( migration )); then
            echo "Restauration de uklean v0.1.0." >&2
            if [[ ! $travail/ancien -ef $programme ]]; then
                mv -T "$travail/ancien" "$programme"
            fi
            install -m 0644 "$travail/ancienne-unite" "$unite"
            systemctl daemon-reload
            if (( actif )); then
                systemctl reset-failed "$service" || true
                systemctl restart "$service"
            fi
        else
            retirer
        fi
    fi
    rm -rf -- "$travail"
}
trap nettoyer EXIT
trap 'exit 1' HUP INT TERM
if (( $# )); then
    cp -- "$1" "$travail/uklean"
fi
if [[ -f $travail/uklean ]]; then verifier "$travail/uklean"; fi
if (( ! existant || migration )); then
    decrire > "$travail/$service"
    chmod 0755 "$travail/uklean"
    if (( migration )); then
        # Conserver le programme en cours jusqu’à la réponse du nouvel atelier.
        ln -- "$programme" "$travail/ancien"
        cp -- "$unite" "$travail/ancienne-unite"
        annuler=1
    fi
    install -m 0644 "$travail/$service" "$unite"
    annuler=1
    mv -T "$travail/uklean" "$programme"
    systemctl daemon-reload
    if (( migration )); then systemctl try-restart "$service"; fi
fi
systemctl enable --now "$service"
systemctl is-active --quiet "$service"
annuler=0
echo "Atelier uklean $version disponible sur http://127.0.0.1:8765/"

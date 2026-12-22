#!/usr/bin/env bash
# Author : Dmytro Shytyi , date 22:12:2026
# Exécuter uniquement sur la machine temporaire vierge de la CI.
set -euo pipefail
[[ ${GITHUB_ACTIONS:-} == true && ${RUNNER_ENVIRONMENT:-} == github-hosted ]]
programme=/usr/local/bin/uklean
unite=/etc/systemd/system/uklean.service
cache=/var/cache/uklean-atelier
[[ ! -e $programme && ! -e $unite && ! -e $cache ]]
installer() { sudo bash install-service.sh "$@"; }
refuser() { if installer "$@"; then echo "Refus attendu." >&2; exit 1; fi; }
controle() {
    systemctl is-enabled --quiet uklean.service
    systemctl is-active --quiet uklean.service
    pid=$(systemctl show -p MainPID --value uklean.service)
    [[ $(ps -o uid= -p "$pid" | tr -d ' ') =~ ^[1-9][0-9]*$ ]]
    [[ $(ss -H -ltn 'sport = :8765' | awk '{print $4}') == 127.0.0.1:8765 ]]
    local adresse=http://127.0.0.1:8765
    local question='В Олени було 12 яблук. Олені віддала Оксана 5 яблук. Скільки яблук тепер має Олена?'
    reponse=$(curl --noproxy '*' -fsS --max-time 60 -H "Origin: $adresse" \
        -H 'Content-Type: text/plain;charset=UTF-8' --data-binary $'?don\n'"$question" \
        "$adresse/executer-formule")
    [[ $reponse == 17 ]]
}

trap 'sudo journalctl -u uklean.service --no-pager -n 40' ERR
sudo ln -s /bin/false "$programme"
refuser
[[ $(readlink "$programme") == /bin/false ]]
sudo unlink "$programme"
refuser README.md
[[ ! -e $programme && ! -e $unite ]]
bash install-service.sh --help | grep -F 'Dmytro Shytyi'
refuser
installer "$RUNNER_TEMP/uklean-linux-x86_64"
sudo systemd-analyze verify "$unite"
grep -F 'Description=Atelier local uklean | Auteur : Dmytro Shytyi' "$unite"
controle
"$programme" --version | grep -F "uklean v0.1.1 | Auteur : Dmytro Shytyi"
sudo test -d "$cache"
cp "$programme" "$RUNNER_TEMP/copie locale"
refuser README.md
installer "$RUNNER_TEMP/copie locale"
[[ $pid == "$(systemctl show -p MainPID --value uklean.service)" ]]
sudo systemctl restart uklean.service
controle
installer --uninstall
installer --uninstall
[[ ! -e $programme && ! -e $unite && ! -L $cache ]]
sudo test ! -e /var/cache/private/uklean-atelier
if systemctl is-active --quiet uklean.service; then exit 1; fi

# Le script est privé de réseau. Le gestionnaire systemd conserve la boucle locale.
sudo unshare --net bash install-service.sh "$RUNNER_TEMP/copie locale"
controle
installer --uninstall
# Reconstituer l’installation précédente et la mettre à jour hors ligne.
ancien="$RUNNER_TEMP/v0.1.0/uklean-linux-x86_64"
printf '%s  %s\n' 4146fb196444cb590728d4e04a48ad1883361814922721f376f6786f11bc8a6a "$ancien" |
    sha256sum --check --status
bash install-service.sh --unit | sed '1d;s/^Description=.*/Description=Atelier local uklean/' > "$RUNNER_TEMP/v010.service"
sudo install -m 0755 "$ancien" "$programme"
sudo install -m 0644 "$RUNNER_TEMP/v010.service" "$unite"
sudo systemctl daemon-reload
sudo systemctl enable --now uklean.service
controle
refuser README.md
cmp "$ancien" "$programme"
sudo unshare --net bash install-service.sh "$RUNNER_TEMP/copie locale"
[[ $pid != "$(systemctl show -p MainPID --value uklean.service)" ]]
controle
cmp "$RUNNER_TEMP/copie locale" "$programme"
bash install-service.sh --unit | cmp - "$unite"
installer --uninstall
echo "Installation avec le binaire vérifié puis hors ligne, migration, preuve, redémarrage et retrait vérifiés."

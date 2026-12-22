#!/bin/sh
# Author : Dmytro Shytyi , date 20:12:2026
# Exécuter depuis la racine du dépôt avec PlantUML dans build/uml.jar.
set -eu
dossier=$(mktemp -d)
trap 'rm -rf "$dossier"' EXIT
trap 'exit 1' HUP INT TERM

dessiner() {
    source=$1
    cible=$2
    shift 2
    java -Djava.awt.headless=true -jar build/uml.jar -charset UTF-8 \
        -tsvg -nometadata -pipe "$@" < "docs/$source.puml" > "$dossier/$cible.svg"
    entete=$(head -n 1 "docs/$source.puml" | cut -c3-)
    sed -i "1i<!-- $entete -->" "$dossier/$cible.svg"
}

dessiner architecture architecture
dessiner architecture architecture.uk -DUKRAINIEN
dessiner architecture architecture.en -DANGLAIS
dessiner modele modele
dessiner calculatrice calculatrice
dessiner semantique semantique
dessiner ancrage ancrage
dessiner don don
dessiner controle-don controle-don
dessiner lecture lecture
dessiner bilans bilans
dessiner scolaire scolaire
dessiner donnees donnees
dessiner revisions revisions
dessiner parcours-scolaire parcours-scolaire
dessiner diagnostic diagnostic
dessiner verification verification
dessiner distribution distribution
dessiner service service
dessiner choix-base choix-base
dessiner composition composition
dessiner couverture couverture
dessiner ferme ferme
dessiner livraison livraison
dessiner parcours parcours
cp "$dossier"/*.svg docs/

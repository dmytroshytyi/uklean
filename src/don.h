/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_DON_H
#define UKLEAN_DON_H

#include <stdio.h>
#include <stdbool.h>

/* Les bornes excluent le point final. Les chaînes appartiennent au journal. */
typedef struct {
    int debut, fin, quantite;
    const char *donneur, *datif, *beneficiaire;
    char signe;
    bool alternatives;
} EtapeDon;

typedef struct {
    const char *const *mots;
    int n;
    const EtapeDon *etapes;
    int nombre;
    const char *titulaire, *objet, *cible;
    int initial, resultat;
} DonPropose;

int proposer_don(const DonPropose *d, const char *texte, size_t taille, FILE *sortie);
int verifier_don(const char *chemin);
#endif

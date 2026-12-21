/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_DON_H
#define UKLEAN_DON_H

#include <stdio.h>
#include <stdbool.h>

/* Les indices délimitent le mouvement dans la liste complète des mots. */
typedef struct {
    const char *const *mots;
    int n, debut, fin;
    const char *titulaire, *donneur, *datif, *beneficiaire, *objet, *cible;
    int initial, quantite, resultat;
    char signe;
    bool alternatives;
} DonPropose;

int proposer_don(const DonPropose *d, const char *texte, size_t taille, FILE *sortie);
int verifier_don(const char *chemin);
#endif

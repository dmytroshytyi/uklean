/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_FAITS_H
#define UKLEAN_FAITS_H

#include "prose.h"

typedef struct {
    char lieu[64], objet[64], attribut[64];
    unsigned valeur;
} FaitLu;

typedef struct {
    unsigned n;
    FaitLu donnees[24], cible;
    bool ferme;
} Faits;

/* Seuls « лише », « тільки » et « виключно » ferment l'inventaire. */
int lire_faits(const char *texte, size_t taille, Faits *f);

#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_TRAJETS_H
#define UKLEAN_TRAJETS_H

#include "prose.h"

typedef struct {
    char objet[64], source[128], but[128], verbe[64];
    unsigned nombre, initial;
    bool stock;
    enum { LIEU_INCONNU, DEPART, ARRIVEE, GLOBAL } cible;
} Trajet;

/* Les lieux conservent leurs prépositions et compléments. L'objet et
   le verbe sont les lemmes de VESUM. L'absence de stock diffère de zéro. */
int lire_trajet(const char *texte, size_t taille, Trajet *t);

#endif

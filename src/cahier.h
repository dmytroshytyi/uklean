/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_CAHIER_H
#define UKLEAN_CAHIER_H

#include "semantique.h"

typedef struct {
    char numero[16];
    Ligne formule;
    bool revue;
} Fiche;

/* Un numéro vide indique que la question ne figure pas dans le cahier. */
int consulter_cahier(const char *texte, Fiche *fiche);

#endif

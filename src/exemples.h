/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_EXEMPLES_H
#define UKLEAN_EXEMPLES_H

#include "prose.h"

typedef struct Exemples {
    unsigned n, arite;
    unsigned entrees[16][4], sorties[16], demande[4];
} Exemples;

/* 0 pour une série complète, 2 pour un autre exercice, 3 pour une série
   mal formée. La dernière phrase porte la seule valeur inconnue. */
int lire_exemples(const char *texte, size_t taille, Exemples *e);

#endif

/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_PROBLEME_H
#define UKLEAN_PROBLEME_H

#include "semantique.h"

/* Une quantité initiale, puis les variations dans l'ordre du récit.
   La dernière phrase pose la question et n'ajoute aucune quantité. */
typedef struct {
    char expression[LONGUEUR], objet[32];
    bool table, present;
    unsigned n, quantites[PHRASES], actions[PHRASES];
    char signes[PHRASES];
} Probleme;

int lire_probleme(const Ligne *lignes, unsigned n, unsigned langue, Probleme *p);
int proposer_probleme(FILE *f, const Probleme *p);

#endif

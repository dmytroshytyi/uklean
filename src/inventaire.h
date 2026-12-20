/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_INVENTAIRE_H
#define UKLEAN_INVENTAIRE_H

#include "probleme.h"

/* Le nom d'une personne ou d'un lieu et le nom de l'objet forment la clé. */
typedef struct {
    char acteur[64], objet[64], action;
    unsigned valeur, phrase;
} Mouvement;

typedef struct {
    Mouvement faits[PHRASES], question;
    unsigned n;
} Inventaire;

int inventaire_lire(const Ligne *lignes, unsigned n, unsigned langue, Inventaire *inv, Probleme *p);
int inventaire_proposer(FILE *sortie, const Inventaire *inv);
bool inventaire_accord(const Inventaire *a, const Inventaire *b);

#endif

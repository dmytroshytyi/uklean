/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_GEOMETRIE_H
#define UKLEAN_GEOMETRIE_H

#include "semantique.h"

typedef enum {
    TRIANGLE, CARRE_GEO, RECTANGLE, LOSANGE, TRAPEZE, PARALLELOGRAMME,
    POLYGONE, CERCLE, OVALE, CUBE, PAVE, TETRAEDRE
} Forme;
typedef enum {
    ANGLES, SOMMETS, COTES, DIAGONALES, ANGLES_DROITS, FACES, ARETES, SOMME_ANGLES
} Mesure;

typedef struct {
    Forme forme;
    Mesure mesure;
    unsigned nombre, ordre;
} Geometrie;

bool vocabulaire_geometrique(const char *mot);
bool question_geometrique(const char *texte);
int lire_figure(const Ligne *lignes, unsigned n, Geometrie *g);
int lire_controle_figure(const Ligne *lignes, unsigned n, unsigned langue, Geometrie *g);
int proposer_figure(FILE *sortie, const Geometrie *g, unsigned n);
int prouver_figure(FILE *sortie, const Geometrie lectures[LANGUES]);

#endif

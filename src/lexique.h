/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_LEXIQUE_H
#define UKLEAN_LEXIQUE_H

#include "langue.h"

/* Un rôle décrit l'emploi possible d'un mot dans la grammaire. */
typedef enum {
    NOM, ACC, GEN, DAT, ADJ_NOM, ADJ_ACC, ADJ_GEN, ADJ_DAT,
    INFERIEUR, SUPERIEUR, EGAL, SI, ALORS, ET, ZA, VID, NON, PLUS, ROLES
} Role;

typedef struct {
    const char *lemme;
    const char *traits[ROLES];
} Lectures;

typedef struct {
    Lectures mots[MOTS];
    const char *lemmes[MOTS];
    size_t n;
} Lexique;

/* Les chaînes de l'index restent valides jusqu'à morpho_free. */
int classer(const Phrase *p, const Morpho *dico, Lexique *lexique, bool trace);
int analyser_uk(const Phrase *p, const Lexique *lexique, Regle *r, bool trace);

#endif

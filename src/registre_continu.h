/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_REGISTRE_CONTINU_H
#define UKLEAN_REGISTRE_CONTINU_H
#include "optimisation_continue.h"
#include "registre_pareto.h"

/* Le fils droit suit immédiatement le fils gauche. Zéro désigne une feuille. */
typedef struct { unsigned axe, gauche; } Coupe;
int comparer_rat(Rat a, Rat b);
EtatContinu subdiviser(const Intervalle *domaine, unsigned n, bool maximum,
                       Rat tolerance, unsigned budget, Enveloppe enveloppe,
                       void *contexte, Optimum *resultat, Coupe *plan);
int preuve_continue(FILE *f, const ProgrammePareto *p, const Optimum *r, const Coupe *plan);
#endif

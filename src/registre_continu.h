/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_REGISTRE_CONTINU_H
#define UKLEAN_REGISTRE_CONTINU_H
#include "optimisation_continue.h"
#include "registre_pareto.h"

/* Le fils droit suit immédiatement le fils gauche. Zéro désigne une feuille. */
typedef struct { unsigned axe, gauche; } Coupe;
Intervalle intervalle_instruction(const Intervalle *axes, const Intervalle *v, CalculPareto e);
int comparer_rat(Rat a, Rat b);
EtatContinu subdiviser(const Intervalle *domaine, unsigned n, bool maximum,
                       Rat tolerance, unsigned budget, Enveloppe enveloppe,
                       void *contexte, Optimum *resultat, Coupe *plan);
/* Le mode natif peut enrichir la formule avec une preuve de variation.
   Le même objectif sert alors aux deux théorèmes. */
typedef struct {
    void (*ecrire)(FILE *, const ProgrammePareto *, Rat);
    Rat lip;
} CertificatVariation;
int prouver_optimum(FILE *f, const ProgrammePareto *p, const Optimum *r,
                    const Coupe *plan, const CertificatVariation *v);
int subdiviser_avec_preuve(FILE *f, const ProgrammePareto *p, const CertificatVariation *v);
#endif

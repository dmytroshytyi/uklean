/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_REGISTRE_PARETO_H
#define UKLEAN_REGISTRE_PARETO_H
#include "registre_texte.h"

/* L'ordre des indices est topologique. Un zéro signale une expression absente. */
enum { P_AXES=8, P_CIBLES=8, P_POINTS=256, P_CONDITIONS=32, P_TABLES=8 };
typedef struct {
    char op;
    unsigned a,b;
    Rat k;
} CalculPareto;
typedef struct {
    const char *nom;
    Rat origine, pas;
    unsigned taille, rang, ref;
} AxePareto;
typedef struct { unsigned a,b,fin; char op; } ConditionPareto;
typedef struct {
    CalculPareto calculs[IR_MOTS+1];
    unsigned n;
    AxePareto axes[P_AXES];
    unsigned na, taille;
    Rat tables[P_TABLES][P_POINTS];
    unsigned nt;
    ConditionPareto conditions[P_CONDITIONS];
    unsigned nc;
    unsigned cibles[P_CIBLES],nb;
    char sens[P_CIBLES];
    bool enumerer, continu;
    Rat tolerance, bornes[P_AXES];
} ProgrammePareto;
typedef struct { Rat x[P_AXES], y[P_CIBLES]; } PointPareto;
typedef struct {
    PointPareto points[P_POINTS];
    unsigned n;
} FrontPareto;

bool est_pareto(const char *texte, size_t taille);
int compiler_pareto(FILE *sortie, const char *texte, size_t taille);
bool lire_pareto(RecitIR *t, ProgrammePareto *p);
int optimiser_continu(FILE *f, const ProgrammePareto *p);
int preuve_pareto(FILE *f, const ProgrammePareto *p, const FrontPareto *front);
#endif

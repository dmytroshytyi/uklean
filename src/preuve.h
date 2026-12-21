/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_PREUVE_H
#define UKLEAN_PREUVE_H

#include "logique.h"

int produire(FILE *f, const Regle r[LANGUES], Temoin t);
int sonder(FILE *f, const Regle *r);
int verifier(FILE *f);
int verifier_vers(FILE *f, FILE *resultat);
int publier(FILE *f);

void ecrire_fait(FILE *f, Fait a);
#endif

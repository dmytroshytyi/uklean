/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_LOGIQUE_H
#define UKLEAN_LOGIQUE_H

#include "langue.h"

typedef struct { unsigned xyz[3]; } Temoin;
bool bien_formee(const Regle *r);
bool accord(const Regle *a, const Regle *b);
bool chercher(const Regle *r, Temoin *t);

bool satisfait_fait(Fait f, Temoin t);
#endif

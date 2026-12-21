/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_RAT_H
#define UKLEAN_IR_RAT_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* Un résultat valide est réduit avec d > 0. Un dénominateur nul
   propage une erreur sans transformer un échec en valeur numérique. */
typedef struct { int64_t n, d; } Rat;
Rat rat(int64_t n, int64_t d);
Rat rat_lire(const char *texte, size_t taille);
Rat rat_add(Rat a, Rat b);
Rat rat_sub(Rat a, Rat b);
Rat rat_mul(Rat a, Rat b);
Rat rat_div(Rat a, Rat b);
bool rat_egal(Rat a, Rat b);
#endif

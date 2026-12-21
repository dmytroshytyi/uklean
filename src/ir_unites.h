/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_UNITES_H
#define UKLEAN_IR_UNITES_H
#include "ir_rat.h"

enum Axe { TEMPS_IR, COMPTE_IR, ARGENT_IR, LONGUEUR_IR, MASSE_IR, AXES_IR };
enum Monnaie { SANS_DEVISE, UAH, USD, EUR };

typedef struct {
    int8_t exposant[AXES_IR];
    uint16_t objet;
    enum Monnaie devise;
} Dim;
typedef struct { Rat valeur; Dim dim; } Grandeur;

/* La valeur de l'unité est son facteur dans la base s, pièce, monnaie, m, g. */
Dim ir_dimension(enum Axe axe, uint16_t objet, enum Monnaie devise);
Grandeur ir_unite(const char *forme);
bool ir_meme_dim(Dim a, Dim b);
Grandeur ir_operation(Grandeur a, char op, Grandeur b);
char ir_lier(Grandeur a, Grandeur b, Dim cible);
#endif

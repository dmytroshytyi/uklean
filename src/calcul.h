/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_CALCUL_H
#define UKLEAN_CALCUL_H

#include "probleme.h"

/* Les enfants précèdent leur parent. La racine est le dernier élément. */
typedef struct {
    char operation;
    unsigned gauche, droite, nombre;
} NoeudCalcul;

typedef struct {
    NoeudCalcul noeuds[2 * PHRASES - 1];
    unsigned n;
    bool entier_relatif, affirmation;
    unsigned annonce;
} Expression;

bool nombre_cardinal(const char *mot, unsigned langue, unsigned *valeur);
int analyser_calcul(const char *texte, unsigned langue, Expression *e);
bool meme_calcul(const Expression *a, const Expression *b);
int evaluer_calcul(const Expression *e, int *resultat);
int proposer_calcul(FILE *f, const Expression *e);
void produire_calcul_uk(FILE *f, const Expression *e, int resultat);
int produire_calcul(FILE *f, const Expression expressions[LANGUES], int resultat,
                    const Probleme *probleme);

#endif

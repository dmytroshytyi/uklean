/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_ANCRAGE_H
#define UKLEAN_ANCRAGE_H

#include "langue.h"

/* Deux hypothèses, puis une conclusion. Seuls les indices du registre
   peuvent désigner une classe. */
typedef struct { size_t sujet, attribut; bool inverse; } Inclusion;
typedef struct { Inclusion lien[3]; } Inclusions;

int lire_inclusions(const Phrase *p, size_t langue, const Morpho *dico,
                    bool trace, Inclusions *regle);
int prouver_inclusions(FILE *sortie, const Inclusions regles[LANGUES],
                       const Phrase phrases[LANGUES]);

#endif

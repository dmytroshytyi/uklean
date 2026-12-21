/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_POLITIQUE_DELTA_H
#define UKLEAN_POLITIQUE_DELTA_H

#include "modele.h"

/* Plus petit couple (TTL, longueur) distinguant deux politiques valides.
   En cas d'équivalence, renvoyer false et laisser les sorties intactes. */
bool separer_politiques(const Politique *a, const Politique *b,
                        unsigned *ttl, unsigned *longueur);

/* Le préambule Lean doit déjà définir Politique, accepte, v1 et v2. */
void ecrire_delta(FILE *sortie, const Politique *a, const Politique *b);

#endif

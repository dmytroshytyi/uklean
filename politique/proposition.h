/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_POLITIQUE_PROPOSITION_H
#define UKLEAN_POLITIQUE_PROPOSITION_H

#include "modele.h"

/* Zéro, une ou deux lectures. Avec deux lectures, a inclut la borne
   et b l'exclut. Les résultats restent des propositions à relire. */
unsigned proposer(const char *texte, Politique *a, Politique *b);

#endif

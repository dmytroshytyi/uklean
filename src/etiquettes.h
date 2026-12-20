/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_ETIQUETTES_H
#define UKLEAN_ETIQUETTES_H

#include "langue.h"

/* Les personnes et les lieux gardent leur nom au singulier.
   Si le mot est inconnu, les deux fonctions rendent le pointeur reçu. */
const char *etiquette(const char *lemme, unsigned langue, bool acteur, unsigned nombre);

/* Le mot lu est en minuscules. Le résultat connu est un lemme ukrainien. */
const char *identite(const char *mot, unsigned langue, bool acteur);

#endif

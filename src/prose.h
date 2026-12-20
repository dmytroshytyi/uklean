/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_PROSE_H
#define UKLEAN_PROSE_H

#include "semantique.h"

/* Extraire une lecture arithmétique. Aucun fragment de prose n'entre dans Lean.
   2 signale une lecture inconnue, 3 une ambiguïté ou une incohérence. */
int extraire_prose(const char *texte, size_t taille, Ligne *formule);

#endif

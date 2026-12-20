/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef MIROIR_H
#define MIROIR_H

#include <stdio.h>

/* Lit un graphe TSV et écrit un module Lean. Les flux restent à l'appelant.
   Renvoie zéro en cas de succès. En cas d'erreur, écarter toute la sortie. */
int miroir(FILE *entree, FILE *sortie);

#endif

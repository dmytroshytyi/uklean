/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef MIROIR_H
#define MIROIR_H

#include <stdio.h>

/* Lit un graphe TSV et écrit un module Lean. Les flux restent à l'appelant.
   Renvoie zéro en cas de succès. En cas d'erreur, écarter toute la sortie. */
int miroir(FILE *entree, FILE *sortie);

/* Avec un mot et une profondeur de 0 à 128, certifie les mots atteints. */
int miroir_borne(FILE *entree, FILE *sortie, const char *mot, const char *limite);

/* Ajoute le graphe des lemmes au fichier qui a déjà importé Std.
   Fournir de 1 à 128 occurrences, dont au plus 16 lemmes distincts.
   Les doublons sont réunis et les lemmes isolés sont conservés. */
int miroir_lexical(FILE *sortie, const char *const lemmes[], size_t n);

#endif

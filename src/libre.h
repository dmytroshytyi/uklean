/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_LIBRE_H
#define UKLEAN_LIBRE_H

#include <stdio.h>

/* Conserver l'original puis proposer des prédicats sans postuler leur vérité. */
int compiler_texte(FILE *sortie, const char *texte, size_t taille);

int compiler_discours(FILE *sortie, const char *texte, size_t taille);

#endif

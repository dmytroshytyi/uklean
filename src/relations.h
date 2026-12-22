/* Author : Dmytro Shytyi , date 22:12:2026 */
#ifndef UKLEAN_RELATIONS_H
#define UKLEAN_RELATIONS_H

#include <stdbool.h>
#include <stdio.h>

/* Le préambule réserve une lecture explicite, indépendante du dictionnaire. */
bool est_relations(const char *texte, size_t taille);
int compiler_bibliotheque(FILE *sortie, const char *texte, size_t taille, FILE *export);
int importer_regles(const char *chemin, char *texte, size_t *taille, size_t capacite);
int compiler_relations(FILE *sortie, const char *texte, size_t taille);

#endif

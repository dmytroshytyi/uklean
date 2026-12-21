/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_FERME_H
#define UKLEAN_FERME_H
#include "semantique.h"

int ferme_autonome(const char *texte, size_t taille, Ligne *formule, FILE *sortie);
int ferme_cli(int argc, char **argv);
#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_FORMULE_H
#define UKLEAN_FORMULE_H

#include <stdio.h>

/* Première ligne, formule explicite. Suite, énoncé dont les nombres
   écrits en chiffres alimentent les paramètres a, b, c, etc. */
int emettre_ipv4(const char *formule, const char *texte, FILE *sortie);
int emettre_protocole(const char *formule, const char *texte, FILE *sortie);
int emettre_synthese(const char *formule, const char *texte, FILE *sortie);
int compiler_formule(FILE *entree, FILE *sortie);

#endif

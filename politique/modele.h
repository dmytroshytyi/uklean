/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_POLITIQUE_H
#define UKLEAN_POLITIQUE_H

#include <stdbool.h>
#include <stdio.h>

/* Les deux intervalles sont fermés, dans les domaines des champs IPv4. */
typedef struct {
    unsigned ttl_min, ttl_max, longueur_min, longueur_max;
} Politique;

bool accepte(const Politique *p, unsigned ttl, unsigned longueur);
int attester_vesum(FILE *f);
int compiler_politique(const char *source, size_t taille, FILE *sortie);
int comparer_automates(const char *v1, const char *v2);
int automate_cli(const char *option);
int politique_cli(int argc, char **argv);
int controler_c(FILE *source);

#endif

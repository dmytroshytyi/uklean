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
void ecrire_politique(FILE *sortie, const char *nom, const Politique *p);
bool lire_politique(const char *texte, unsigned langue, Politique *p);
void exprimer(char texte[256], unsigned langue, const Politique *p);
bool lexique_politique(void);
void preambule_politique(FILE *sortie);
int compiler_politique(const char *source, size_t taille, const char *option, FILE *sortie);

#endif

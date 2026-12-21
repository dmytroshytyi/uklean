/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_LANGUE_H
#define UKLEAN_LANGUE_H

#include "morpho.h"
#include <stdbool.h>
#include <stdio.h>

enum { UK, FR, EN, LANGUES };
enum { MOTS = 128, OCTETS = 64, LIGNE = 4096, HYP = 3 };
enum { X = 10000, Y, Z }; /* Les nombres écrits vont de 0 à 9999. */
typedef enum { LT, GT, EQ, LE, GE, NE } Relation;

typedef struct {
    char texte[MOTS][OCTETS];
    char original[LIGNE + 1];
    size_t n;
} Phrase;

typedef struct {
    unsigned a, b;
    bool somme;
} Terme;

typedef struct {
    Terme gauche, droite;
    Relation relation;
} Fait;

typedef struct {
    Fait si[HYP], alors;
    size_t n;
} Regle;

/* L'ordre des lignes est fixe. Un enregistrement contient trois phrases. */
int lire(FILE *entree, Phrase phrases[LANGUES]);
bool lire_valeur(const char *s, unsigned *valeur);
int traduire(const Phrase *phrase, size_t langue, Regle *regle);

bool decouper_phrase(const char *s, size_t taille, Phrase *p);
#endif

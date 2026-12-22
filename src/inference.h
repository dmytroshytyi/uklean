/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_INFERENCE_H
#define UKLEAN_INFERENCE_H

#include <stdio.h>
#include <stdbool.h>

enum { CLAUSES=128, MOTS_PHRASE=48, MAX_PREMISSES=16 };
typedef enum { LIBRE, CONDITION, CONSEQUENCE } Emploi;

/* Un prédicat peut contenir des compléments ordonnés par rôle. Une règle
   lie le même sujet à toutes les occurrences de sa variable.
   Les questions consécutives d'une même phrase forment une conjonction. */
typedef struct {
    char sujet[64], predicat[4096], classe[68], tete[64];
    unsigned phrase;
    Emploi emploi;
    bool question, negatif, incertain, variable, litteral, recherche, complement, chose;
} Proposition;

/* Chaque réponse candidate désigne une proposition du texte. */
typedef struct {
    unsigned question, source;
    char nom[80];
} Projection;

typedef struct {
    Projection lignes[CLAUSES];
    unsigned n;
} Projections;

int inferer(FILE *sortie, const Proposition *texte, unsigned n, bool partiel,
            const Projections *choix);

#endif

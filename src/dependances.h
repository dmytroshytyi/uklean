/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_DEPENDANCES_H
#define UKLEAN_DEPENDANCES_H
#include "inference.h"

/* Tous les intervalles sont en caractères Unicode, fin exclue. */
typedef struct {
    unsigned debut, fin;
    char lemme[64];
    bool nominatif, accusatif;
    unsigned action, fin_action;
    char verbe[64];
    bool sujet;
} Groupe;

typedef struct {
    char mot[MOTS_PHRASE][64];
    char filtre[64];
    unsigned n;
    unsigned debut[MOTS_PHRASE], fin[MOTS_PHRASE];
    bool incomplet;
    char borne[MOTS_PHRASE];
    Groupe *groupes[MOTS_PHRASE];
} Mots;

typedef struct {
    unsigned debut, tete, fin, verbe, apres;
    const char *role;
} Dependance;

typedef struct {
    Dependance lignes[CLAUSES];
    unsigned n;
    bool tronque;
} Dependances;

bool mot_parmi(const char *s, const char *liste);
void rattacher(Dependances *d, const Mots *m);
void ecrire_rattachements(FILE *f, const Dependances *d);
void ecrire_dependances(FILE *f, const Groupe *groupes, unsigned n);

#endif

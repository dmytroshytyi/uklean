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
    bool incomplet, coupure[MOTS_PHRASE];
    Groupe *groupes[MOTS_PHRASE];
} Mots;

/* Le résultat local sert à la relecture. Il ne crée aucune prémisse. */
void relier_groupes_nominaux(const Mots *m);
void ecrire_dependances(FILE *f, const Groupe *groupes, unsigned n);

#endif

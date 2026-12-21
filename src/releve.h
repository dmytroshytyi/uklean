/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_RELEVE_H
#define UKLEAN_RELEVE_H
#include "composition.h"

/* Une observation garde le nombre et le mot qui en précise l'unité.
   Le début et la fin indexent les mots de l'énoncé, fin exclue. */
typedef struct {
    unsigned debut, fin;
    RefIR valeur;
    const char *forme;
    char nom[64];
    enum Monnaie devise;
} Observation;

typedef struct {
    Composition *c;
    Observation faits[TERMES_MAX];
    unsigned n, question;
    RefIR zero, un;
} Releve;

bool avant_fait(const Releve *r, unsigned i, const char *mots);
bool apres_fait(const Releve *r, unsigned i, const char *mots);
bool demande(const Releve *r, const char *mots);
bool meme_nom(const char *forme, const char *nom);
bool demande_nom(const Releve *r, const char *nom);
bool bilan_cible(const Releve *r);
bool appliquer_periode(const Releve *r);
bool capacite_discrete(const Releve *r);
bool relire_grandeurs(Composition *c);
#endif

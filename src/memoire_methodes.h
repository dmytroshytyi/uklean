/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_MEMOIRE_METHODES_H
#define UKLEAN_MEMOIRE_METHODES_H
#include "apprentissage.h"

enum { NB_METHODES=12, MAX_SOURCE=96 };
typedef struct {
    Strategie strategie;
    unsigned succes, essais;
    char origine[MAX_SOURCE+1], probleme[65], preuve[65];
} Methode;
typedef struct { Methode methodes[NB_METHODES]; unsigned n; } Bibliotheque;

bool empreinte_methode(const void *donnees, size_t taille, char hex[65]);
bool cle_probleme(const ProgrammePareto *p, char cle[65]);
bool lire_methodes(const char *dossier, const char *cle, Bibliotheque *b);
bool apprendre_methode(const char *dossier, const char *cle, const Methode *m);
#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_AUTOMATE_H
#define UKLEAN_AUTOMATE_H
#include "langue.h"

/* Les numéros commencent à 1. Le zéro indique un rejet définitif. */
enum { REGLES=64, ETATS=2*REGLES+1, SIGNAUX=128, JETONS=16*REGLES+2*SIGNAUX+16 };
typedef struct {
    const char *forme, *cle;
    bool cite;
} Jeton;
typedef struct {
    Jeton mots[JETONS];
    char texte[2*LIGNE], minuscules[2*LIGNE];
    char groupes[4*LIGNE];
    const char *titre;
    unsigned n, pos, utilises;
} Consigne;
typedef struct { unsigned source, evenement, but; } Transition;
typedef struct {
    const Jeton *etats[ETATS+1], *evenements[REGLES+1];
    Transition regles[REGLES];
    unsigned scenario[SIGNAUX], parcours[SIGNAUX+1];
    unsigned ne, nv, nr, ns;
    bool calcul[REGLES+1], demonstration;
    int valeur[REGLES+1];
} Automate;

/* Les noms de la machine restent valides pendant la vie de la consigne. */
int lire_automate(const char *texte, size_t taille, Consigne *c, Automate *a);
#endif

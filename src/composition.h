/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_COMPOSITION_H
#define UKLEAN_COMPOSITION_H
#include "registre_texte.h"

/* Chaque quantité porte la position des mots qui l'introduisent.
   Les bornes de fin sont exclusives. */
enum { TERMES_MAX = 16 };
typedef struct {
    unsigned debut, fin;
    RefIR valeur;
    bool facteur;
    unsigned lot;
} TermeRecit;
typedef struct {
    RecitIR t;
    TermeRecit termes[TERMES_MAX];
    unsigned n, question;
    enum { LECTURE_USUELLE, DUREE_ESTIMEE, CHARGE_ESTIMEE, CENTS_RECTIFIES, MILLIERS_USD,
           EN_MAIN, PRIX_INFERIEUR, PRIX_SUPERIEUR, PRIX_EGAL, POINTS_DE_PROBABILITE, ETATS_USA } precision;
    RefIR heure;
} Composition;

const char *mot_recit(const Composition *c, int i);
bool contient(const Composition *c, unsigned debut, unsigned fin, const char *choix);
bool objet_annonce(const Composition *c);
bool relations_composees(Composition *c);
bool rapport_parts(Composition *c);
unsigned coefficient_recit(const char *s);
bool lots_nommes(Composition *c, bool monnaie);
int preciser_lecture(const char *texte, size_t n, const char *choix, FILE *sortie);
int lire_donnees(const char *texte, size_t n, Ligne *formule, FILE *sortie);
int composer_recit(const char *texte, size_t n, Ligne *formule, FILE *sortie);
#endif

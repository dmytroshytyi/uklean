/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_SEMANTIQUE_H
#define UKLEAN_SEMANTIQUE_H

#include "langue.h"

enum { LONGUEUR = 512, PHRASES = 40, TERMES = 32, TRAITS = 320 };
typedef struct { char texte[LONGUEUR]; } Ligne;
typedef struct {
    Ligne phrases[LANGUES][PHRASES];
    unsigned n;
    bool calcul, probleme, inventaire, geometrie;
} Recit;
typedef struct { char forme[64], lemme[64], traits[96]; } Contrainte;

typedef enum {
    DEBUT, AJOUT, ETAPES, CARRE, TOTAL, CIBLE, REPRISE, ENSEMBLE, UNIQUE, RESULTAT, ABSENTE
} Action;
typedef enum { TOUT, UN } Portee;
typedef struct {
    unsigned termes[TERMES], n, etapes, total, resultat;
    bool carre, annonce, cible, observe, ambigu;
    Action demande;
    Portee portee;
} Modele;

bool entete_datee(const char *texte);
int normaliser(const char *texte, Ligne *ligne);
/* Chaque opérateur forme un mot. La ponctuation finale est facultative. */
int normaliser_calcul(const char *texte, Ligne *ligne);
typedef struct Banque Banque;
int lire_recit(FILE *entree, Recit *r, const Banque *b);
/* Lire uniquement le bloc ukrainien avant de préparer ses traductions. */
int lire_original(FILE *entree, Recit *r);
int verifier_mots(const Recit *r, const char *chemin, bool trace,
                  const Contrainte *contraintes, unsigned n);

/* Un patron associe trois réalisations à un événement typé. */
typedef struct {
    Action action;
    char objet[32];
    unsigned valeur;
} Evenement;

typedef struct { Evenement faits[LANGUES][PHRASES]; unsigned n; } Traductions;
int deduire(FILE *sortie, const Modele *m, const Traductions *lectures);
const char *nom_action(Action action);

Banque *charger_regles(const char *chemin, bool trace);
void liberer_regles(Banque *b);
int verifier_lexique(const Banque *b, const Recit *r, const char *chemin, bool trace);
int interpreter(const Banque *b, const Ligne *ligne, unsigned langue, Evenement *e, bool trace);
int suggerer(FILE *entree, FILE *sortie, bool original);
int semantique(FILE *entree, FILE *sortie, const char *regles, const char *vesum,
               bool dernier, bool trace);

#endif

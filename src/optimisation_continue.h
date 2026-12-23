/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_OPTIMISATION_CONTINUE_H
#define UKLEAN_OPTIMISATION_CONTINUE_H
#include "ir_rat.h"

enum { CONTINU_AXES=8, CONTINU_FEUILLES=4096 };
typedef struct { Rat bas, haut; } Intervalle;

/* L'appelant garantit l'inclusion sur TOUTE la boîte réelle. Les bornes
   sont rationnelles, y compris pour un singleton. La précision demandée
   porte sur l'erreur d'évaluation, pas sur la variation dans la boîte.
   Renvoyer false pour demander une subdivision (échec sur un singleton). */
typedef bool (*Enveloppe)(void *contexte, const Intervalle *boite, unsigned n,
                          Rat precision, Intervalle *image);

typedef struct {
    Rat position[CONTINU_AXES];
    Intervalle valeur, optimum;
    unsigned feuilles;
} Optimum;
typedef enum {
    CONTINU_OK, CONTINU_INVALIDE, CONTINU_LIMITE, CONTINU_INDEFINI, CONTINU_MEMOIRE
} EtatContinu;

/* Ne publier le témoin et les deux bornes qu'en cas de succès.
   La garantie de cette API C dépend du contrat de l'enveloppe fournie. */
EtatContinu uklean_optimiser(const Intervalle *domaine, unsigned n, bool maximum,
                            Rat tolerance, unsigned budget, Enveloppe enveloppe,
                            void *contexte, Optimum *resultat);

/* Autre représentation d'une fonction continue. Fournir l'encadrement
   ponctuel et une borne de variation pour la distance du maximum. */
typedef bool (*ValeurContinue)(void *contexte, const Rat *x, unsigned n,
                               Rat precision, Intervalle *valeur);
typedef bool (*VariationContinue)(void *contexte, Rat rayon, Rat precision, Rat *variation);
EtatContinu uklean_optimiser_module(const Intervalle *domaine, unsigned n, bool maximum,
                                   Rat tolerance, unsigned budget, ValeurContinue valeur,
                                   VariationContinue variation, void *contexte, Optimum *resultat);

/* Une expression fournie comme donnée est analysée sans exécuter de code
   externe. Le majorant L porte sur la norme infinie, sur tout le domaine.
   Le résultat reste inchangé si la borne n'a pas pu être établie.
   L'appelant initialise LC_CTYPE avec une locale UTF-8. */
typedef struct {
    Intervalle image;
    Rat lipschitz;
    unsigned dimensions;
} VariationAutomatique;
EtatContinu uklean_variation_expression(const char *texte, size_t taille,
                                         VariationAutomatique *resultat);
EtatContinu uklean_optimiser_expression(const char *texte, size_t taille,
                                        unsigned budget, Optimum *resultat);
#endif

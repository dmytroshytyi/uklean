/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_IR_REGISTRE_H
#define UKLEAN_IR_REGISTRE_H
#include "ir_unites.h"
#include <stdio.h>

/* Les indices commencent à 1. Zéro signifie échec ou référence absente.
   Les intervalles d'octets [debut, fin[ désignent la source de chaque calcul. */
enum { IR_MAX=192, IR_ETATS=96, IR_CONTROLES=96 };
typedef uint16_t RefIR;
typedef struct { uint16_t debut, fin; } AncreIR;
typedef struct {
    Grandeur q;
    AncreIR ancre;
    RefIR a, b;
    char op;
} CalculIR;
typedef struct {
    uint16_t agent, objet, version;
    RefIR valeur;
    AncreIR ancre;
} EtatIR;
typedef struct { RefIR gauche, droite; char relation; } ControleIR;
typedef struct { RefIR cout, borne; } LimiteIR;
/* Relation a*x + b = c*x + d. Les deux coefficients sont sans unité. */
typedef struct { RefIR a, b, c, d, x; } RelationIR;
typedef struct {
    RelationIR relations[IR_CONTROLES];
    unsigned nb_relations;
    CalculIR noeuds[IR_MAX+1];
    EtatIR etats[IR_ETATS+1];
    ControleIR controles[IR_CONTROLES];
    AncreIR ancre;
    unsigned n, nb_etats, nb_controles;
    /* Une inconnue au plus par récit. La preuve conserve son équation. */
    RefIR coefficient, fixe, total, racine;
    /* Coûts unitaires pour un optimum, coûts totaux pour une décision. */
    LimiteIR limites[IR_CONTROLES];
    unsigned nb_limites;
    RefIR optimum;
    bool plafond, decision;
    bool erreur;
} RegistreIR;

RefIR ir_nombre(RegistreIR *r, Grandeur q);
RefIR ir_constante(RegistreIR *r, Rat x);
RefIR ir_calcul(RegistreIR *r, RefIR a, char op, RefIR b);
bool ir_controle(RegistreIR *r, RefIR a, char relation, RefIR b);
RefIR ir_lots(RegistreIR *g, RefIR besoin, RefIR taille, RefIR zero, RefIR un, bool plafond);
RefIR ir_affine(RegistreIR *r, RefIR coefficient, RefIR fixe, RefIR total, bool entier);
RefIR ir_resoudre(RegistreIR *r, RefIR a, RefIR b, RefIR c, RefIR d);
RefIR ir_solde(const RegistreIR *r, unsigned agent, unsigned objet);
bool ir_mouvement(RegistreIR *r, unsigned agent, unsigned objet, char op, RefIR valeur);
bool ir_transferer(RegistreIR *r, unsigned de, unsigned vers, unsigned objet, RefIR montant);
typedef enum { BASE_TERRAIN, NOMBRE_SEMAINES, HYPOTHESE } NatureChoix;
bool ir_condition(FILE *f, const RegistreIR *r, RefIR candidat, const char *question, bool accepte, const char *convention);
bool ir_alternative(FILE *f, const RegistreIR *r, RefIR a, RefIR b, RefIR choix,
                    NatureChoix mode, const char *question);
bool ir_preuve(FILE *f, const RegistreIR *r, RefIR cible);
#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_REGISTRE_TEXTE_H
#define UKLEAN_REGISTRE_TEXTE_H
#include "ir_comparer.h"
#include "ir_commerce.h"
#include "ir_parts.h"
#include "ir_taux.h"
#include "semantique.h"

enum { IR_MOTS=256, IR_NOMS=40, IR_PHRASES=48, IR_PRODUITS=16 };
typedef struct {
    char texte[64];
    AncreIR ancre;
    bool majuscule, espace_avant;
} MotIR;
typedef struct {
    AncreIR ancre;
    const char *action;
    unsigned agent, autre, objet;
    RefIR valeur, facteur, resultat;
} EtapeIR;
typedef struct {
    RegistreIR graphe;
    MotIR mots[IR_MOTS];
    unsigned n, i, fin;
    char noms[IR_NOMS+1][64];
    unsigned nb_noms;
    MentionIR mentions[2];
    unsigned nb_mentions;
    CommerceIR comptes[IR_PRODUITS];
    unsigned nb_comptes;
    PartageIR partages[IR_PRODUITS];
    unsigned nb_partages;
    uint16_t proprietaires[IR_PRODUITS], biens[IR_PRODUITS];
    RefIR prix_initial, prix, cadence, intervalle;
    VariationIR variation;
    EtapeIR etapes[IR_PHRASES];
    unsigned nb_etapes;
    RefIR cible;
} RecitIR;

bool ir_tokeniser(RecitIR *t, const char *texte, size_t n);
const char *ir_mot(const RecitIR *t);
bool ir_est(const char *s, const char *choix);
bool ir_prendre(RecitIR *t, const char *choix);
RefIR ir_lire_nombre(RecitIR *t);
unsigned ir_nom(RecitIR *t, const char *nom);
unsigned ir_agent(RecitIR *t, char cas);
unsigned ir_objet(RecitIR *t);
RefIR ir_mesure(RecitIR *t, bool nombre);
RefIR ir_convertir(RegistreIR *r, RefIR source, RefIR unite);
bool ir_repartir(RecitIR *t, EtapeIR *e);
bool ir_ecart(RecitIR *t, EtapeIR *e);
bool ir_comparaison(RecitIR *t, EtapeIR *e);
bool ir_travail(const RecitIR *t);
bool ir_cadence_agent(RecitIR *t, EtapeIR *e, bool dernier);
RefIR ir_propager(RecitIR *t, RefIR source, Dim cible);
bool ir_repetitions(RecitIR *t);
bool ir_proportions(const RecitIR *t);
bool ir_proportion(RecitIR *t, EtapeIR *e, bool dernier);
bool ir_age(RecitIR *t, EtapeIR *e, bool dernier);
bool ir_est_prix(const RecitIR *t);
bool ir_prix(RecitIR *t, EtapeIR *e);
bool ir_prix_final(RecitIR *t, EtapeIR *e);
bool ir_etape(RecitIR *t, EtapeIR *e);
bool ir_question(RecitIR *t, EtapeIR *e);
bool ir_lecture(RecitIR *t, const char *texte, size_t n);
int registre_texte(const char *texte, size_t n, Ligne *formule, FILE *sortie);
#endif

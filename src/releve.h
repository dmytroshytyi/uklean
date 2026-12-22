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
    /* Les heures du jour sont des repères, jamais des durées. */
    unsigned instants[3], nb_instants;
    bool centimes;
    /* Les variantes explicites exigent la précision dans le texte. */
    bool explicite;
} Releve;

typedef enum { INCONNUE, SECONDE, MINUTE, HEURE, JOUR, SEMAINE, MOIS, AN } Periode;

unsigned cardinal(const char *s);
unsigned rang_ordinal(const char *s);
Periode periode(const char *s);
RefIR convertir(RegistreIR *g, RefIR duree, Periode de, Periode vers);
RefIR jours_du_mois(const Releve *r);
RefIR horizon(const Releve *r, unsigned debut, unsigned fin, Periode vers);
RefIR multiplier_par(const Releve *r, RefIR valeur, unsigned facteur);
bool sujet_repris(const Releve *r, const char *formes);
bool avant_fait(const Releve *r, unsigned i, const char *mots);
bool apres_fait(const Releve *r, unsigned i, const char *mots);
bool demande(const Releve *r, const char *mots);
bool meme_nom(const char *forme, const char *nom);
bool demande_nom(const Releve *r, const char *nom);
bool lire_etapes(const Releve *r);
bool lire_comptes(const Releve *r);
bool lire_reliquats(const Releve *r);
bool convertir_mesures(const Releve *r);
bool ventiler(const Releve *r);
RefIR groupes_de_mille(RecitIR *t);
bool lire_reperes(const Releve *r);
bool lire_echelles(const Releve *r);
bool lire_precisions(const Releve *r);
bool composer_cadences(const Releve *r);
bool suivre_suite(const Releve *r);
bool resoudre_inconnue(const Releve *r);
bool bilan_cible(const Releve *r);
bool appliquer_periode(const Releve *r);
bool prix_unitaires(const Releve *r);
bool chronologie(const Releve *r);
/* Une ligne de la distribution porte un effectif et une quantité par
   membre. Quand le texte annonce le total des membres, le reconstruire
   avant de valider la somme des produits. */
typedef struct {
    RefIR effectif;
    RefIR quantite;
} Groupe;

RefIR distribuer(const Releve *r, const Groupe *lignes, unsigned n, RefIR annonce);
bool compter_effectifs(const Releve *r);
bool compter_groupes(const Releve *r);
bool partager_releve(const Releve *r);
bool comparer_releve(const Releve *r);
typedef enum { PART, HAUSSE, BAISSE } ActionTaux;
RefIR centieme(const Releve *r, RefIR base, RefIR taux, ActionTaux action);
RefIR lots_complets(const Releve *r, RefIR besoin, RefIR taille);
RefIR lots_necessaires(const Releve *r, RefIR besoin, RefIR taille);
RefIR reste_positif(const Releve *r, RefIR x);
RefIR quantite_hebdomadaire(const Releve *r);
const char *condition_proposee(const Releve *r, RefIR *resultat, const char **motif);
/* Le profil ne participe pas au calcul des deux valeurs. */
typedef struct {
    bool premiere;
    const char *motif;
} Convention;
const char *hypotheses(const Releve *r, RefIR *oui, RefIR *non, Convention *profil);
const char *conventions(const Releve *r, RefIR *oui, RefIR *non, Convention *profil);
RefIR vente_terrain(const Releve *r, RefIR *autre);
RefIR parts_liees(const Releve *r);
bool repartir_fractions(const Releve *r);
bool relier_groupes(const Releve *r);
bool composer_lots(const Releve *r);
bool composer_taux(const Releve *r);
bool appliquer_taux(const Releve *r);
bool mesures_composees(const Releve *r);
bool capacite_discrete(const Releve *r);
bool relire_grandeurs(Composition *c);
const char *examiner_relations(const Releve *r, RefIR *a, RefIR *b, const char **motif);
RefIR donnees_explicites(const Releve *r);
RefIR duree_explicite(const Releve *r);
RefIR condition_explicite(const Releve *r);
RefIR choix_explicite(const Releve *r);
RefIR convention_explicite(const Releve *r);
RefIR variation_explicite(const Releve *r);
#endif

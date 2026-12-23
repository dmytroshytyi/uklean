/* Author : Dmytro Shytyi , date 22:12:2026 */
#ifndef UKLEAN_RELATIONS_INTERNE_H
#define UKLEAN_RELATIONS_INTERNE_H

#include "relations.h"

enum { PLACES = 16, CONDITIONS = 16, VARIABLES = 32, ENONCES = 256,
       FAITS = 1024, REPONSES = 256, ESSAIS = 2000000 };

typedef struct {
    const char *mots[PLACES];
    unsigned n;
    bool negatif;
} Motif;

typedef struct {
    Motif conditions[CONDITIONS], conclusion;
    unsigned n;
    bool question;
} PhraseRelation;

typedef struct {
    const char *noms[VARIABLES], *valeurs[VARIABLES];
    unsigned n;
} Liens;

/* Le premier témoin est conservé. Chaque prémisse appartient à un tour antérieur. */
typedef struct {
    Motif fait;
    unsigned phrase, appuis[CONDITIONS];
} EtapeRelation;

typedef struct {
    Liens liens;
    unsigned question, oui, non;  /* FAITS désigne l'absence de preuve. */
} Reponse;

typedef struct {
    PhraseRelation phrases[ENONCES];
    EtapeRelation etapes[FAITS];
    Reponse reponses[REPONSES];
    unsigned n, faits, tours, essais, limite, total;
} Relations;

bool lier_mots(const Motif *motif, const Motif *fait, Liens *liens);
unsigned indice_fait(const Relations *r, const Motif *m);
bool saturer_relations(Relations *r, unsigned budget);
/* Énumérer toutes les justifications sur une clôture déjà calculée. */
typedef bool (*VisiteRelation)(void *, const EtapeRelation *);
bool visiter_relations(Relations *r, VisiteRelation visite, void *contexte);
bool instancier(Motif *m, const Liens *e);

enum { HYPOTHESES = 8, SCHEMAS = 2048, RESERVE = 64, OPTIONS = 52 };
typedef enum { INDUCTION, ANALOGIE, LACUNE, TRANSFERT } Origine;

typedef struct {
    Origine origine;
    unsigned indice, carte, tours;
    const PhraseRelation *apprise;
} SourceRelation;

typedef struct {
    PhraseRelation phrase;
    SourceRelation source;
} PropositionRelation;

typedef struct {
    Relations *modele;
    unsigned question, fait, taille;
    SourceRelation sources[ENONCES];
    unsigned retraits[ENONCES];
} Solution;

/* Les ajouts proposés restent séparés des corrections d'observations. */
typedef struct {
    PropositionRelation ajouts[OPTIONS];
    unsigned positions[OPTIONS], n;
    bool retrait, limite;
} Options;

typedef struct {
    Options options;
    const Relations *base;
    Solution solutions[HYPOTHESES];
    Relations *essai;
    PropositionRelation reserve[RESERVE];
    unsigned candidats;
    bool tronque;
    unsigned nombre, budget, parcours, essais;
    bool limite;
    int erreur;
} Exploration;

bool ouverte(const Relations *r, unsigned i);
bool poursuivre(Exploration *e);
bool meme_motif(const Motif *a, const Motif *b);
void essayer(Exploration *e, const PhraseRelation *p, Origine origine, unsigned indice, unsigned carte);
void generaliser_exemples(Exploration *e);
void transferer_regles(Exploration *e, bool induites);
void tester_groupe(Exploration *e, Relations *sans, const PropositionRelation *choix, unsigned taille);
bool compatible(const Relations *base, const Relations *essai);
bool recalculer(Exploration *e, Relations *r);
void retenir_option(Exploration *e, const PropositionRelation *p);
int comparer_options(FILE *s, const Relations *r, Options *o);
void ecrire_option(FILE *s, const PropositionRelation *p);
void ecrire_libelle(FILE *s, const PhraseRelation *p);
void composer_relations(Exploration *e);
unsigned statut_relation(const Relations *r, Motif m);
int examiner_retraits(FILE *s, const Relations *r);
int proposer_relations(FILE *sortie, const Relations *r, unsigned *nombre);
void ecrire_regle(FILE *s, const PhraseRelation *p);
int emettre_hypothese(FILE *s, const Solution *solution, unsigned numero);
void distinguer(FILE *s, const Exploration *e);
int emettre_relations(FILE *sortie, const Relations *r);

#endif

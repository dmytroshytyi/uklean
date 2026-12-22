/* Author : Dmytro Shytyi , date 22:12:2026 */
#ifndef UKLEAN_RELATIONS_INTERNE_H
#define UKLEAN_RELATIONS_INTERNE_H

#include "relations.h"

enum { PLACES = 16, CONDITIONS = 8, VARIABLES = 32, ENONCES = 128,
       FAITS = 1024, REPONSES = 128, ESSAIS = 2000000 };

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
bool instancier(Motif *m, const Liens *e);

enum { HYPOTHESES = 4, SCHEMAS = 512 };
typedef enum { INDUCTION, ANALOGIE, LACUNE } Origine;

typedef struct {
    Relations *modele;
    Origine origine;
    unsigned question, fait, indice, carte;
} Solution;

typedef struct {
    const Relations *base;
    Solution solutions[HYPOTHESES];
    Relations *essai;
    unsigned nombre, budget, parcours, essais;
    bool limite;
    int erreur;
} Exploration;

bool ouverte(const Relations *r, unsigned i);
bool poursuivre(Exploration *e);
bool meme_motif(const Motif *a, const Motif *b);
void essayer(Exploration *e, const PhraseRelation *p, Origine origine, unsigned indice, unsigned carte);
void generaliser_exemples(Exploration *e);
void transferer_regles(Exploration *e);
void chercher_lacunes(Exploration *e);
int proposer_relations(FILE *sortie, const Relations *r, unsigned *nombre);
void ecrire_regle(FILE *s, const PhraseRelation *p);
int emettre_hypothese(FILE *s, const Solution *solution, unsigned numero);
void distinguer(FILE *s, const Exploration *e);
int emettre_relations(FILE *sortie, const Relations *r);

#endif

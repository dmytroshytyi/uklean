/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_APPRENTISSAGE_H
#define UKLEAN_APPRENTISSAGE_H
#include "registre_continu.h"

/* Une procédure désigne des opérations sur des nœuds, jamais des réponses. */
typedef struct { char op; unsigned axe, noeud; } EtapeRecherche;
typedef struct { EtapeRecherche etapes[P_AXES]; unsigned n; } Strategie;
typedef struct {
    RecitIR mots;
    ProgrammePareto p;
    Intervalle domaine[P_AXES];
} ProblemeContinu;

EtatContinu preparer_probleme(const char *texte, size_t n, ProblemeContinu *pb);
bool variation_automatique(const ProblemeContinu *pb, VariationAutomatique *v);
bool images_programme(const ProgrammePareto *p, const Intervalle *boite, Intervalle *v);
bool chercher_strategie(const ProblemeContinu *pb, Strategie *methode, bool rejouer,
                        Optimum *solution, unsigned *essais);
void preuve_variation(FILE *f, const ProgrammePareto *p, Rat lip);
int apprendre_cli(int argc, char **argv);
#endif

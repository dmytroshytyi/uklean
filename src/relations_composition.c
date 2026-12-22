/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"
#include <stdlib.h>
#include <string.h>

/* Deux bits indépendants pour conserver les contradictions explicites. */
unsigned statut_relation(const Relations *r, Motif m)
{
    unsigned pour = indice_fait(r, &m) != FAITS;
    m.negatif = !m.negatif;
    return pour | ((unsigned)(indice_fait(r, &m) != FAITS) << 1);
}

typedef struct {
    Exploration *e;
    Relations *contexte, *sans;
    PropositionRelation choix[AJOUTS];
    Motif lacunes[RESERVE];
    unsigned n, taille;
} Recherche;

/* Repartir du programme initial pour chaque sous-ensemble. Les témoins
   d'un autre modèle pourraient reposer sur la proposition retirée. */
static bool calculer(Recherche *t, Relations *r, unsigned n, unsigned retirer)
{
    const Relations *base = t->e->base;
    memcpy(r->phrases, base->phrases, base->n * sizeof *r->phrases);
    r->n = base->n;
    for (unsigned j = 0; j < n; ++j)
        if (j != retirer) r->phrases[r->n++] = t->choix[j].phrase;
    return recalculer(t->e, r);
}

static void evaluer(Recherche *t)
{
    Exploration *e = t->e;
    const Relations *base = e->base;
    if (!e->essai) e->essai = calloc(1, sizeof *e->essai);
    if (!e->essai) { e->erreur = 5; return; }
    Relations *r = e->essai;
    if (!calculer(t, r, t->taille, AJOUTS)) return;
    unsigned buts[REPONSES], n = 0;
    for (unsigned i = 0; i < base->total; ++i) {
        if (!ouverte(base, i)) continue;
        unsigned q = base->reponses[i].question;
        if (statut_relation(r, base->phrases[q].conclusion)) buts[n++] = q;
    }
    if (!n || !compatible(base, r)) return;

    /* Une combinaison est minimale par inclusion si chaque retrait
       individuel rouvre la même question. Les règles sont monotones. */
    Solution s = {.modele = r, .taille = t->taille};
    for (unsigned j = 0; j < t->taille; ++j) {
        if (!calculer(t, t->sans, t->taille, j)) return;
        unsigned restants = 0;
        for (unsigned k = 0; k < n; ++k)
            if (!statut_relation(t->sans, base->phrases[buts[k]].conclusion))
                buts[restants++] = buts[k];
        if (!(n = restants)) return;
        s.retraits[j] = t->sans->tours;
        s.sources[j] = t->choix[j].source;
    }
    s.question = buts[0];
    Motif m = base->phrases[s.question].conclusion;
    s.fait = indice_fait(r, &m);
    if (s.fait == FAITS) {
        m.negatif = !m.negatif;
        s.fait = indice_fait(r, &m);
    }
    e->solutions[e->nombre++] = s;
    e->essai = NULL;
}

static void choisir_faits(Recherche *t, unsigned k, unsigned debut)
{
    if (k == t->taille) { evaluer(t); return; }
    for (unsigned i = debut; i + t->taille - k <= t->n && poursuivre(t->e); ++i) {
        t->choix[k] = (PropositionRelation){.phrase.conclusion = t->lacunes[i],
                                             .source.origine = LACUNE};
        choisir_faits(t, k + 1, i + 1);
    }
}

static void choisir_regles(Recherche *t, unsigned regles, unsigned k, unsigned debut)
{
    Exploration *e = t->e;
    if (k < regles) {
        for (unsigned i = debut; i + regles - k <= e->candidats && poursuivre(e); ++i) {
            t->choix[k] = e->reserve[i];
            choisir_regles(t, regles, k + 1, i + 1);
        }
        return;
    }
    if (k == t->taille) { evaluer(t); return; }

    /* Les règles proposées ouvrent à leur tour de nouveaux sous-buts.
       Un conflit dans un préfixe persisterait dans toutes ses extensions. */
    const Relations *modele = e->base;
    if (k) {
        if (!calculer(t, t->contexte, k, AJOUTS) || !compatible(e->base, t->contexte)) return;
        modele = t->contexte;
    }
    t->n = relever_lacunes(e, modele, t->lacunes);
    choisir_faits(t, k, 0);
}

void composer_relations(Exploration *e)
{
    if (!poursuivre(e)) return;
    Recherche t = {.e = e};
    t.contexte = calloc(1, sizeof *t.contexte);
    t.sans = calloc(1, sizeof *t.sans);
    if (!t.contexte || !t.sans) e->erreur = 5;
    for (t.taille = 2; t.taille <= AJOUTS && poursuivre(e); ++t.taille) {
        if (t.taille + e->base->n > ENONCES) { e->tronque = true; break; }
        for (unsigned faits = 0; faits <= t.taille && poursuivre(e); ++faits)
            choisir_regles(&t, t.taille - faits, 0, 0);
    }
    free(t.sans);
    free(t.contexte);
}

/* Contrefactuel local, sans changement du texte. Chercher d'abord les
   réparations d'un conflit. Le retrait d'un doublon ou d'une justification
   redondante ne change pas la réponse et n'est donc jamais annoncé. */
int examiner_retraits(FILE *s, const Relations *r)
{
    const char *const noms[] = {"ouvert", "affirmé", "nié", "conflit"};
    unsigned budget = ESSAIS, nombre = 0, essais = 0;
    Relations *sans = NULL;
    fputs("\ndef retraitsValides : Bool := true", s);
    for (unsigned priorite = 0; priorite < 2; ++priorite) {
        for (unsigned q = 0; q < r->total; ++q) {
            const Reponse *a = &r->reponses[q];
            unsigned avant = (a->oui != FAITS) | (2u * (a->non != FAITS));
            if (!avant || a->liens.n || (avant == 3) != (priorite == 0)) continue;
            bool appuis[FAITS] = {0}, utiles[ENONCES] = {0};
            if (a->oui != FAITS) appuis[a->oui] = true;
            if (a->non != FAITS) appuis[a->non] = true;
            for (unsigned i = r->faits; i-- > 0;) if (appuis[i]) {
                const EtapeRelation *t = &r->etapes[i];
                utiles[t->phrase] = true;
                for (unsigned j = 0; j < r->phrases[t->phrase].n; ++j)
                    appuis[t->appuis[j]] = true;
            }
            for (unsigned i = 0; i < r->n; ++i) {
                if (!utiles[i]) continue;
                if (nombre == 8 || essais++ == 64 || !budget) goto limite;
                if (!sans) sans = calloc(1, sizeof *sans);
                if (!sans) return 5;
                sans->n = 0;
                for (unsigned j = 0; j < r->n; ++j)
                    if (i != j) sans->phrases[sans->n++] = r->phrases[j];
                if (!saturer_relations(sans, budget)) goto limite;
                budget -= sans->essais;
                unsigned apres = statut_relation(sans, r->phrases[a->question].conclusion);
                if (apres == avant) continue;
                fprintf(s, " &&\n  -- Retrait %u %u %s %s\n"
                           "  retraitValide programme deductions %u %u %u \"%s\" \"%s\"",
                        a->question + 1, i + 1, noms[avant], noms[apres],
                        a->question, i, sans->tours, noms[avant], noms[apres]);
                ++nombre;
            }
        }
    }
    goto fin;
limite:
    fputs("\n-- Recherche de retraits limitée", s);
fin:
    fputc('\n', s);
    free(sans);
    return 0;
}

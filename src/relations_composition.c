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

/* Repartir du texte initial pour chaque sous-ensemble. Les témoins
   d'un autre modèle pourraient reposer sur la proposition retirée. */
static bool calculer(Exploration *e, Relations *r, const PropositionRelation *choix,
                     unsigned taille, unsigned retirer)
{
    const Relations *base = e->base;
    memcpy(r->phrases, base->phrases, base->n * sizeof *r->phrases);
    r->n = base->n;
    for (unsigned j = 0; j < taille; ++j)
        if (j != retirer) r->phrases[r->n++] = choix[j].phrase;
    return recalculer(e, r);
}

/* Le graphe suggère des ensembles. Seule leur réévaluation complète
   détermine la réponse, sa compatibilité et ses appuis. */
void tester_groupe(Exploration *e, Relations *sans, const PropositionRelation *choix, unsigned taille)
{
    const Relations *base = e->base;
    if (!taille || taille > ENONCES - base->n || !poursuivre(e)) return;
    if (!e->essai) e->essai = calloc(1, sizeof *e->essai);
    if (!e->essai) { e->erreur = 5; return; }
    Relations *r = e->essai;
    if (!calculer(e, r, choix, taille, taille)) return;
    unsigned buts[REPONSES], n = 0;
    for (unsigned i = 0; i < base->total; ++i) {
        if (!ouverte(base, i)) continue;
        unsigned q = base->reponses[i].question;
        if (statut_relation(r, base->phrases[q].conclusion)) buts[n++] = q;
    }
    if (!n || !compatible(base, r)) return;

    /* Une combinaison est minimale par inclusion si chaque retrait
       individuel rouvre la même question. Les règles sont monotones. */
    Solution s = {.modele = r, .taille = taille};
    for (unsigned j = 0; j < taille; ++j) {
        if (!calculer(e, sans, choix, taille, j)) return;
        unsigned restants = 0;
        for (unsigned k = 0; k < n; ++k)
            if (!statut_relation(sans, base->phrases[buts[k]].conclusion))
                buts[restants++] = buts[k];
        if (!(n = restants)) return;
        s.retraits[j] = sans->tours;
        s.sources[j] = choix[j].source;
    }
    s.question = buts[0];
    Motif m = base->phrases[s.question].conclusion;
    s.fait = indice_fait(r, &m);
    if (s.fait == FAITS) {
        m.negatif = !m.negatif;
        s.fait = indice_fait(r, &m);
    }
    if (taille == 1) {
        /* La première conséquence nouvelle dépend uniquement de la lacune
           et des faits déjà établis. Lean rejoue cette règle précise. */
        bool utile[FAITS] = {0};
        utile[s.fait] = true;
        for (unsigned j = s.fait + 1; j-- > 0;) {
            if (!utile[j]) continue;
            const EtapeRelation *t = &r->etapes[j];
            if (t->phrase >= base->n || indice_fait(base, &t->fait) != FAITS) continue;
            s.sources[0].indice = t->phrase;
            for (unsigned k = 0; k < base->phrases[t->phrase].n; ++k)
                utile[t->appuis[k]] = true;
        }
    }
    e->solutions[e->nombre++] = s;
    e->essai = NULL;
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
                if (nombre == 32 || essais++ == 256 || !budget) goto limite;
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

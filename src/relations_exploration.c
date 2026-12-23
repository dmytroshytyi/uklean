/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"
#include <string.h>

/* Une correspondance explicite associe deux prédicats dans une paire de
   domaines. On conserve les arguments, leur ordre, les signes et les liens. */
static bool correspondance(const PhraseRelation *p)
{
    const Motif *m = &p->conclusion;
    return !p->n && !p->question && !m->negatif && m->n == 5 &&
           !strcmp(m->mots[0], "Аналогія") && strcmp(m->mots[1], m->mots[3]);
}

static bool traduire(const Relations *r, const Motif *carte, Motif *m)
{
    if (m->n < 2 || *m->mots[1] == '$') return false;
    const char *cible = NULL;
    for (unsigned i = 0; i < r->n; ++i) {
        const PhraseRelation *p = &r->phrases[i];
        if (!correspondance(p)) continue;
        Motif a = p->conclusion;
        if (strcmp(a.mots[1], carte->mots[1]) || strcmp(a.mots[3], carte->mots[3]) ||
            strcmp(a.mots[2], m->mots[1])) continue;
        a.negatif = true;
        if (indice_fait(r, &a) != FAITS || (cible && strcmp(cible, a.mots[4]))) return false;
        cible = a.mots[4];
    }
    if (!cible) return false;
    m->mots[1] = cible;
    return true;
}

void transferer_regles(Exploration *e, bool induites)
{
    const Relations *r = e->base;
    unsigned avant = induites ? e->candidats : r->n;
    for (unsigned i = 0; i < r->n && poursuivre(e); ++i) {
        if (!correspondance(&r->phrases[i])) continue;
        const Motif *a = &r->phrases[i].conclusion;
        for (unsigned j = 0; j < avant && poursuivre(e); ++j) {
            if (induites && e->reserve[j].source.origine != INDUCTION) continue;
            PhraseRelation p = induites ? e->reserve[j].phrase : r->phrases[j];
            if (!p.n || p.conclusion.n < 2 || strcmp(p.conclusion.mots[1], a->mots[2]) ||
                !traduire(r, a, &p.conclusion)) continue;
            unsigned k = 0;
            while (k < p.n && traduire(r, a, &p.conditions[k])) ++k;
            if (k == p.n) essayer(e, &p, induites ? TRANSFERT : ANALOGIE, j, i);
        }
    }
}

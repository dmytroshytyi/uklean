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

void transferer_regles(Exploration *e)
{
    const Relations *r = e->base;
    for (unsigned i = 0; i < r->n && poursuivre(e); ++i) {
        if (!correspondance(&r->phrases[i])) continue;
        const Motif *a = &r->phrases[i].conclusion;
        for (unsigned j = 0; j < r->n && poursuivre(e); ++j) {
            PhraseRelation p = r->phrases[j];
            if (!p.n || p.conclusion.n < 2 || strcmp(p.conclusion.mots[1], a->mots[2]) ||
                !traduire(r, a, &p.conclusion)) continue;
            unsigned k = 0;
            while (k < p.n && traduire(r, a, &p.conditions[k])) ++k;
            if (k == p.n) essayer(e, &p, ANALOGIE, j, i);
        }
    }
}

enum { PROFONDEUR = 6 };

static void remonter(Exploration *e, Motif *chemin, unsigned niveau);

/* Joindre toutes les autres prémisses. Les variables de la prémisse absente
   doivent déjà être déterminées par le but ou par les faits établis. */
static void completer(Exploration *e, Motif *chemin, unsigned niveau,
                      unsigned regle, unsigned trou, unsigned k, Liens *liens)
{
    const Relations *r = e->base;
    const PhraseRelation *p = &r->phrases[regle];
    if (k == trou) ++k;
    if (k == p->n) {
        Motif m = p->conditions[trou];
        if (!instancier(&m, liens) || indice_fait(r, &m) != FAITS) return;
        Motif oppose = m;
        oppose.negatif = !m.negatif;
        if (indice_fait(r, &oppose) != FAITS) return;
        for (unsigned i = 0; i <= niveau; ++i)
            if (meme_motif(&chemin[i], &m) || meme_motif(&chemin[i], &oppose)) return;
        for (unsigned i = 0; i < r->n; ++i) {
            const PhraseRelation *q = &r->phrases[i];
            if (q->question && (meme_motif(&q->conclusion, &m) ||
                                meme_motif(&q->conclusion, &oppose))) return;
        }
        if (niveau + 1 < PROFONDEUR) {
            chemin[niveau + 1] = m;
            remonter(e, chemin, niveau + 1);
        }
        PhraseRelation fait = {.conclusion = m};
        essayer(e, &fait, LACUNE, regle, 0);
        return;
    }
    const Motif *c = &p->conditions[k];
    unsigned n = liens->n;
    for (unsigned i = 0; i < r->faits && poursuivre(e); ++i) {
        const Motif *f = &r->etapes[i].fait;
        liens->n = n;
        if (c->negatif == f->negatif && lier_mots(c, f, liens))
            completer(e, chemin, niveau, regle, trou, k + 1, liens);
    }
    liens->n = n;
}

static void remonter(Exploration *e, Motif *chemin, unsigned niveau)
{
    const Relations *r = e->base;
    for (unsigned i = 0; i < r->n && poursuivre(e); ++i) {
        const PhraseRelation *p = &r->phrases[i];
        Liens liens = {0};
        if (!p->n || (niveau && p->conclusion.negatif != chemin[niveau].negatif) ||
            !lier_mots(&p->conclusion, &chemin[niveau], &liens)) continue;
        for (unsigned j = 0; j < p->n && poursuivre(e); ++j)
            completer(e, chemin, niveau, i, j, 0, &liens);
    }
}

void chercher_lacunes(Exploration *e)
{
    const Relations *r = e->base;
    for (unsigned i = 0; i < r->total && poursuivre(e); ++i) {
        if (!ouverte(r, i)) continue;
        Motif chemin[PROFONDEUR] = {r->phrases[r->reponses[i].question].conclusion};
        remonter(e, chemin, 0);
    }
}

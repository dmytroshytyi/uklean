/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"
#include <stdint.h>
#include <string.h>

/* Anti-unification de deux observations. Un couple ordonné de valeurs
   différentes reçoit la même variable partout, même entre deux prémisses. */
typedef struct {
    const char *a[VARIABLES], *b[VARIABLES];
    unsigned n;
} Couples;

static const char *const noms[VARIABLES] = {
    "$v1", "$v2", "$v3", "$v4", "$v5", "$v6", "$v7", "$v8",
    "$v9", "$v10", "$v11", "$v12", "$v13", "$v14", "$v15", "$v16",
    "$v17", "$v18", "$v19", "$v20", "$v21", "$v22", "$v23", "$v24",
    "$v25", "$v26", "$v27", "$v28", "$v29", "$v30", "$v31", "$v32"
};

static uint32_t rapprocher(const Motif *a, const Motif *b, Couples *c, Motif *m)
{
    if (a->n != b->n || a->negatif != b->negatif || strcmp(a->mots[1], b->mots[1])) return 0;
    *m = *a;
    uint32_t variables = 0;
    for (unsigned i = 0; i < a->n; ++i) {
        const char *x = a->mots[i], *y = b->mots[i];
        if (!strcmp(x, y)) continue;
        unsigned j = 0;
        while (j < c->n && (strcmp(c->a[j], x) || strcmp(c->b[j], y))) ++j;
        if (j == VARIABLES) return 0;
        if (j == c->n) {
            c->a[j] = x;
            c->b[j] = y;
            ++c->n;
        }
        m->mots[i] = noms[j];
        variables |= UINT32_C(1) << j;
    }
    return variables;
}

enum { PREMISSES = 4 };
typedef struct {
    Exploration *e;
    const Motif *faits[ENONCES];
    unsigned n;
    PhraseRelation regle;
    Couples couples;
    uint32_t requis;
} Exemple;

/* Compter les conclusions distinctes attestées, indépendamment du nombre
   de substitutions qui permettent de les produire. */
static bool atteste(Exemple *x, unsigned k, Liens *l)
{
    if (k == x->regle.n) return true;
    const Motif *m = &x->regle.conditions[k];
    unsigned n = l->n;
    for (unsigned i = 0; i < x->n && poursuivre(x->e); ++i) {
        const Motif *f = x->faits[i];
        l->n = n;
        if (m->negatif == f->negatif && lier_mots(m, f, l) && atteste(x, k + 1, l)) return true;
    }
    l->n = n;
    return false;
}

static unsigned appuis(Exemple *x)
{
    const Motif *m = &x->regle.conclusion;
    unsigned n = 0;
    for (unsigned i = 0; i < x->n && poursuivre(x->e); ++i) {
        const Motif *f = x->faits[i];
        Liens l = {0};
        if (m->negatif == f->negatif && lier_mots(m, f, &l) && atteste(x, 0, &l)) ++n;
    }
    return n;
}

/* Étendre un motif connexe, à partir de la première variable du but.
   Les petites chaînes binaires ont déjà été traitées par le parcours direct. */
static void etendre(Exemple *x, uint32_t lies, unsigned longueur, bool large)
{
    PhraseRelation *p = &x->regle;
    if (p->n == longueur) {
        if ((lies & x->requis) != x->requis || (!large && longueur < 3)) return;
        unsigned n = appuis(x);
        if (n >= 2) essayer(x->e, p, INDUCTION, n, 0);
        return;
    }
    unsigned avant = x->couples.n;
    Motif *m = &p->conditions[p->n];
    for (unsigned i = 0; i < x->n && poursuivre(x->e); ++i) {
        const Motif *a = x->faits[i];
        if (!strcmp(a->mots[1], p->conclusion.mots[1])) continue;
        for (unsigned j = 0; j < x->n && poursuivre(x->e); ++j) {
            if (i == j) continue;
            x->couples.n = avant;
            uint32_t v = rapprocher(a, x->faits[j], &x->couples, m);
            if (!(v & (p->n ? lies : 1u))) continue;
            unsigned k = 0;
            while (k < p->n && !meme_motif(m, &p->conditions[k])) ++k;
            if (k < p->n) continue;
            ++p->n;
            etendre(x, lies | v, longueur, large || m->n != 3);
            --p->n;
        }
    }
    x->couples.n = avant;
}

/* Une conclusion sans consommateur ne peut résoudre aucune question,
   même indirectement. Un prédicat variable conserve toutes les possibilités. */
static bool consomme(const Relations *r, const Motif *m)
{
    for (unsigned i = 0; i < r->n; ++i) {
        const PhraseRelation *p = &r->phrases[i];
        for (unsigned j = 0; j < p->n + p->question; ++j) {
            const Motif *q = p->question ? &p->conclusion : &p->conditions[j];
            if (m->n == q->n && (*q->mots[1] == '$' || !strcmp(q->mots[1], m->mots[1])))
                return true;
        }
    }
    for (unsigned i = 0; i < r->n; ++i) {
        const Motif *a = &r->phrases[i].conclusion;
        if (!r->phrases[i].question && a->n == 5 && !strcmp(a->mots[0], "Аналогія") &&
            (!strcmp(a->mots[4], m->mots[1]) || !strcmp(a->mots[2], m->mots[1]))) return true;
    }
    return false;
}

void generaliser_exemples(Exploration *e)
{
    const Relations *r = e->base;
    Exemple x = {.e = e};
    for (unsigned i = 0; i < r->faits; ++i) {
        if (r->phrases[r->etapes[i].phrase].n) break;
        Motif m = r->etapes[i].fait;
        m.negatif = !m.negatif;
        if (m.n >= 2 && indice_fait(r, &m) == FAITS)
            x.faits[x.n++] = &r->etapes[i].fait;
    }
    bool cible[ENONCES];
    for (unsigned i = 0; i < x.n; ++i) cible[i] = consomme(r, x.faits[i]);
    for (unsigned longueur = 1; longueur <= PREMISSES && poursuivre(e); ++longueur)
        for (unsigned i = 0; i < x.n && poursuivre(e); ++i)
            for (unsigned j = i + 1; j < x.n && poursuivre(e); ++j) {
                if (!cible[i]) continue;
                const Motif *a = x.faits[i];
                x.couples.n = 0;
                x.requis = rapprocher(a, x.faits[j], &x.couples, &x.regle.conclusion);
                if (x.requis) etendre(&x, 0, longueur, a->n != 3);
            }
}

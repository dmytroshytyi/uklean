/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "relations_interne.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Un identifiant inférieur à RESERVE désigne une règle proposée.
   Les autres désignent les faits manquants, dédoublonnés par motif signé. */
enum { PLANS = 32, ARCS = 8 * FAITS };
typedef struct {
    uint16_t ids[ENONCES];
    unsigned n;
    bool intermediaires;
} Plan;

typedef struct {
    Plan plans[PLANS];
    unsigned n;
} Table;

typedef struct {
    Motif motif;
    Table *table;
    bool producteur;
} But;

typedef struct {
    unsigned cible, regle, n, besoins[CONDITIONS];
} Arc;

typedef struct {
    Exploration *e;
    const Relations *valeurs;
    But buts[FAITS];
    Arc arcs[ARCS];
    unsigned n, racines, total;
} Graphe;

static unsigned inscrire(Graphe *g, Motif m)
{
    for (unsigned i = 0; i < g->n; ++i)
        if (meme_motif(&g->buts[i].motif, &m)) return i;
    if (g->n == FAITS) { g->e->tronque = true; return FAITS; }
    /* Les tables sont allouées uniquement pour les buts atteints. */
    g->buts[g->n].table = calloc(1, sizeof(Table));
    if (!g->buts[g->n].table) { g->e->erreur = 5; return FAITS; }
    g->buts[g->n].motif = m;
    return g->n++;
}

/* Chaque arc relie une conclusion à TOUTES ses prémisses non établies.
   Un fait contraire déjà établi interdit l'ajout du signe demandé. */
static void relier(Graphe *g, unsigned cible, const PhraseRelation *p, unsigned regle,
                   const Liens *liens)
{
    Arc a = {.cible = cible, .regle = regle};
    Motif besoins[CONDITIONS];
    for (unsigned i = 0; i < p->n; ++i) {
        Motif m = p->conditions[i];
        if (!instancier(&m, liens)) return;
        unsigned etat = statut_relation(g->e->base, m);
        if (etat & 1u) continue;
        if (etat) return;
        besoins[a.n++] = m;
    }
    for (unsigned i = 0; i < a.n; ++i) {
        a.besoins[i] = inscrire(g, besoins[i]);
        if (a.besoins[i] == FAITS) return;
    }
    /* Les arcs d'une même cible sont contigus. Plusieurs substitutions
       peuvent laisser exactement les mêmes obligations. */
    for (unsigned i = g->total; i-- > 0 && g->arcs[i].cible == cible;) {
        const Arc *b = &g->arcs[i];
        if (a.regle == b->regle && a.n == b->n &&
            !memcmp(a.besoins, b->besoins, a.n * sizeof *a.besoins)) return;
    }
    if (g->total == ARCS) { g->e->tronque = true; return; }
    g->arcs[g->total++] = a;
    g->buts[cible].producteur = true;
}

/* La seule récursion porte sur les seize prémisses d'une règle.
   Une prémisse ultérieure peut fournir la valeur encore inconnue. */
static void ancrer(Graphe *g, unsigned cible, const PhraseRelation *p, unsigned regle,
                   unsigned k, Liens *liens)
{
    if (k == p->n) { relier(g, cible, p, regle, liens); return; }
    Motif m = p->conditions[k];
    if (!instancier(&m, liens)) {
        unsigned n = liens->n;
        for (unsigned i = 0; i < g->valeurs->faits && poursuivre(g->e); ++i) {
            const Motif *f = &g->valeurs->etapes[i].fait;
            liens->n = n;
            if (m.negatif == f->negatif && lier_mots(&p->conditions[k], f, liens))
                ancrer(g, cible, p, regle, k + 1, liens);
        }
        liens->n = n;
    }
    if (poursuivre(g->e)) ancrer(g, cible, p, regle, k + 1, liens);
}

static void construire(Graphe *g)
{
    Exploration *e = g->e;
    const Relations *r = e->base;
    for (unsigned i = 0; i < r->total; ++i) if (ouverte(r, i)) {
        Motif m = r->phrases[r->reponses[i].question].conclusion;
        inscrire(g, m);
        m.negatif = !m.negatif;
        inscrire(g, m);
    }
    g->racines = g->n;
    /* La file grandit à chaque nouveau sous-but. Un cycle retrouve une
       entrée existante, même quand le signe ou la règle change en chemin. */
    for (unsigned i = 0; i < g->n && poursuivre(e); ++i) {
        const Motif *m = &g->buts[i].motif;
        for (unsigned j = 0; j < r->n + e->candidats && poursuivre(e); ++j) {
            unsigned regle = j < r->n ? RESERVE : j - r->n;
            const PhraseRelation *p = j < r->n ? &r->phrases[j] : &e->reserve[regle].phrase;
            Liens liens = {0};
            if (p->n && p->conclusion.negatif == m->negatif && lier_mots(&p->conclusion, m, &liens))
                ancrer(g, i, p, regle, 0, &liens);
        }
    }
}

static bool inclus(const Plan *a, const Plan *b)
{
    unsigned i = 0;
    for (unsigned j = 0; i < a->n && j < b->n; ++j)
        if (a->ids[i] == b->ids[j]) ++i;
    return i == a->n;
}

/* Conserver une antichaîne. Préférer les observations élémentaires aux
   confirmations intermédiaires, puis les ensembles les plus petits. */
static bool retenir(Exploration *e, Table *t, const Plan *p)
{
    for (unsigned i = 0; i < t->n; ++i)
        if (inclus(&t->plans[i], p)) return false;
    unsigned n = 0, pos = 0;
    for (unsigned i = 0; i < t->n; ++i) {
        const Plan *q = &t->plans[i];
        if (inclus(p, q)) continue;
        if ((!q->intermediaires && p->intermediaires) ||
            (q->intermediaires == p->intermediaires && q->n <= p->n)) ++pos;
        t->plans[n++] = *q;
    }
    if (n == PLANS) {
        e->tronque = true;
        if (pos == PLANS) return false;
        --n;
    }
    for (unsigned i = n; i > pos; --i) t->plans[i] = t->plans[i - 1];
    t->plans[pos] = *p;
    t->n = n + 1;
    return true;
}

/* Union triée. Une prémisse partagée par plusieurs branches ne coûte
   qu'un ajout et ne sera contrôlée qu'une fois lors des retraits. */
static void reunir(Graphe *g, Table *t, const Plan *a, const Plan *b)
{
    Plan p = {0};
    unsigned i = 0, j = 0;
    while (i < a->n || j < b->n) {
        unsigned x = i < a->n ? a->ids[i] : UINT16_MAX;
        unsigned y = j < b->n ? b->ids[j] : UINT16_MAX;
        unsigned id = x < y ? x : y;
        if (x == id) ++i;
        if (y == id) ++j;
        if (p.n == ENONCES - g->e->base->n) { g->e->tronque = true; return; }
        p.ids[p.n++] = id;
        if (id >= RESERVE && g->buts[id - RESERVE].producteur) p.intermediaires = true;
    }
    retenir(g->e, t, &p);
}

static bool propager(Graphe *g, const Arc *a)
{
    Table t = {.n = 1};
    if (a->regle < RESERVE) t.plans[0] = (Plan){.ids = {a->regle}, .n = 1};
    for (unsigned i = 0; i < a->n && t.n; ++i) {
        const Table *b = g->buts[a->besoins[i]].table;
        Table suite = {0};
        for (unsigned j = 0; j < t.n; ++j)
            for (unsigned k = 0; k < b->n; ++k) {
                if (!poursuivre(g->e)) return false;
                reunir(g, &suite, &t.plans[j], &b->plans[k]);
            }
        t = suite;
    }
    bool change = false;
    for (unsigned i = 0; i < t.n; ++i)
        change |= retenir(g->e, g->buts[a->cible].table, &t.plans[i]);
    return change;
}

static void resoudre(Graphe *g)
{
    /* Les deux signes d'une question sont réservés aux déductions.
       Un autre sous-but peut être confirmé explicitement par l'utilisateur. */
    for (unsigned i = g->racines; i < g->n; ++i) {
        But *b = &g->buts[i];
        b->table->plans[0] = (Plan){.ids = {RESERVE + i}, .n = 1,
                                    .intermediaires = b->producteur};
        b->table->n = 1;
    }
    bool change;
    do {
        change = false;
        for (unsigned i = g->total; i-- > 0 && poursuivre(g->e);)
            change |= propager(g, &g->arcs[i]);
    } while (change && poursuivre(g->e));
}

static void verifier_plans(Graphe *g, Relations *sans)
{
    Exploration *e = g->e;
    unsigned debut = e->nombre;
    Plan retenus[HYPOTHESES];
    PropositionRelation *choix = calloc(ENONCES, sizeof *choix);
    if (!choix) { e->erreur = 5; return; }
    /* La comparaison collective peut réunir plus de huit réponses.
       Recueillir aussi les plans qui ne seront pas affichés isolément. */
    for (unsigned k = 0; k < PLANS && !e->options.limite; ++k)
        for (unsigned i = 0; i < g->racines && !e->options.limite; ++i) {
            const Table *t = g->buts[i].table;
            if (k >= t->n) continue;
            const Plan *p = &t->plans[k];
            for (unsigned j = 0; j < p->n && !e->options.limite; ++j) {
                unsigned id = p->ids[j];
                if (id < RESERVE) retenir_option(e, &e->reserve[id]);
                else {
                    PropositionRelation ajout = {.phrase.conclusion = g->buts[id - RESERVE].motif,
                                                  .source.origine = LACUNE};
                    retenir_option(e, &ajout);
                }
            }
        }
    /* Alterner les questions et les deux signes avant de montrer une
       seconde explication pour une même cible. */
    for (unsigned k = 0; k < PLANS; ++k) {
        for (unsigned i = 0; i < g->racines; ++i) {
            const Table *t = g->buts[i].table;
            if (k >= t->n) continue;
            const Plan *p = &t->plans[k];
            if (!p->n || (p->n == 1 && p->ids[0] < RESERVE)) continue;
            unsigned n = e->nombre;
            bool vu = false;
            for (unsigned j = debut; j < n; ++j)
                if (retenus[j].n == p->n && inclus(&retenus[j], p)) vu = true;
            if (vu) continue;
            if (e->nombre == HYPOTHESES) { e->tronque = true; break; }
            if (!poursuivre(e)) break;
            for (unsigned j = 0; j < p->n; ++j) {
                unsigned id = p->ids[j];
                if (id < RESERVE) choix[j] = e->reserve[id];
                else choix[j] = (PropositionRelation){
                    .phrase.conclusion = g->buts[id - RESERVE].motif, .source.origine = LACUNE};
            }
            tester_groupe(e, sans, choix, p->n);
            if (n < e->nombre) retenus[n] = *p;
        }
    }
    free(choix);
    /* Le format de restitution place les propositions simples en tête. */
    for (unsigned i = debut + 1; i < e->nombre; ++i) {
        Solution s = e->solutions[i];
        unsigned j = i;
        while (j > debut && e->solutions[j - 1].taille > s.taille) {
            e->solutions[j] = e->solutions[j - 1];
            --j;
        }
        e->solutions[j] = s;
    }
}

void composer_relations(Exploration *e)
{
    if (!poursuivre(e)) return;
    Graphe *g = calloc(1, sizeof *g);
    Relations *tmp = calloc(1, sizeof *tmp);
    if (!g || !tmp) { e->erreur = 5; goto fin; }
    const Relations *r = e->base;
    g->e = e;
    g->valeurs = r;
    /* Les conséquences possibles des règles proposées servent uniquement
       à lier des variables. Aucun de ces faits ne valide une prémisse. */
    if (r->n + e->candidats > ENONCES) e->tronque = true;
    else if (e->candidats) {
        memcpy(tmp->phrases, r->phrases, r->n * sizeof *r->phrases);
        tmp->n = r->n;
        for (unsigned i = 0; i < e->candidats; ++i)
            tmp->phrases[tmp->n++] = e->reserve[i].phrase;
        if (saturer_relations(tmp, e->budget / 8)) g->valeurs = tmp;
        else e->tronque = true;
        e->budget -= tmp->essais;
        ++e->essais;
    }
    construire(g);
    resoudre(g);
    verifier_plans(g, tmp);
fin:
    free(tmp);
    if (g) for (unsigned i = 0; i < g->n; ++i) free(g->buts[i].table);
    free(g);
}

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

enum { PROFONDEUR = 6 };

typedef struct {
    Exploration *e;
    const Relations *modele;
    Motif chemin[PROFONDEUR];
    Motif *faits;
    unsigned n;
} Parcours;

static void remonter(Parcours *parcours, unsigned niveau);

/* Le but et les prémisses établies donnent les valeurs possibles. La
   collecte multiple peut laisser d'autres prémisses en attente. Aucun
   mot nouveau n'est inventé pour compléter une variable libre. */
static void completer(Parcours *parcours, unsigned niveau, unsigned regle,
                      unsigned trou, unsigned k, Liens *liens)
{
    Exploration *e = parcours->e;
    const Relations *r = parcours->modele;
    const PhraseRelation *p = &r->phrases[regle];
    if (k == trou) ++k;
    if (k == p->n) {
        Motif m = p->conditions[trou];
        if (!instancier(&m, liens) || statut_relation(r, m)) return;
        Motif oppose = m;
        oppose.negatif = !m.negatif;
        for (unsigned i = 0; i <= niveau; ++i)
            if (meme_motif(&parcours->chemin[i], &m) ||
                meme_motif(&parcours->chemin[i], &oppose)) return;
        for (unsigned i = 0; i < r->n; ++i) {
            const PhraseRelation *q = &r->phrases[i];
            if (q->question && (meme_motif(&q->conclusion, &m) ||
                                meme_motif(&q->conclusion, &oppose))) return;
        }
        if (parcours->faits) {
            for (unsigned i = 0; i < parcours->n; ++i)
                if (meme_motif(&parcours->faits[i], &m)) return;
            if (parcours->n == RESERVE) { e->tronque = true; return; }
            parcours->faits[parcours->n++] = m;
        }
        if (niveau + 1 < PROFONDEUR) {
            parcours->chemin[niveau + 1] = m;
            remonter(parcours, niveau + 1);
        }
        if (!parcours->faits) {
            PhraseRelation fait = {.conclusion = m};
            essayer(e, &fait, LACUNE, regle, 0);
        }
        return;
    }
    const Motif *c = &p->conditions[k];
    unsigned n = liens->n;
    for (unsigned i = 0; i < r->faits && poursuivre(e); ++i) {
        const Motif *f = &r->etapes[i].fait;
        liens->n = n;
        if (c->negatif == f->negatif && lier_mots(c, f, liens))
            completer(parcours, niveau, regle, trou, k + 1, liens);
    }
    liens->n = n;
    if (parcours->faits && poursuivre(e))
        completer(parcours, niveau, regle, trou, k + 1, liens);
}

static void remonter(Parcours *parcours, unsigned niveau)
{
    const Relations *r = parcours->modele;
    const Motif *but = &parcours->chemin[niveau];
    for (unsigned i = 0; i < r->n && poursuivre(parcours->e); ++i) {
        const PhraseRelation *p = &r->phrases[i];
        Liens liens = {0};
        if (!p->n || (niveau && p->conclusion.negatif != but->negatif) ||
            !lier_mots(&p->conclusion, but, &liens)) continue;
        for (unsigned j = 0; j < p->n && poursuivre(parcours->e); ++j)
            completer(parcours, niveau, i, j, 0, &liens);
    }
}

unsigned relever_lacunes(Exploration *e, const Relations *modele, Motif *faits)
{
    const Relations *r = e->base;
    Parcours parcours = {.e = e, .modele = modele, .faits = faits};
    for (unsigned i = 0; i < r->total && poursuivre(e); ++i) {
        if (!ouverte(r, i)) continue;
        parcours.chemin[0] = r->phrases[r->reponses[i].question].conclusion;
        if (!statut_relation(modele, parcours.chemin[0])) remonter(&parcours, 0);
    }
    return parcours.n;
}

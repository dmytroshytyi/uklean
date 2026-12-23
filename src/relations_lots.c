/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "relations_lots.h"
#include <stdlib.h>
#include <string.h>

/* La plus petite opération du composant lui donne son numéro. */
static unsigned racine(Circuit *c, unsigned i)
{
    while (c->parents[i] != i) {
        c->parents[i] = c->parents[c->parents[i]];
        i = c->parents[i];
    }
    return i;
}

static void unir(Circuit *c, unsigned i, unsigned j)
{
    i = racine(c, i);
    j = racine(c, j);
    if (i < j) c->parents[j] = i;
    else c->parents[i] = j;
}

/* Inclure toutes les preuves possibles, y compris les preuves de secours.
   En mode ajout, les faits initiaux vrais dans tous les mondes peuvent
   servir à deux groupes différents sans créer de dépendance. */
static bool compiler_instance(void *contexte, const EtapeRelation *t)
{
    Circuit *c = contexte;
    unsigned i = indice_fait(&c->univers, &t->fait);
    if (i == FAITS) return false;
    if (c->constant[i]) return true;
    if (c->n == INSTANCES) return false;
    Instance *p = &c->regles[c->n++];
    p->but = i;
    p->choix = c->selecteur[t->phrase];
    if (p->choix != OPTIONS) unir(c, OPTIONS + i, p->choix);
    for (unsigned j = 0; j < c->univers.phrases[t->phrase].n; ++j) {
        unsigned k = t->appuis[j];
        if (c->constant[k]) continue;
        p->appuis[p->n++] = k;
        unir(c, OPTIONS + i, OPTIONS + k);
    }
    return true;
}

static bool repartir(Circuit *c, const Options *o)
{
    Relations *u = &c->univers;
    for (unsigned i = 0; i < u->faits; ++i) {
        Motif m = u->etapes[i].fait;
        m.negatif = !m.negatif;
        unsigned j = c->contraire[i] = indice_fait(u, &m);
        if (j != FAITS) unir(c, OPTIONS + i, OPTIONS + j);
    }
    for (unsigned i = 0; i < o->n; ++i) {
        unsigned groupe = c->origine[i] = racine(c, i);
        Lot *l = &c->lots[groupe];
        if (l->n == LARGEUR) { c->exclure = i; return false; }
        c->rang[i] = l->n;
        l->indices[l->n++] = i;
    }
    unsigned total = 0, petit = 0, grand = 0;
    for (unsigned i = 0; i < o->n; ++i) {
        Lot *l = &c->lots[i];
        if (!l->n) continue;
        l->taille = 1u << l->n;
        l->blocs = (l->taille + 63) / 64;
        total += l->blocs;
        if (l->n < c->lots[petit].n) petit = i;
        if (l->n >= c->lots[grand].n) grand = i;
    }
    c->exclure = c->lots[grand].indices[c->lots[grand].n - 1];
    for (unsigned i = 0; i < u->faits; ++i) {
        unsigned g = racine(c, OPTIONS + i);
        /* Un composant sans opération a la même valeur dans chaque monde. */
        c->etiquette[i] = g < OPTIONS ? g : petit;
        total += c->lots[c->etiquette[i]].blocs;
    }
    if (total > 3u * 1024 * 1024) return false;
    c->memoire = calloc(total, sizeof *c->memoire);
    if (!c->memoire) return false;
    Masque *p = c->memoire;
    for (unsigned i = 0; i < o->n; ++i) {
        Lot *l = &c->lots[i];
        if (!l->n) continue;
        l->valides = p;
        p += l->blocs;
        memset(l->valides, 255, l->blocs * sizeof *p);
        if (l->taille < 64) l->valides[0] = (UINT64_C(1) << l->taille) - 1;
    }
    for (unsigned i = 0; i < u->faits; ++i) {
        Lot *l = &c->lots[c->etiquette[i]];
        c->valeurs[i] = p;
        if (c->constant[i]) memcpy(p, l->valides, l->blocs * sizeof *p);
        p += l->blocs;
    }
    return true;
}

/* Colonnes de la table de vérité. À partir du septième bit, une colonne
   est constante sur un bloc entier de 64 combinaisons. */
static Masque colonne(unsigned rang, unsigned bloc)
{
    static const Masque bas[] = {
        UINT64_C(0xaaaaaaaaaaaaaaaa), UINT64_C(0xcccccccccccccccc),
        UINT64_C(0xf0f0f0f0f0f0f0f0), UINT64_C(0xff00ff00ff00ff00),
        UINT64_C(0xffff0000ffff0000), UINT64_C(0xffffffff00000000)
    };
    if (rang < 6) return bas[rang];
    return (bloc >> (rang - 6)) & 1u ? UINT64_MAX : 0;
}

static bool propager(Circuit *c, bool retrait)
{
    unsigned budget = 32000000;
    bool change;
    do {
        change = false;
        for (unsigned j = 0; j < c->n; ++j) {
            const Instance *p = &c->regles[j];
            const Lot *l = &c->lots[c->etiquette[p->but]];
            unsigned travail = l->blocs * (1 + p->n);
            if (travail > budget) return false;
            budget -= travail;
            for (unsigned k = 0; k < l->blocs; ++k) {
                Masque v = l->valides[k];
                if (p->choix != OPTIONS) {
                    Masque choix = colonne(c->rang[p->choix], k);
                    v &= retrait ? ~choix : choix;
                }
                for (unsigned i = 0; i < p->n; ++i) v &= c->valeurs[p->appuis[i]][k];
                Masque *ligne = &c->valeurs[p->but][k];
                if (v & ~*ligne) { *ligne |= v; change = true; }
            }
        }
    } while (change);
    return true;
}

bool compiler_lots(Circuit *c, const Relations *r, const Options *o)
{
    Relations *u = &c->univers;
    c->exclure = o->n - 1;
    memcpy(u->phrases, r->phrases, r->n * sizeof *r->phrases);
    u->n = r->n;
    for (unsigned i = 0; i < ENONCES; ++i) c->selecteur[i] = OPTIONS;
    for (unsigned i = 0; i < o->n; ++i) {
        if (o->retrait) c->selecteur[o->positions[i]] = i;
        else {
            c->selecteur[u->n] = i;
            u->phrases[u->n++] = o->ajouts[i].phrase;
        }
    }
    if (!saturer_relations(u, ESSAIS)) return false;
    for (unsigned i = 0; i < OPTIONS + u->faits; ++i) c->parents[i] = i;
    for (unsigned i = 0; i < u->faits; ++i)
        c->constant[i] = !o->retrait && indice_fait(r, &u->etapes[i].fait) != FAITS;
    return visiter_relations(u, compiler_instance, c) && repartir(c, o) && propager(c, o->retrait);
}

unsigned projeter(const Lot *l, Masque global)
{
    unsigned local = 0;
    for (unsigned i = 0; i < l->n; ++i)
        if ((global >> l->indices[i]) & 1) local |= 1u << i;
    return local;
}

Masque deplier(const Lot *l, unsigned local)
{
    Masque global = 0;
    for (unsigned i = 0; i < l->n; ++i)
        if ((local >> i) & 1u) global |= UINT64_C(1) << l->indices[i];
    return global;
}

unsigned lire_etat(const Circuit *c, unsigned oui, unsigned non, unsigned local)
{
    unsigned k = local / 64, bit = local % 64;
    unsigned a = oui != FAITS && ((c->valeurs[oui][k] >> bit) & 1);
    unsigned b = non != FAITS && ((c->valeurs[non][k] >> bit) & 1);
    return a + 2 * b;
}

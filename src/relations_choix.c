/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "relations_interne.h"
#include <stdlib.h>
#include <string.h>

/* Chaque bit désigne une opération visible. Le masque zéro rejoue le
   texte initial. Les deux modes de recherche ont des budgets séparés. */
enum { MASQUES = 1u << OPTIONS, BUDGET = 500000 };
typedef struct {
    unsigned masque, etats[ENONCES], observations[OPTIONS];
} Variante;

typedef struct {
    unsigned cibles[ENONCES], n, tours[MASQUES], gain, cout, nombre;
    Variante meilleurs[MASQUES], exemples[OPTIONS+1];
    unsigned gains[OPTIONS+1];
} Bilan;

static bool fermee(const PhraseRelation *p)
{
    if (!p->question) return false;
    for (unsigned i = 0; i < p->conclusion.n; ++i)
        if (*p->conclusion.mots[i] == '$') return false;
    return true;
}

/* Deux répétitions ou une reformulation de signe opposé ne doivent pas
   augmenter le poids d'une même question. */
static void cibler(const Relations *r, bool retrait, Bilan *b)
{
    for (unsigned i = 0; i < r->n; ++i) {
        const PhraseRelation *p = &r->phrases[i];
        if (!fermee(p) || statut_relation(r, p->conclusion) != (retrait ? 3u : 0u)) continue;
        Motif m = p->conclusion;
        unsigned j = 0;
        while (j < b->n) {
            const Motif *q = &r->phrases[b->cibles[j]].conclusion;
            m.negatif = q->negatif;
            if (meme_motif(&m, q)) break;
            ++j;
        }
        if (j == b->n) b->cibles[b->n++] = i;
    }
}

/* Privilégier les observations des deux preuves d'un conflit. Une seconde
   passe inclut les doublons et les chemins de secours. Les règles restent. */
static void observations(const Relations *r, Options *o)
{
    bool fait[FAITS] = {0}, utile[ENONCES] = {0};
    for (unsigned i = 0; i < r->total; ++i) {
        const Reponse *a = &r->reponses[i];
        if (a->oui != FAITS && a->non != FAITS && fermee(&r->phrases[a->question]))
            fait[a->oui] = fait[a->non] = true;
    }
    for (unsigned i = r->faits; i-- > 0;) if (fait[i]) {
        const EtapeRelation *t = &r->etapes[i];
        utile[t->phrase] = true;
        for (unsigned j = 0; j < r->phrases[t->phrase].n; ++j) fait[t->appuis[j]] = true;
    }
    for (unsigned passe = 0; passe < 2; ++passe) {
        for (unsigned i = 0; i < r->n; ++i) {
            const PhraseRelation *p = &r->phrases[i];
            if (utile[i] != (passe == 0) || p->n || p->question ||
                !strcmp(p->conclusion.mots[0], "Аналогія")) continue;
            if (o->n == OPTIONS) { o->limite = true; return; }
            o->positions[o->n++] = i;
        }
    }
}

/* Les indices de suppression sont ceux du texte d'origine, y compris
   après plusieurs suppressions. Ne jamais modifier les phrases du lecteur. */
static unsigned appliquer(const Relations *r, const Options *o, unsigned masque, Relations *t)
{
    bool omis[ENONCES] = {0};
    unsigned cout = 0;
    for (unsigned i = 0; i < o->n; ++i) if (masque & (1u << i)) {
        ++cout;
        if (o->retrait) omis[o->positions[i]] = true;
    }
    t->n = 0;
    for (unsigned i = 0; i < r->n; ++i)
        if (!omis[i]) t->phrases[t->n++] = r->phrases[i];
    if (!o->retrait)
        for (unsigned i = 0; i < o->n; ++i)
            if (masque & (1u << i)) t->phrases[t->n++] = o->ajouts[i].phrase;
    return cout;
}

static bool preserve(const Relations *r, const Relations *t)
{
    for (unsigned i = 0; i < r->n; ++i) if (fermee(&r->phrases[i])) {
        Motif m = r->phrases[i].conclusion;
        unsigned avant = statut_relation(r, m);
        if ((avant == 1 || avant == 2) && statut_relation(t, m) != avant) return false;
    }
    return true;
}

static bool explorer(const Relations *r, const Options *o, Bilan *b, Relations *t)
{
    unsigned budget = BUDGET;
    b->tours[0] = r->tours;
    for (unsigned masque = 1; masque < (1u << o->n); ++masque) {
        unsigned cout = appliquer(r, o, masque, t);
        if (!saturer_relations(t, budget)) return false;
        /* Borner aussi le coût du recalcul des listes dans Lean. */
        unsigned travail = t->essais + (t->tours + 1) * t->faits * t->faits;
        if (travail > budget) return false;
        budget -= travail;
        b->tours[masque] = t->tours;
        if (o->retrait ? !preserve(r, t) : !compatible(r, t)) continue;
        Variante v = {.masque = masque};
        unsigned gain = 0;
        for (unsigned j = 0; j < b->n; ++j) {
            unsigned etat = statut_relation(t, r->phrases[b->cibles[j]].conclusion);
            if (o->retrait && !etat) { gain = 0; break; }
            v.etats[j] = etat;
            if (etat == 1 || etat == 2) ++gain;
        }
        /* Pour chaque coût, conserver le premier témoin du gain maximal. */
        if (gain > b->gains[cout]) {
            b->gains[cout] = gain;
            b->exemples[cout] = v;
        }
        if (!gain || gain < b->gain || (gain == b->gain && cout > b->cout)) continue;
        if (gain != b->gain || cout != b->cout) {
            b->nombre = 0;
            b->cout = cout;
            b->gain = gain;
        }
        if (!o->retrait) for (unsigned j = 0; j < o->n; ++j) {
            Motif m = o->ajouts[j].phrase.conclusion;
            m.negatif = false;
            if (!o->ajouts[j].phrase.n) v.observations[j] = statut_relation(t, m);
        }
        b->meilleurs[b->nombre++] = v;
    }
    return true;
}

/* Minimiser le nombre maximal de solutions encore possibles. Une absence
   d'information reste compatible avec chacune des deux réponses. */
static void publier_bilan(FILE *s, const Options *o, const Bilan *b, const char *nom)
{
    unsigned commun = b->meilleurs[0].masque, pivot = 0, oui = 0, non = 0, garanti = 0;
    for (unsigned i = 1; i < b->nombre; ++i) commun &= b->meilleurs[i].masque;
    if (!o->retrait) for (unsigned i = 0; i < o->n; ++i) {
        unsigned a = 0, z = 0;
        for (unsigned j = 0; j < b->nombre; ++j) {
            unsigned etat = b->meilleurs[j].observations[i];
            a += etat == 1;
            z += etat == 2;
        }
        if (a > garanti && z > garanti) {
            garanti = a < z ? a : z;
            pivot = i + 1;
            oui = b->nombre - z;
            non = b->nombre - a;
        }
    }
    fprintf(s, "\ndef libelles%s : List String := [", nom);
    for (unsigned i = 0; i < o->n; ++i) {
        fprintf(s, "%s\"", i ? ", " : "");
        if (o->retrait) fprintf(s, "%u", o->positions[i] + 1);
        else ecrire_libelle(s, &o->ajouts[i].phrase);
        fputc('"', s);
    }
    fprintf(s, "]\ndef bilan%s : List (List Nat) := [[%u,%u,%u,%u,%u,%u],[",
            nom, b->gain, b->cout, commun, pivot, oui, non);
    for (unsigned i = 0; i < b->n; ++i) fprintf(s, "%s%u", i ? "," : "", b->cibles[i] + 1);
    for (unsigned i = 0; i < b->nombre; ++i) {
        const Variante *v = &b->meilleurs[i];
        fprintf(s, "],[%u", v->masque);
        for (unsigned j = 0; j < b->n; ++j) fprintf(s, ",%u", v->etats[j]);
    }
    fprintf(s, "]]\ndef paliers%s : List (List Nat) := [", nom);
    unsigned atteint = 0;
    for (unsigned i = 1; i < b->cout; ++i) if (b->gains[i] > atteint) {
        const Variante *v = &b->exemples[i];
        fprintf(s, "%s[%u,%u,%u", atteint ? "," : "", b->gains[i], i, v->masque);
        for (unsigned j = 0; j < b->n; ++j) fprintf(s, ",%u", v->etats[j]);
        fputc(']', s);
        atteint = b->gains[i];
    }
    fprintf(s, "]\ndef valide%s := verifierBilan programme deductions [", nom);
    if (!o->retrait) for (unsigned i = 0; i < o->n; ++i) {
        if (i) fputs(", ", s);
        ecrire_option(s, &o->ajouts[i]);
    }
    fputs("] [", s);
    if (o->retrait) for (unsigned i = 0; i < o->n; ++i)
        fprintf(s, "%s%u", i ? ", " : "", o->positions[i]);
    fputs("] [", s);
    for (unsigned i = 0; i < (1u << o->n); ++i)
        fprintf(s, "%s%u", i ? ", " : "", b->tours[i]);
    fprintf(s, "] libelles%s bilan%s paliers%s\n", nom, nom, nom);
}

int comparer_options(FILE *s, const Relations *r, Options *o)
{
    const char *nom = o->retrait ? "Corrections" : "Ajouts";
    Bilan b = {0};
    cibler(r, o->retrait, &b);
    if (b.n && o->retrait) observations(r, o);
    if (b.n >= (o->retrait ? 1u : 2u) && o->n) {
        Relations *t = calloc(1, sizeof *t);
        if (!t) return 5;
        bool complet = explorer(r, o, &b, t);
        free(t);
        if (complet) publier_bilan(s, o, &b, nom);
        else fprintf(s, "\ndef valide%s := true\n", nom);
        if (!complet || o->limite) fprintf(s, "-- Comparaison limitée %s\n", nom);
    } else fprintf(s, "\ndef valide%s := true\n", nom);
    return ferror(s) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "relations_lots.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

/* Chaque groupe fournit son optimum, ses égalités et un témoin par coût.
   Le produit des groupes reste implicite, même pour des milliards de choix. */
typedef struct {
    unsigned oui, non, groupe;
} Cible;

typedef struct {
    unsigned gain;
    Masque masque;
} Palier;

typedef struct {
    Palier niveaux[OPTIONS + 1];
    Masque exemples[EXEMPLES], commun, total;
    unsigned gain, cout, nombre;
} Profil;

typedef struct {
    unsigned cibles[ENONCES], n, stables[ENONCES], lignes;
    Cible buts[ENONCES], questions[OPTIONS];
    unsigned oui[OPTIONS], non[OPTIONS], effectif[OPTIONS];
    Profil resultat;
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

static Cible localiser(const Circuit *c, Motif m)
{
    Cible q;
    q.oui = indice_fait(&c->univers, &m);
    m.negatif = !m.negatif;
    q.non = indice_fait(&c->univers, &m);
    unsigned i = q.oui != FAITS ? q.oui : q.non;
    q.groupe = i == FAITS ? 0 : c->etiquette[i];
    return q;
}

/* Les retraits ne doivent effacer ni une réponse acquise, ni les deux
   preuves d'un conflit. Les ajouts ne doivent créer aucun conflit. */
static void filtrer(Circuit *c, const Relations *r, const Options *o, Bilan *b)
{
    for (unsigned j = 0; j < b->n; ++j)
        b->buts[j] = localiser(c, r->phrases[b->cibles[j]].conclusion);
    if (o->retrait) {
        for (unsigned i = 0; i < r->n; ++i) if (fermee(&r->phrases[i])) {
            Cible q = localiser(c, r->phrases[i].conclusion);
            if (q.oui == FAITS && q.non == FAITS) continue;
            Lot *l = &c->lots[q.groupe];
            for (unsigned j = 0; j < l->blocs; ++j) {
                Masque v = q.oui == FAITS ? 0 : c->valeurs[q.oui][j];
                if (q.non != FAITS) v |= c->valeurs[q.non][j];
                l->valides[j] &= v;
            }
        }
        return;
    }
    for (unsigned i = 0; i < c->univers.faits; ++i) {
        unsigned k = c->contraire[i];
        if (k >= i || (c->constant[i] && c->constant[k])) continue;
        Lot *l = &c->lots[c->etiquette[i]];
        for (unsigned j = 0; j < l->blocs; ++j)
            l->valides[j] &= ~(c->valeurs[i][j] & c->valeurs[k][j]);
    }
    for (unsigned i = 0; i < o->n; ++i) {
        Motif m = o->ajouts[i].phrase.conclusion;
        m.negatif = false;
        if (!o->ajouts[i].phrase.n) b->questions[i] = localiser(c, m);
    }
}

static unsigned poids(unsigned x)
{
    unsigned n = 0;
    for (; x; x &= x - 1) ++n;
    return n;
}

static void retenir(Palier *p, unsigned gain, Masque masque)
{
    if (gain > p->gain || (gain == p->gain && masque < p->masque))
        *p = (Palier){gain, masque};
}

/* Un ajout ou retrait peut ne servir à rien. Le masque vide donne
   toujours une solution locale de gain nul et de coût nul. */
static void resoudre(const Circuit *c, const Options *o, Bilan *b, unsigned g, Profil *p)
{
    const Lot *l = &c->lots[g];
    unsigned indices[ENONCES], n = 0;
    for (unsigned i = 0; i < b->n; ++i)
        if (b->buts[i].groupe == g) indices[n++] = i;
    b->lignes += l->taille;
    for (unsigned m = 0; m < l->taille; ++m) {
        if (!((l->valides[m / 64] >> (m % 64)) & 1)) continue;
        unsigned gain = 0, cout = poids(m);
        unsigned etats[ENONCES];
        for (unsigned j = 0; j < n; ++j) {
            Cible q = b->buts[indices[j]];
            etats[j] = lire_etat(c, q.oui, q.non, m);
            if (etats[j] == 1 || etats[j] == 2) ++gain;
        }
        if (gain > p->niveaux[cout].gain)
            retenir(&p->niveaux[cout], gain, deplier(l, m));
        if (gain < p->gain || (gain == p->gain && cout > p->cout)) continue;
        Masque global = deplier(l, m);
        if (!p->total || gain != p->gain || cout != p->cout) {
            p->gain = gain;
            p->cout = cout;
            p->nombre = 0;
            p->total = 0;
            p->commun = global;
            for (unsigned j = 0; j < n; ++j) b->stables[indices[j]] = etats[j];
            for (unsigned j = 0; j < l->n; ++j)
                b->oui[l->indices[j]] = b->non[l->indices[j]] = 0;
        }
        ++p->total;
        p->commun &= global;
        if (p->nombre < EXEMPLES) p->exemples[p->nombre++] = global;
        for (unsigned j = 0; j < n; ++j)
            if (b->stables[indices[j]] != etats[j]) b->stables[indices[j]] = 0;
        if (!o->retrait) for (unsigned j = 0; j < l->n; ++j) {
            unsigned k = l->indices[j];
            if (o->ajouts[k].phrase.n) continue;
            Cible q = b->questions[k];
            unsigned etat = lire_etat(c, q.oui, q.non, m);
            b->oui[k] += etat == 1;
            b->non[k] += etat == 2;
        }
    }
    for (unsigned j = 0; j < l->n; ++j) b->effectif[l->indices[j]] = (unsigned)p->total;
}

static int ordre(const void *x, const void *y)
{
    Masque a = *(const Masque *)x, b = *(const Masque *)y;
    return (a > b) - (a < b);
}

/* Convolution des gains. À coût et gain égaux, le plus petit masque
   garde le même ordre quand on lui ajoute des bits disjoints. */
static void combiner(Profil *a, const Profil *b)
{
    Profil p = {.gain = a->gain + b->gain, .cout = a->cout + b->cout,
                .commun = a->commun | b->commun, .total = a->total * b->total};
    for (unsigned i = 0; i <= a->cout; ++i) {
        if (i && !a->niveaux[i].gain) continue;
        for (unsigned j = 0; j <= b->cout; ++j) {
            if (j && !b->niveaux[j].gain) continue;
            const Palier *x = &a->niveaux[i], *y = &b->niveaux[j];
            retenir(&p.niveaux[i+j], x->gain + y->gain, x->masque | y->masque);
        }
    }
    Masque ordre_global[EXEMPLES * EXEMPLES];
    unsigned n = 0;
    for (unsigned i = 0; i < a->nombre; ++i)
        for (unsigned j = 0; j < b->nombre; ++j)
            ordre_global[n++] = a->exemples[i] | b->exemples[j];
    qsort(ordre_global, n, sizeof *ordre_global, ordre);
    p.nombre = n < EXEMPLES ? n : EXEMPLES;
    memcpy(p.exemples, ordre_global, p.nombre * sizeof *p.exemples);
    *a = p;
}

static void reponses(FILE *s, const Circuit *c, const Bilan *b, Masque masque)
{
    for (unsigned j = 0; j < b->n; ++j) {
        Cible q = b->buts[j];
        unsigned local = projeter(&c->lots[q.groupe], masque);
        fprintf(s, ",%u", lire_etat(c, q.oui, q.non, local));
    }
    fputc(']', s);
}

static void publier_bilan(FILE *s, const Options *o, const Bilan *b, const Circuit *c, const char *nom)
{
    const Profil *p = &b->resultat;
    Masque total = p->gain ? p->total : 0;
    Masque oui = 0, non = 0, garanti = 0;
    unsigned pivot = 0;
    if (!o->retrait && total) for (unsigned i = 0; i < o->n; ++i) {
        Masque autres = total / b->effectif[i];
        Masque a = b->oui[i] * autres, z = b->non[i] * autres;
        if (a > garanti && z > garanti) {
            garanti = a < z ? a : z;
            pivot = i + 1;
            oui = total - z;
            non = total - a;
        }
    }
    fprintf(s, "\ndef libelles%s : List String := [", nom);
    for (unsigned i = 0; i < o->n; ++i) {
        fprintf(s, "%s\"", i ? ", " : "");
        if (o->retrait) fprintf(s, "%u", o->positions[i] + 1);
        else ecrire_libelle(s, &o->ajouts[i].phrase);
        fputc('"', s);
    }
    fprintf(s, "]\ndef couverture%s : List Nat := [%" PRIu64 ",%u,%" PRIu64,
            nom, UINT64_C(1) << o->n, b->lignes, total);
    for (unsigned i = 0; i < b->n; ++i) fprintf(s, ",%u", b->stables[i]);
    fprintf(s, "]\ndef bilan%s : List (List Nat) := [[%u,%u,%" PRIu64 ",%u,%" PRIu64 ",%" PRIu64 "],[",
            nom, p->gain, p->cout, p->commun, pivot, oui, non);
    for (unsigned i = 0; i < b->n; ++i) fprintf(s, "%s%u", i ? "," : "", b->cibles[i] + 1);
    fputc(']', s);
    if (total) for (unsigned i = 0; i < p->nombre; ++i) {
        fprintf(s, ",[%" PRIu64, p->exemples[i]);
        reponses(s, c, b, p->exemples[i]);
    }
    fprintf(s, "]\ndef paliers%s : List (List Nat) := [", nom);
    unsigned atteint = 0;
    for (unsigned i = 1; i < p->cout; ++i) if (p->niveaux[i].gain > atteint) {
        Palier x = p->niveaux[i];
        fprintf(s, "%s[%u,%u,%" PRIu64, atteint ? "," : "", x.gain, i, x.masque);
        reponses(s, c, b, x.masque);
        atteint = x.gain;
    }
    fprintf(s, "]\ndef valide%s := verifierBilan programme deductions [", nom);
    if (!o->retrait) for (unsigned i = 0; i < o->n; ++i) {
        if (i) fputs(", ", s);
        ecrire_option(s, &o->ajouts[i]);
    }
    fputs("] [", s);
    if (o->retrait) for (unsigned i = 0; i < o->n; ++i)
        fprintf(s, "%s%u", i ? ", " : "", o->positions[i]);
    fprintf(s, "] %u [", c->univers.tours);
    for (unsigned i = 0; i < o->n; ++i) fprintf(s, "%s%u", i ? "," : "", c->origine[i]);
    fputs("] [", s);
    for (unsigned i = 0; i < c->univers.faits; ++i) fprintf(s, "%s%u", i ? "," : "", c->etiquette[i]);
    fprintf(s, "] libelles%s couverture%s bilan%s paliers%s\n", nom, nom, nom, nom);
}

int comparer_options(FILE *s, const Relations *r, Options *o)
{
    const char *nom = o->retrait ? "Corrections" : "Ajouts";
    Bilan b = {0};
    cibler(r, o->retrait, &b);
    if (b.n && o->retrait) observations(r, o);
    if (b.n >= (o->retrait ? 1u : 2u) && o->n) {
        Circuit *c = calloc(1, sizeof *c);
        if (!c) return 5;
        /* Écarter une opération du groupe trop large, puis recalculer.
           Un résultat ne concerne que le domaine annoncé. */
        while (!compiler_lots(c, r, o)) {
            free(c->memoire);
            o->limite = true;
            if (o->n <= 1) { o->n = 0; break; }
            unsigned k = c->exclure;
            /* Une clôture impossible même sans filtre ne dépend pas de
               l'ordre des retraits. Ne pas répéter le même travail. */
            if (o->retrait && !c->lots[0].n) { o->n = 0; break; }
            --o->n;
            for (unsigned j = k; j < o->n; ++j) {
                o->positions[j] = o->positions[j+1];
                o->ajouts[j] = o->ajouts[j+1];
            }
            memset(c, 0, sizeof *c);
        }
        if (o->n) {
            filtrer(c, r, o, &b);
            b.resultat = (Profil){.total = 1, .nombre = 1};
            for (unsigned i = 0; i < o->n; ++i) if (c->lots[i].n) {
                Profil p = {0};
                resoudre(c, o, &b, i, &p);
                combiner(&b.resultat, &p);
            }
            publier_bilan(s, o, &b, c, nom);
            free(c->memoire);
        }
        free(c);
        if (o->limite) fprintf(s, "-- Comparaison limitée %s\n", nom);
    } else o->n = 0;
    if (!o->n) fprintf(s, "\ndef valide%s := true\n", nom);
    return ferror(s) ? 5 : 0;
}

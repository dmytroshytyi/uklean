/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"
#include <stdlib.h>
#include <string.h>

/* Une arête est une observation binaire explicite. Pour apprendre la règle,
   exclure les questions, les conclusions déduites et les couples contestés. */
typedef struct {
    const char *x, *verbe, *y;
    bool inverse;
} Arete;

typedef struct {
    const char *verbe;
    bool inverse;
} Pas;

typedef struct {
    Pas a, b;
    const char *but;
    bool negatif;
    unsigned dernier, nombre;
} Schema;


static bool egal(const char *x, const char *y)
{
    return !strcmp(x, y);
}

static bool meme_pas(Pas a, Pas b)
{
    if (!a.verbe || !b.verbe) return a.verbe == b.verbe;
    return a.inverse == b.inverse && egal(a.verbe, b.verbe);
}

/* Visiter les observations de la conclusion dans l'ordre. Plusieurs chemins
   ou plusieurs mentions du même couple ne donnent qu'un exemple. */
static bool recenser(Schema *liste, unsigned *n, const Motif *but, unsigned indice,
                     Arete a, const Arete *b)
{
    Pas p = {a.verbe, a.inverse}, q = {0};
    if (b) q = (Pas){b->verbe, b->inverse};
    for (unsigned i = 0; i < *n; ++i) {
        Schema *s = &liste[i];
        if (s->negatif != but->negatif || !egal(s->but, but->mots[1]) ||
            !meme_pas(s->a, p) || !meme_pas(s->b, q)) continue;
        if (s->dernier != indice) {
            s->dernier = indice;
            ++s->nombre;
        }
        return true;
    }
    if (*n == SCHEMAS) return false;
    liste[(*n)++] = (Schema){p, q, but->mots[1], but->negatif, indice, 1};
    return true;
}

static bool enumerer(const Relations *r, Schema *liste, unsigned *n)
{
    Arete arcs[2 * ENONCES];
    unsigned nombre = 0;
    bool exemples[ENONCES] = {0};
    /* Le premier tour est exactement le dédoublonnage des faits du texte. */
    unsigned initiaux = 0;
    while (initiaux < r->faits && !r->phrases[r->etapes[initiaux].phrase].n) {
        unsigned i = initiaux++;
        Motif m = r->etapes[i].fait;
        if (m.n != 3 || egal(m.mots[0], m.mots[2])) continue;
        m.negatif = !m.negatif;
        if (indice_fait(r, &m) != FAITS) continue;
        exemples[i] = true;
        if (r->etapes[i].fait.negatif) continue;
        arcs[nombre++] = (Arete){m.mots[0], m.mots[1], m.mots[2], false};
        arcs[nombre++] = (Arete){m.mots[2], m.mots[1], m.mots[0], true};
    }
    for (unsigned i = 0; i < initiaux; ++i) {
        if (!exemples[i]) continue;
        const Motif *but = &r->etapes[i].fait;
        for (unsigned j = 0; j < nombre; ++j) {
            Arete a = arcs[j];
            if (!egal(a.x, but->mots[0])) continue;
            if (egal(a.y, but->mots[2])) {
                /* Le fait à expliquer ne peut être sa propre prémisse. */
                if (!a.inverse && egal(a.verbe, but->mots[1])) continue;
                if (!recenser(liste, n, but, i, a, NULL)) return false;
            } else for (unsigned k = 0; k < nombre; ++k)
                if (egal(a.y, arcs[k].x) && egal(arcs[k].y, but->mots[2]) &&
                    !recenser(liste, n, but, i, a, &arcs[k])) return false;
        }
    }
    return true;
}

static Motif pas(Pas p, const char *x, const char *y)
{
    return (Motif){.n = 3, .mots = {p.inverse ? y : x, p.verbe, p.inverse ? x : y}};
}

static PhraseRelation generaliser(const Schema *s)
{
    PhraseRelation p = {.n = s->b.verbe ? 2 : 1};
    p.conditions[0] = pas(s->a, "$x", p.n == 1 ? "$y" : "$z");
    if (p.n == 2) p.conditions[1] = pas(s->b, "$z", "$y");
    p.conclusion = (Motif){.n = 3, .mots = {"$x", s->but, "$y"}, .negatif = s->negatif};
    return p;
}

bool ouverte(const Relations *r, unsigned i)
{
    const Reponse *a = &r->reponses[i];
    if (a->oui != FAITS || a->non != FAITS) return false;
    const Motif *but = &r->phrases[a->question].conclusion;
    for (unsigned j = 0; j < but->n; ++j)
        if (*but->mots[j] == '$') return false;
    return true;
}

/* Rejeter aussi un conflit qui n'apparaît qu'après plusieurs déductions.
   Une contradiction déjà présente dans un autre domaine ne bloque rien. */
bool compatible(const Relations *base, const Relations *essai)
{
    for (unsigned i = 0; i < essai->faits; ++i) {
        Motif m = essai->etapes[i].fait;
        if (indice_fait(base, &m) != FAITS) continue;
        m.negatif = !m.negatif;
        if (indice_fait(essai, &m) != FAITS) return false;
    }
    return true;
}

static unsigned resoudre(const Relations *r, const Relations *essai, unsigned *question)
{
    for (unsigned i = 0; i < r->total; ++i) {
        if (!ouverte(r, i)) continue;
        *question = r->reponses[i].question;
        Motif m = r->phrases[*question].conclusion;
        unsigned fait = indice_fait(essai, &m);
        if (fait != FAITS) return fait;
        m.negatif = !m.negatif;
        fait = indice_fait(essai, &m);
        if (fait != FAITS) return fait;
    }
    return FAITS;
}

bool meme_motif(const Motif *a, const Motif *b)
{
    if (a->n != b->n || a->negatif != b->negatif) return false;
    for (unsigned i = 0; i < a->n; ++i)
        if (!egal(a->mots[i], b->mots[i])) return false;
    return true;
}

/* Éviter les doublons dus à la permutation des prémisses ou au renommage
   de variables. Les deux substitutions imposent une bijection. */
static bool memes_conditions(const PhraseRelation *a, const PhraseRelation *b,
                             unsigned k, unsigned pris, Liens *ab, Liens *ba)
{
    if (k == a->n) return true;
    const Motif *m = &a->conditions[k];
    unsigned n = ab->n, l = ba->n;
    for (unsigned i = 0; i < b->n; ++i) {
        const Motif *f = &b->conditions[i];
        if ((pris & (1u << i)) || m->negatif != f->negatif) continue;
        ab->n = n;
        ba->n = l;
        if (lier_mots(m, f, ab) && lier_mots(f, m, ba) &&
            memes_conditions(a, b, k + 1, pris | (1u << i), ab, ba)) return true;
    }
    return false;
}

static bool identique(const PhraseRelation *a, const PhraseRelation *b)
{
    if (a->n != b->n || a->conclusion.negatif != b->conclusion.negatif) return false;
    Liens ab = {0}, ba = {0};
    return lier_mots(&a->conclusion, &b->conclusion, &ab) &&
           lier_mots(&b->conclusion, &a->conclusion, &ba) &&
           memes_conditions(a, b, 0, 0, &ab, &ba);
}

void retenir_option(Exploration *e, const PropositionRelation *p)
{
    Options *o = &e->options;
    for (unsigned j = 0; j < o->n; ++j)
        if (identique(&o->ajouts[j].phrase, &p->phrase)) return;
    if (o->n == OPTIONS || e->base->n + o->n == ENONCES) o->limite = true;
    else o->ajouts[o->n++] = *p;
}

bool poursuivre(Exploration *e)
{
    if (e->erreur || e->limite) return false;
    if (!e->parcours || e->essais == SCHEMAS || !e->budget) {
        e->limite = true;
        return false;
    }
    --e->parcours;
    return true;
}

bool recalculer(Exploration *e, Relations *r)
{
    if (!poursuivre(e)) return false;
    ++e->essais;
    bool ok = saturer_relations(r, e->budget);
    e->budget -= r->essais;
    if (!ok) e->tronque = true;
    return ok;
}

/* Une règle qui ne suffit pas à elle seule peut compléter une autre règle.
   Aucun fait hypothétique ne devient un exemple pour l’induction. */
void essayer(Exploration *e, const PhraseRelation *p, Origine origine, unsigned indice, unsigned carte)
{
    const Relations *r = e->base;
    if (!poursuivre(e)) return;
    if (origine != LACUNE) {
        for (unsigned i = 0; i < e->candidats; ++i)
            if (identique(p, &e->reserve[i].phrase)) return;
    }
    for (unsigned i = 0; i < e->nombre; ++i)
        if (identique(p, &e->solutions[i].modele->phrases[r->n])) return;
    if (!e->essai) {
        e->essai = calloc(1, sizeof *e->essai);
        if (!e->essai) { e->erreur = 5; return; }
        memcpy(e->essai->phrases, r->phrases, r->n * sizeof *r->phrases);
        e->essai->n = r->n + 1;
    }
    Relations *essai = e->essai;
    essai->phrases[r->n] = *p;
    if (!recalculer(e, essai) || !compatible(r, essai)) return;
    SourceRelation source = {.origine = origine, .indice = indice, .carte = carte,
                             .tours = essai->tours};
    if (origine == TRANSFERT) {
        const PropositionRelation *modele = &e->reserve[indice];
        source.apprise = &modele->phrase;
        source.indice = modele->source.indice;
        source.tours = modele->source.tours;
    }
    if (origine != LACUNE) {
        if (e->candidats < RESERVE)
            e->reserve[e->candidats++] = (PropositionRelation){*p, source};
        else e->tronque = true;
    }
    unsigned question = 0, fait = resoudre(r, essai, &question);
    if (fait == FAITS) return;
    if (e->nombre == HYPOTHESES) { e->tronque = true; return; }
    e->solutions[e->nombre++] = (Solution){.modele = essai, .question = question,
        .fait = fait, .taille = 1, .sources = {source}};
    e->essai = NULL;
}

int proposer_relations(FILE *sortie, const Relations *r, unsigned *nombre)
{
    unsigned i = 0;
    while (i < r->total && !ouverte(r, i)) ++i;
    if (i == r->total || r->n == ENONCES) {
        if (i < r->total) fputs("-- Recherche de règles limitée\n", sortie);
        fputs("\ndef valideAjouts := true\n", sortie);
        return 0;
    }
    /* Les réserves de recherche ne doivent pas occuper la pile WebAssembly. */
    Schema *liste = calloc(SCHEMAS, sizeof *liste);
    Exploration *etat = calloc(1, sizeof *etat);
    if (!liste || !etat) { free(liste); free(etat); return 5; }
    unsigned n = 0;
    etat->base = r;
    etat->budget = 12000000;
    etat->parcours = 2000000;
    transferer_regles(etat, false);
    bool complet = enumerer(r, liste, &n);
    for (unsigned longueur = 1; complet && longueur <= 2; ++longueur) {
        for (unsigned j = 0; j < n && poursuivre(etat); ++j) {
            const Schema *s = &liste[j];
            if (s->nombre < 2 || (s->b.verbe ? 2u : 1u) != longueur) continue;
            PhraseRelation p = generaliser(s);
            essayer(etat, &p, INDUCTION, s->nombre, 0);
        }
    }
    /* Réserver une part du parcours aux sous-buts, même si les paires
       d'exemples épuisent la part consacrée à la généralisation. */
    unsigned reste = etat->parcours / 2;
    etat->parcours -= reste;
    generaliser_exemples(etat);
    if (!etat->parcours) { etat->tronque = true; etat->limite = false; }
    etat->parcours += reste;
    transferer_regles(etat, true);
    for (unsigned j = 0; j < etat->nombre; ++j) {
        const Solution *a = &etat->solutions[j];
        PropositionRelation p = {a->modele->phrases[r->n], a->sources[0]};
        retenir_option(etat, &p);
    }
    /* La liste des explications individuelles peut être pleine. Le graphe
       des sous-buts et la comparaison gardent leur propre part du budget. */
    if (etat->nombre == HYPOTHESES || etat->limite) {
        etat->tronque = true;
        etat->limite = false;
    }
    etat->parcours += 1000000;
    composer_relations(etat);
    if (etat->limite || etat->tronque || !complet) fputs("-- Recherche de règles limitée\n", sortie);
    for (i = 0; i < etat->nombre && !etat->erreur; ++i)
        etat->erreur = emettre_hypothese(sortie, &etat->solutions[i], i + 1);
    if (!etat->erreur) distinguer(sortie, etat);
    if (!etat->erreur) etat->erreur = comparer_options(sortie, r, &etat->options);
    *nombre = etat->nombre;
    free(etat->essai);
    for (i = 0; i < etat->nombre; ++i) free(etat->solutions[i].modele);
    int erreur = etat->erreur;
    free(liste);
    free(etat);
    return erreur;
}

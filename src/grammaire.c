/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "langue.h"
#include <string.h>

typedef enum { NOM, ACC, GEN, DAT } Cas;
typedef struct {
    const Phrase *p;
    const Morpho *dico;
    size_t langue, pos;
} Lecteur;

typedef struct {
    const char *forme, *lemme, *traits;
} Entree;

/* Le contexte choisit le cas. Un homonyme restant bloque la lecture. */
static const Entree noms[] = {
    [NOM] = {"число", "число", "noun:n:v_naz"},
    [ACC] = {"число", "число", "noun:n:v_zna"},
    [GEN] = {"числа", "число", "noun:n:v_rod"},
    [DAT] = {"числу", "число", "noun:n:v_dav"}
};

static const Entree lexique[] = {
    {"менше", "менший", "adj:n:v_naz"},
    {"більше", "більший", "adj:n:v_naz"},
    {"дорівнює", "дорівнювати", "verb:pres:s:3"},
    {"якщо", "якщо", "conj:subord"}, {"то", "то", "conj:subord"},
    {"і", "і", "conj:coord"}, {"за", "за", "prep"}, {"від", "від", "prep"},
    {"не", "не", "part"}, {"плюс", "плюс", "noninfl"}
};

static const char *courant(const Lecteur *l)
{
    return l->pos < l->p->n ? l->p->texte[l->pos] : "";
}

static bool unique(const Lecteur *l, const Entree *e)
{
    size_t n = morpho_count(l->dico, e->forme, e->lemme, e->traits);
    if (n != 1)
        fprintf(stderr, "VESUM, mot %zu, %zu analyses compatibles avec %s.\n",
                l->pos + 1, n, e->traits);
    return n == 1;
}

static bool mot(Lecteur *l, const char *attendu)
{
    if (strcmp(courant(l), attendu))
        return false;
    if (l->langue == UK && *attendu != ',' && *attendu != '.') {
        size_t i = 0;
        while (i < sizeof lexique / sizeof *lexique && strcmp(attendu, lexique[i].forme))
            ++i;
        if (i == sizeof lexique / sizeof *lexique || !unique(l, &lexique[i]))
            return false;
    }
    ++l->pos;
    return true;
}

/* La présence du nom rend le cas ukrainien observable. */
static bool atome(Lecteur *l, Cas cas, unsigned *valeur)
{
    if (l->langue == UK) {
        if (strcmp(courant(l), noms[cas].forme) || !unique(l, &noms[cas]))
            return false;
        ++l->pos;
    } else if (l->langue == FR) {
        const char *article = cas == DAT ? "au" : cas == GEN ? "du" : "le";
        if (!mot(l, article) || !mot(l, "nombre"))
            return false;
    } else if (!mot(l, "the") || !mot(l, "number")) {
        return false;
    }
    const char *s = courant(l);
    if (s[0] >= 'x' && s[0] <= 'z' && !s[1]) {
        *valeur = X + (unsigned)(s[0] - 'x');
    } else {
        if (!*s || strlen(s) > 4 || (s[0] == '0' && s[1]))
            return false;
        *valeur = 0;
        for (; *s; ++s) {
            if (*s < '0' || *s > '9')
                return false;
            *valeur = *valeur * 10 + (unsigned)(*s - '0');
        }
    }
    ++l->pos;
    return true;
}

static bool terme(Lecteur *l, Cas cas, Terme *t)
{
    if (!atome(l, cas, &t->a))
        return false;
    t->somme = mot(l, l->langue == UK ? "плюс" : "plus");
    return !t->somme || atome(l, l->langue == FR ? NOM : cas, &t->b);
}

static bool predicat_uk(Lecteur *l, Relation *r, Cas *cas)
{
    bool negation = mot(l, "не");
    if (mot(l, "дорівнює")) {
        *r = negation ? NE : EQ;
        *cas = DAT;
        return true;
    }
    if (mot(l, "менше"))
        *r = negation ? GE : LT;
    else if (mot(l, "більше"))
        *r = negation ? LE : GT;
    else
        return false;
    if (mot(l, "за"))
        *cas = ACC;
    else if (mot(l, "від"))
        *cas = GEN;
    else
        return false;
    return true;
}

static bool predicat_fr(Lecteur *l, Relation *r)
{
    if (!mot(l, "est"))
        return false;
    if (mot(l, "égal"))
        *r = EQ;
    else if (mot(l, "différent"))
        *r = NE;
    else {
        bool inf = mot(l, "inférieur");
        if (!inf && !mot(l, "supérieur"))
            return false;
        bool inclus = mot(l, "ou");
        if (inclus && !mot(l, "égal"))
            return false;
        *r = inf ? (inclus ? LE : LT) : (inclus ? GE : GT);
    }
    return true;
}

static bool predicat_en(Lecteur *l, Relation *r)
{
    if (!mot(l, "is"))
        return false;
    bool negation = mot(l, "not");
    if (mot(l, "equal")) {
        *r = negation ? NE : EQ;
        return mot(l, "to");
    }
    if (mot(l, "less"))
        *r = negation ? GE : LT;
    else if (mot(l, "greater"))
        *r = negation ? LE : GT;
    else
        return false;
    return mot(l, "than");
}

static bool fait(Lecteur *l, Fait *f)
{
    Cas cas = NOM;
    if (!terme(l, NOM, &f->gauche))
        return false;
    bool ok = l->langue == UK ? predicat_uk(l, &f->relation, &cas) :
              l->langue == FR ? predicat_fr(l, &f->relation) :
                                predicat_en(l, &f->relation);
    if (ok && l->langue == FR)
        cas = f->relation == NE ? GEN : DAT;
    return ok && terme(l, cas, &f->droite);
}

int analyser(const Phrase *phrase, size_t langue, const Morpho *dico, Regle *regle)
{
    static const char *const si[] = {"якщо", "si", "if"};
    static const char *const et[] = {"і", "et", "and"};
    static const char *const alors[] = {"то", "alors", "then"};
    static const char *const nom[] = {"UK", "FR", "EN"};
    if (langue >= LANGUES || (langue == UK && !vesum_valide(dico)))
        return 2;
    Lecteur l = {phrase, dico, langue, 0};
    *regle = (Regle){0};
    if (mot(&l, si[langue])) {
        do {
            if (regle->n == HYP || !fait(&l, &regle->si[regle->n]))
                goto erreur;
            ++regle->n;
        } while (mot(&l, et[langue]));
        if (!mot(&l, ",") || !mot(&l, alors[langue]))
            goto erreur;
    }
    if (fait(&l, &regle->alors) && mot(&l, ".") && l.pos == phrase->n)
        return 0;
erreur:
    fprintf(stderr, "%s, mot %zu. Forme, cas ou construction hors grammaire.\n",
            nom[langue], l.pos + 1);
    return 2;
}

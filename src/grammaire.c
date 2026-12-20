/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "langue.h"
#include <string.h>

typedef struct {
    const Phrase *p;
    size_t langue, pos;
} Lecteur;

static const char *courant(const Lecteur *l)
{
    return l->pos < l->p->n ? l->p->texte[l->pos] : "";
}

static bool mot(Lecteur *l, const char *attendu)
{
    if (strcmp(courant(l), attendu))
        return false;
    ++l->pos;
    return true;
}

static bool atome(Lecteur *l, const char *article, unsigned *valeur)
{
    if (l->langue == FR) {
        if (!mot(l, article) || !mot(l, "nombre"))
            return false;
    } else if (!mot(l, "the") || !mot(l, "number")) {
        return false;
    }
    if (!lire_valeur(courant(l), valeur))
        return false;
    ++l->pos;
    return true;
}

bool lire_valeur(const char *s, unsigned *valeur)
{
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
    return true;
}

static bool terme(Lecteur *l, const char *article, Terme *t)
{
    if (!atome(l, article, &t->a))
        return false;
    t->somme = mot(l, "plus");
    return !t->somme || atome(l, "le", &t->b);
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
    if (!terme(l, "le", &f->gauche))
        return false;
    bool ok = l->langue == FR ? predicat_fr(l, &f->relation) :
                                predicat_en(l, &f->relation);
    return ok && terme(l, f->relation == NE ? "du" : "au", &f->droite);
}

int traduire(const Phrase *phrase, size_t langue, Regle *regle)
{
    static const char *const si[] = {NULL, "si", "if"};
    static const char *const et[] = {NULL, "et", "and"};
    static const char *const alors[] = {NULL, "alors", "then"};
    static const char *const nom[] = {NULL, "FR", "EN"};
    if (langue != FR && langue != EN)
        return 2;
    Lecteur l = {phrase, langue, 0};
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

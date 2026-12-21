/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "logique.h"

static bool valide(Fait f)
{
    return f.gauche.a <= Z && f.gauche.b <= Z &&
           f.droite.a <= Z && f.droite.b <= Z && (unsigned)f.relation <= NE;
}

bool bien_formee(const Regle *r)
{
    if (r->n > HYP || !valide(r->alors))
        return false;
    for (size_t i = 0; i < r->n; ++i)
        if (!valide(r->si[i]))
            return false;
    return true;
}

/* Autoriser uniquement les transformations prévues par le contrat. */
static bool memes_termes(Terme a, Terme b)
{
    if (a.somme != b.somme)
        return false;
    if (!a.somme)
        return a.a == b.a;
    return (a.a == b.a && a.b == b.b) || (a.a == b.b && a.b == b.a);
}

static bool memes_faits(Fait a, Fait b)
{
    static const Relation inverse[] = { [LT]=GT, [GT]=LT, [EQ]=EQ,
                                         [LE]=GE, [GE]=LE, [NE]=NE };
    return (a.relation == b.relation && memes_termes(a.gauche, b.gauche)
            && memes_termes(a.droite, b.droite)) ||
           (a.relation == inverse[b.relation] && memes_termes(a.gauche, b.droite)
            && memes_termes(a.droite, b.gauche));
}

bool accord(const Regle *a, const Regle *b)
{
    if (!bien_formee(a) || !bien_formee(b))
        return false;
    if (a->n != b->n || !memes_faits(a->alors, b->alors))
        return false;
    for (size_t i = 0; i < a->n; ++i)
        if (!memes_faits(a->si[i], b->si[i]))
            return false;
    return true;
}

static unsigned valeur(unsigned a, Temoin t)
{
    switch (a) {
    case X: return t.xyz[0];
    case Y: return t.xyz[1];
    case Z: return t.xyz[2];
    default: return a;
    }
}

static unsigned evaluer(Terme terme, Temoin t)
{
    return valeur(terme.a, t) + (terme.somme ? valeur(terme.b, t) : 0);
}

bool satisfait_fait(Fait f, Temoin t)
{
    unsigned a = evaluer(f.gauche, t), b = evaluer(f.droite, t);
    switch (f.relation) {
    case LT: return a < b;
    case GT: return a > b;
    case LE: return a <= b;
    case GE: return a >= b;
    case EQ: return a == b;
    case NE: return a != b;
    }
    return false;
}

/* Essayer les petites valeurs et les voisins des constantes.
   Lean vérifie le témoin. Une recherche infructueuse reste indécise. */
bool chercher(const Regle *r, Temoin *t)
{
    if (!bien_formee(r))
        return false;
    unsigned essais[16 + HYP * 4 * 4];
    size_t n = 0;
    for (unsigned i = 0; i < 16; ++i)
        essais[n++] = i;
    for (size_t i = 0; i < r->n; ++i) {
        Fait f = r->si[i];
        unsigned a[] = {f.gauche.a, f.gauche.b, f.droite.a, f.droite.b};
        for (size_t j = 0; j < 4; ++j) {
            if (a[j] < 15 || a[j] >= X)
                continue;
            essais[n++] = a[j] - 1;
            essais[n++] = a[j];
            essais[n++] = a[j] + 1;
            essais[n++] = a[j] / 2;
        }
    }
    for (size_t i = 0; i < n; ++i)
        for (size_t j = 0; j < n; ++j)
            for (size_t k = 0; k < n; ++k) {
                Temoin essai = {{essais[i], essais[j], essais[k]}};
                size_t h = 0;
                while (h < r->n && satisfait_fait(r->si[h], essai))
                    ++h;
                if (h == r->n) {
                    *t = essai;
                    return true;
                }
            }
    return false;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_rat.h"

/* Deux produits de composantes signées de 64 bits, avec dénominateurs
   positifs, tiennent ensemble sur 128 bits. Réduire avant de borner. */
__extension__ typedef __int128 Large;

static Rat reduire(Large n, Large d)
{
    if (!d) return (Rat){0};
    if (d<0) { n=-n; d=-d; }
    Large a=n<0?-n:n, b=d;
    while (b) { Large r=a%b; a=b; b=r; }
    n/=a;
    d/=a;
    if (n<INT64_MIN || n>INT64_MAX || d>INT64_MAX) return (Rat){0};
    return (Rat){(int64_t)n,(int64_t)d};
}

Rat rat(int64_t n, int64_t d) { return reduire(n,d); }

Rat rat_lire(const char *texte, size_t taille)
{
    if (!texte || !taille || taille>64) return (Rat){0};
    bool negatif=texte[0]=='-', virgule=false;
    size_t debut=negatif || texte[0]=='+';
    if (debut==taille) return (Rat){0};
    Large n=0, d=1;
    for (size_t i=debut;i<taille;++i) {
        char c=texte[i];
        if ((c=='.' || c==',') && !virgule && i>debut && i+1<taille) {
            virgule=true;
            continue;
        }
        if (c<'0' || c>'9' || n>=((Large)1<<123)) return (Rat){0};
        n=n*10+c-'0';
        if (virgule) {
            if (d>=((Large)1<<123)) return (Rat){0};
            d*=10;
        }
    }
    return reduire(negatif?-n:n,d);
}

Rat rat_add(Rat a, Rat b)
{
    if (a.d<=0 || b.d<=0) return (Rat){0};
    return reduire((Large)a.n*b.d+(Large)b.n*a.d,(Large)a.d*b.d);
}

Rat rat_sub(Rat a, Rat b)
{
    if (a.d<=0 || b.d<=0) return (Rat){0};
    return reduire((Large)a.n*b.d-(Large)b.n*a.d,(Large)a.d*b.d);
}

Rat rat_mul(Rat a, Rat b)
{
    if (a.d<=0 || b.d<=0) return (Rat){0};
    return reduire((Large)a.n*b.n,(Large)a.d*b.d);
}

Rat rat_div(Rat a, Rat b)
{
    if (a.d<=0 || b.d<=0) return (Rat){0};
    return reduire((Large)a.n*b.d,(Large)a.d*b.n);
}

bool rat_egal(Rat a, Rat b)
{
    return a.d>0 && b.d>0 && (Large)a.n*b.d==(Large)b.n*a.d;
}

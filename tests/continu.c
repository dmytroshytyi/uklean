/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "optimisation_continue.h"
#include <assert.h>
#include <stdio.h>

/* Exemple sans formule intégrée au langage. Sur [0,1], la racine de
   |x - c| a pour module de continuité la racine du rayon. Elle n'est
   pas lipschitzienne au minimum. Les deux appels utilisent la dichotomie. */
static bool racine(Rat t, Rat precision, Intervalle *r)
{
    Rat a=rat(0,1),b=rat(1,1);
    for (unsigned j=0;j<30;++j) {
        Rat ecart=rat_sub(rat_sub(b,a),precision);
        if (!ecart.d) return false;
        if (ecart.n<=0) { *r=(Intervalle){a,b}; return true; }
        Rat m=rat_div(rat_add(a,b),rat(2,1));
        Rat d=rat_sub(rat_mul(m,m),t);
        if (!d.d) return false;
        if (d.n>0) b=m;
        else a=m;
    }
    return false;
}

static bool valeur(void *ctx, const Rat *x, unsigned n, Rat precision, Intervalle *y)
{
    assert(n==1);
    Rat d=rat_sub(*x,*(Rat *)ctx);
    if (!d.d) return false;
    return racine(d.n<0?rat_sub(rat(0,1),d):d,precision,y);
}

static bool variation(void *ctx, Rat rayon, Rat precision, Rat *w)
{
    (void)ctx;
    Intervalle r;
    if (!racine(rayon,precision,&r)) return false;
    *w=r.haut;
    return true;
}

static bool identite(void *ctx, const Intervalle *b, unsigned n, Rat precision, Intervalle *y)
{
    (void)precision;
    (void)n;
    *y=*b;
    if (ctx) y->haut.d=0;
    return true;
}

int main(void)
{
    Intervalle b={rat(0,1),rat(1,1)};
    Optimum r={0};
    Rat eps=rat(1,1000),c=rat(1,3);
    assert(uklean_optimiser_module(&b,1,false,eps,4096,valeur,variation,&c,&r)==CONTINU_OK);
    assert(r.optimum.bas.n<=0 && r.optimum.haut.n>=0 && r.feuilles>1);
    assert(rat_sub(rat_sub(r.optimum.haut,r.optimum.bas),eps).n<=0);
    Rat d=rat_sub(r.position[0],c);
    Rat erreur=d.n<0?rat_sub(rat(0,1),d):d;
    Rat reste=rat_sub(erreur,rat_mul(eps,eps));
    assert(reste.d && reste.n<=0);
    r.feuilles=37;
    assert(uklean_optimiser_module(&b,1,false,eps,2,valeur,variation,&c,&r)==CONTINU_LIMITE);
    assert(r.feuilles==37);
    assert(uklean_optimiser(&b,1,true,eps,1,identite,NULL,&r)==CONTINU_OK);
    assert(rat_egal(r.optimum.bas,b.haut) && rat_egal(r.optimum.haut,b.haut));
    assert(uklean_optimiser(&b,1,false,eps,1,identite,&c,&r)==CONTINU_INVALIDE);
    assert(uklean_optimiser(&b,1,false,rat(0,1),1,identite,NULL,&r)==CONTINU_INVALIDE);
    assert(uklean_optimiser(&b,9,true,eps,1,identite,NULL,&r)==CONTINU_INVALIDE);
    assert(uklean_optimiser(&b,1,true,eps,1,NULL,NULL,&r)==CONTINU_INVALIDE);
    puts("Optimisation par enveloppe et par module de continuité vérifiée.");
    return 0;
}

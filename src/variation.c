/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "apprentissage.h"
#include <stdlib.h>

EtatContinu preparer_probleme(const char *texte, size_t n, ProblemeContinu *pb)
{
    if (!texte || !ir_tokeniser(&pb->mots,texte,n) ||
        !lire_pareto(&pb->mots,&pb->p) || !pb->p.continu) return CONTINU_INVALIDE;
    for (unsigned j=0;j<pb->p.na;++j)
        pb->domaine[j]=(Intervalle){pb->p.axes[j].origine,pb->p.bornes[j]};
    return CONTINU_OK;
}

bool images_programme(const ProgrammePareto *p, const Intervalle *boite, Intervalle *v)
{
    for (unsigned i=1;i<=p->n;++i) {
        v[i]=intervalle_instruction(boite,v,p->calculs[i]);
        if (!v[i].bas.d || !v[i].haut.d) return false;
    }
    return true;
}

static Rat absolu(Rat x)
{
    return x.n<0?rat_sub(rat(0,1),x):x;
}

static Rat maximum(Rat a, Rat b)
{
    if (!a.d || !b.d) return (Rat){0};
    return comparer_rat(a,b)<0?b:a;
}

static Rat amplitude(Intervalle v)
{
    return maximum(absolu(v.bas),absolu(v.haut));
}

/* Si |u| ≤ A et |v| ≤ B, alors Lip(uv) ≤ A Lip(v) + B Lip(u).
   La règle de l'inverse exige une séparation stricte de zéro.
   Aucun ajustement aux seuls échantillons ne sert de garantie. */
static Rat majorer(CalculPareto e, const Intervalle *v, const Rat *l)
{
    if (e.op=='x') return rat(1,1);
    if (e.op=='#') return rat(0,1);
    Rat a=l[e.a];
    if (e.op=='a' || e.op=='~') return a;
    if (e.op=='^') {
        if (!e.b) return rat(0,1);
        Rat m=amplitude(v[e.a]),r=rat_mul(a,rat(e.b,1));
        for (unsigned j=1;j<e.b;++j) r=rat_mul(r,m);
        return r;
    }
    Rat b=l[e.b];
    switch (e.op) {
        case '-': if (e.a==e.b) return rat(0,1);
                  return rat_add(a,b);
        case '+': return rat_add(a,b);
        case 'm': case 'M': return maximum(a,b);
        case '*': return rat_add(rat_mul(a,amplitude(v[e.b])),rat_mul(b,amplitude(v[e.a])));
        case '/': {
            Intervalle d=v[e.b];
            if (d.bas.n<=0 && d.haut.n>=0) return (Rat){0};
            Rat m=d.bas.n>0?d.bas:absolu(d.haut);
            return rat_add(rat_div(a,m),rat_div(rat_mul(b,amplitude(v[e.a])),rat_mul(m,m)));
        }
        default: return (Rat){0};
    }
}

bool variation_automatique(const ProblemeContinu *pb, VariationAutomatique *out)
{
    const ProgrammePareto *p=&pb->p;
    Intervalle v[IR_MOTS+1]={0};
    Rat l[IR_MOTS+1]={0};
    if (!images_programme(p,pb->domaine,v)) return false;
    for (unsigned i=1;i<=p->n;++i) {
        l[i]=majorer(p->calculs[i],v,l);
        if (!l[i].d || l[i].n<0) return false;
    }
    unsigned cible=p->cibles[0];
    *out=(VariationAutomatique){v[cible],l[cible],p->na};
    return true;
}

EtatContinu uklean_variation_expression(const char *texte, size_t taille,
                                         VariationAutomatique *resultat)
{
    if (!resultat) return CONTINU_INVALIDE;
    ProblemeContinu *pb=calloc(1,sizeof *pb);
    if (!pb) return CONTINU_MEMOIRE;
    EtatContinu e=preparer_probleme(texte,taille,pb);
    if (e==CONTINU_OK && !variation_automatique(pb,resultat)) e=CONTINU_INDEFINI;
    free(pb);
    return e;
}

static bool evaluer(void *contexte, const Intervalle *boite, unsigned n,
                    Rat precision, Intervalle *image)
{
    (void)precision;
    const ProgrammePareto *p=contexte;
    Intervalle v[IR_MOTS+1]={0};
    if (n!=p->na || !images_programme(p,boite,v)) return false;
    *image=v[p->cibles[0]];
    return true;
}

EtatContinu uklean_optimiser_expression(const char *texte, size_t taille,
                                        unsigned budget, Optimum *resultat)
{
    if (!resultat) return CONTINU_INVALIDE;
    ProblemeContinu *pb=calloc(1,sizeof *pb);
    if (!pb) return CONTINU_MEMOIRE;
    EtatContinu e=preparer_probleme(texte,taille,pb);
    if (e==CONTINU_OK) {
        Strategie s={0};
        unsigned essais=0;
        if (!budget || budget>CONTINU_FEUILLES) e=CONTINU_INVALIDE;
        else if (!chercher_strategie(pb,&s,false,resultat,&essais))
            e=uklean_optimiser(pb->domaine,pb->p.na,pb->p.sens[0]=='+',
                               pb->p.tolerance,budget,evaluer,&pb->p,resultat);
    }
    free(pb);
    return e;
}

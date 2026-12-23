/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_continu.h"
#include <stdlib.h>

static Rat petit(Rat x, Rat y) { return comparer_rat(x,y)<0?x:y; }
static Rat grand(Rat x, Rat y) { return comparer_rat(x,y)>0?x:y; }
static Rat negatif(Rat x) { return rat_sub(rat(0,1),x); }
static Intervalle fixe(Rat x) { return (Intervalle){x,x}; }

static Intervalle produit(Intervalle a, Intervalle b)
{
    Rat x=rat_mul(a.bas,b.bas),y=rat_mul(a.haut,b.bas);
    Rat z=rat_mul(a.bas,b.haut),w=rat_mul(a.haut,b.haut);
    if (!x.d || !y.d || !z.d || !w.d) return (Intervalle){0};
    return (Intervalle){petit(petit(x,y),petit(z,w)),grand(grand(x,y),grand(z,w))};
}

static Intervalle module(Intervalle a)
{
    Rat x=negatif(a.haut),y=negatif(a.bas);
    if (!x.d || !y.d) return (Intervalle){0};
    return (Intervalle){grand(rat(0,1),grand(a.bas,x)),grand(a.haut,y)};
}

Intervalle intervalle_instruction(const Intervalle *axes, const Intervalle *v, CalculPareto e)
{
    if (e.op=='x') return axes[e.a];
    if (e.op=='#') return fixe(e.k);
    Intervalle a=v[e.a];
    if (e.op=='-' && e.a==e.b) return fixe(rat(0,1));
    if (e.op=='*' && e.a==e.b) { e.op='^'; e.b=2; }
    if (e.op=='^') {
        Intervalle z=fixe(rat(1,1));
        if (e.b%2==0) a=module(a);
        for (unsigned j=0;j<e.b && z.bas.d;++j) z=produit(z,a);
        return z;
    }
    Intervalle b=v[e.b];
    switch (e.op) {
        case '+': return (Intervalle){rat_add(a.bas,b.bas),rat_add(a.haut,b.haut)};
        case '-': return (Intervalle){rat_sub(a.bas,b.haut),rat_sub(a.haut,b.bas)};
        case '~': return (Intervalle){negatif(a.haut),negatif(a.bas)};
        case 'a': return module(a);
        case 'm': return (Intervalle){petit(a.bas,b.bas),petit(a.haut,b.haut)};
        case 'M': return (Intervalle){grand(a.bas,b.bas),grand(a.haut,b.haut)};
        case '*': return produit(a,b);
        case '/':
            if (b.bas.n>0 || b.haut.n<0) {
                Intervalle inv={rat_div(rat(1,1),b.haut),rat_div(rat(1,1),b.bas)};
                return produit(a,inv);
            }
            break;
    }
    return (Intervalle){0};
}

typedef struct { const ProgrammePareto *p; } Lecture;

static bool evaluer(void *contexte, const Intervalle *axes, unsigned n,
                    Rat precision, Intervalle *image)
{
    (void)precision;
    const ProgrammePareto *p=((Lecture *)contexte)->p;
    if (n!=p->na) return false;
    Intervalle v[IR_MOTS+1]={0};
    for (unsigned i=1;i<=p->n;++i) {
        v[i]=intervalle_instruction(axes,v,p->calculs[i]);
        if (!v[i].bas.d || !v[i].haut.d) return false;
    }
    *image=v[p->cibles[0]];
    return true;
}

int subdiviser_avec_preuve(FILE *f, const ProgrammePareto *p, const CertificatVariation *v)
{
    /* Borner aussi le travail du noyau qui rejoue chaque feuille. */
    unsigned budget=4096/p->n;
    if (budget>256) budget=256;
    Coupe *plan=calloc(2*budget-1,sizeof *plan);
    if (!plan) return 5;
    Intervalle domaine[P_AXES];
    for (unsigned i=0;i<p->na;++i) domaine[i]=(Intervalle){p->axes[i].origine,p->bornes[i]};
    Lecture lecture={p};
    Optimum r;
    EtatContinu e=subdiviser(domaine,p->na,p->sens[0]=='+',p->tolerance,budget,evaluer,&lecture,&r,plan);
    int code;
    if (e==CONTINU_OK) code=prouver_optimum(f,p,&r,plan,v);
    else {
        if (e==CONTINU_INDEFINI)
            fputs("Continu. Division par zéro ou capacité arithmétique dépassée. Aucun certificat.\n",stderr);
        else fputs("Continu. Encadrement non établi. Vérifier le domaine ou augmenter la tolérance.\n",stderr);
        code=e==CONTINU_MEMOIRE?5:3;
    }
    free(plan);
    return code;
}

int optimiser_continu(FILE *f, const ProgrammePareto *p)
{
    return subdiviser_avec_preuve(f,p,NULL);
}

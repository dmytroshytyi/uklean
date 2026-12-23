/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_continu.h"
#include <stdlib.h>
#include <string.h>

/* Deux produits de composantes signées sur 64 bits tiennent sur 128 bits. */
int comparer_rat(Rat a, Rat b)
{
    __extension__ typedef __int128 Large;
    Large x=(Large)a.n*b.d,y=(Large)b.n*a.d;
    return (x>y)-(x<y);
}

typedef struct {
    Intervalle axes[CONTINU_AXES];
    Intervalle image;
    unsigned profondeur;
    bool ouverte, bornee;
} Cellule;

typedef struct {
    unsigned n;
    bool maximum;
    Rat precision;
    Enveloppe enveloppe;
    void *contexte;
    Optimum meilleur;
} Recherche;

static bool valide(Intervalle v)
{
    return v.bas.d>0 && v.haut.d>0 && comparer_rat(v.bas,v.haut)<=0;
}

static Rat milieu(Intervalle v)
{
    return rat_div(rat_add(v.bas,v.haut),rat(2,1));
}

static Rat perspective(const Recherche *r, Intervalle v)
{
    return r->maximum?v.haut:v.bas;
}

static Rat garantie(const Recherche *r, Intervalle v)
{
    return r->maximum?v.bas:v.haut;
}

static bool mieux(const Recherche *r, Rat a, Rat b)
{
    int c=comparer_rat(a,b);
    return r->maximum?c>0:c<0;
}

/* Essayer les deux extrémités et le centre. La décision repose toujours
   sur l'encadrement de la boîte entière, jamais sur ces seuls essais. */
static EtatContinu examiner(Recherche *r, Cellule *c)
{
    c->ouverte=true;
    c->bornee=r->enveloppe(r->contexte,c->axes,r->n,r->precision,&c->image);
    if (c->bornee && !valide(c->image)) return CONTINU_INVALIDE;
    for (unsigned k=0;k<3;++k) {
        Intervalle x[CONTINU_AXES],y={0};
        for (unsigned j=0;j<r->n;++j) {
            Intervalle a=c->axes[j];
            Rat v=k==0?a.bas:k==1?a.haut:milieu(a);
            if (v.d<=0) return CONTINU_LIMITE;
            x[j]=(Intervalle){v,v};
        }
        if (!r->enveloppe(r->contexte,x,r->n,r->precision,&y)) return CONTINU_INDEFINI;
        if (!valide(y) || (c->bornee && (comparer_rat(y.bas,c->image.haut)>0 ||
                                         comparer_rat(y.haut,c->image.bas)<0))) return CONTINU_INVALIDE;
        if (!r->meilleur.valeur.bas.d || mieux(r,garantie(r,y),garantie(r,r->meilleur.valeur))) {
            r->meilleur.valeur=y;
            for (unsigned j=0;j<r->n;++j) r->meilleur.position[j]=x[j].bas;
        }
    }
    return CONTINU_OK;
}

/* Choisir d'abord une boîte sans borne, puis la plus prometteuse.
   Les autres restent dans la partition qui sert de certificat. */
static unsigned prochaine(const Recherche *r, const Cellule *v, unsigned taille)
{
    unsigned choix=taille;
    for (unsigned i=0;i<taille;++i) {
        if (!v[i].ouverte) continue;
        if (!v[i].bornee) return i;
        if (choix==taille || mieux(r,perspective(r,v[i].image),perspective(r,v[choix].image)))
            choix=i;
    }
    return choix;
}

static EtatContinu explorer(Recherche *r, Cellule *v, unsigned budget, Rat tolerance, Coupe *plan)
{
    EtatContinu etat=examiner(r,v);
    unsigned taille=1;
    while (etat==CONTINU_OK) {
        unsigned i=prochaine(r,v,taille);
        Cellule *c=v+i;
        if (c->bornee) {
            Rat possible=perspective(r,c->image), acquis=garantie(r,r->meilleur.valeur);
            Intervalle opt=r->maximum?(Intervalle){acquis,possible}:(Intervalle){possible,acquis};
            if (!valide(opt)) return CONTINU_INVALIDE;
            Rat ecart=rat_sub(opt.haut,opt.bas);
            if (!ecart.d) return CONTINU_LIMITE;
            if (comparer_rat(ecart,tolerance)<=0) {
                r->meilleur.optimum=opt;
                r->meilleur.feuilles=(taille+1)/2;
                return CONTINU_OK;
            }
        }
        if (taille>=2*budget-1 || c->profondeur>=60) return CONTINU_LIMITE;
        unsigned axe=0;
        Rat largeur=rat(0,1);
        for (unsigned j=0;j<r->n;++j) {
            Rat d=rat_sub(c->axes[j].haut,c->axes[j].bas);
            if (!d.d) return CONTINU_LIMITE;
            if (comparer_rat(d,largeur)>0) { axe=j; largeur=d; }
        }
        Rat m=milieu(c->axes[axe]);
        if (!largeur.n || !m.d) return CONTINU_LIMITE;
        if (plan) plan[i]=(Coupe){axe,taille};
        c->ouverte=false;
        for (unsigned j=0;j<2;++j) {
            Cellule *fils=&v[taille++];
            memcpy(fils->axes,c->axes,r->n*sizeof *fils->axes);
            fils->profondeur=c->profondeur+1;
            if (j==0) fils->axes[axe].haut=m;
            else fils->axes[axe].bas=m;
            etat=examiner(r,fils);
            if (etat!=CONTINU_OK) break;
        }
    }
    return etat;
}

EtatContinu subdiviser(const Intervalle *domaine, unsigned n, bool maximum,
                       Rat tolerance, unsigned budget, Enveloppe enveloppe,
                       void *contexte, Optimum *resultat, Coupe *plan)
{
    if (!resultat || !domaine || !enveloppe || !n || n>CONTINU_AXES ||
        tolerance.d<=0 || tolerance.n<=0 || !budget || budget>CONTINU_FEUILLES)
        return CONTINU_INVALIDE;
    for (unsigned j=0;j<n;++j) if (!valide(domaine[j])) return CONTINU_INVALIDE;
    Recherche r={.n=n,.maximum=maximum,.precision=rat_div(tolerance,rat(4,1)),
                 .enveloppe=enveloppe,.contexte=contexte};
    if (!r.precision.d) return CONTINU_LIMITE;
    Cellule *v=calloc(2*budget-1,sizeof *v);
    if (!v) return CONTINU_MEMOIRE;
    memcpy(v->axes,domaine,n*sizeof *domaine);
    EtatContinu e=explorer(&r,v,budget,tolerance,plan);
    if (e==CONTINU_OK) *resultat=r.meilleur;
    free(v);
    return e;
}

EtatContinu uklean_optimiser(const Intervalle *domaine, unsigned n, bool maximum,
                            Rat tolerance, unsigned budget, Enveloppe enveloppe,
                            void *contexte, Optimum *resultat)
{
    return subdiviser(domaine,n,maximum,tolerance,budget,enveloppe,contexte,resultat,NULL);
}

typedef struct {
    ValeurContinue valeur;
    VariationContinue variation;
    void *contexte;
} Module;

/* Toute la boîte est à distance au plus rayon de son centre pour la
   norme infinie. Une erreur de point et une variation sont additionnées. */
static bool par_module(void *contexte, const Intervalle *boite, unsigned n,
                       Rat precision, Intervalle *image)
{
    Module *m=contexte;
    Rat centre[CONTINU_AXES],rayon=rat(0,1);
    for (unsigned j=0;j<n;++j) {
        centre[j]=milieu(boite[j]);
        Rat d=rat_sub(boite[j].haut,centre[j]);
        if (!d.d) return false;
        if (comparer_rat(d,rayon)>0) rayon=d;
    }
    Intervalle y={0};
    if (!m->valeur(m->contexte,centre,n,precision,&y) || !valide(y)) return false;
    Rat largeur=rat_sub(y.haut,y.bas);
    if (!largeur.d || comparer_rat(largeur,precision)>0) return false;
    Rat w=rat(0,1);
    if (rayon.n && (!m->variation(m->contexte,rayon,precision,&w) || w.d<=0 || w.n<0)) return false;
    *image=(Intervalle){rat_sub(y.bas,w),rat_add(y.haut,w)};
    return valide(*image);
}

EtatContinu uklean_optimiser_module(const Intervalle *domaine, unsigned n, bool maximum,
                                   Rat tolerance, unsigned budget, ValeurContinue valeur,
                                   VariationContinue variation, void *contexte, Optimum *resultat)
{
    if (!valeur || !variation) return CONTINU_INVALIDE;
    Module m={valeur,variation,contexte};
    return uklean_optimiser(domaine,n,maximum,tolerance,budget,par_module,&m,resultat);
}

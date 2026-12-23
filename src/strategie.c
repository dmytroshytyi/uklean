/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "apprentissage.h"
#include <string.h>

/* Ces interpolations ne sont que des propositions. Il faut atteindre
   exactement la borne de la boîte initiale, puis vérifier le certificat. */
typedef struct {
    const ProblemeContinu *pb;
    Intervalle boite[P_AXES];
    Rat cible;
    unsigned essais;
    Strategie *methode;
    Optimum *solution;
    bool rejouer;
} Recherche;

enum { LIMITE_ESSAIS=4096, LIMITE_VALEURS=2*IR_MOTS+3 };
typedef struct {
    Intervalle points[3][IR_MOTS+1];
    Rat a,b,m;
} Echantillons;

static Rat milieu(Intervalle v)
{
    return rat_div(rat_add(v.bas,v.haut),rat(2,1));
}

static bool echantillonner(const Recherche *r, unsigned axe, Echantillons *e)
{
    const ProgrammePareto *p=&r->pb->p;
    Intervalle boite[P_AXES];
    for (unsigned j=0;j<p->na;++j) {
        Rat m=milieu(r->boite[j]);
        if (!m.d) return false;
        boite[j]=(Intervalle){m,m};
    }
    e->a=r->boite[axe].bas;
    e->b=r->boite[axe].haut;
    e->m=boite[axe].bas;
    for (unsigned i=0;i<3;++i) {
        Rat x=i==0?e->a:i==1?e->m:e->b;
        boite[axe]=(Intervalle){x,x};
        if (!images_programme(p,boite,e->points[i])) return false;
    }
    return true;
}

static Rat proposer(const Echantillons *e, char op, unsigned i)
{
    if (op=='B') return e->a;
    if (op=='H') return e->b;
    if (op=='M') return e->m;
    Rat a=e->points[0][i].bas,m=e->points[1][i].bas,b=e->points[2][i].bas;
    if (op=='Z') {
        /* Intersection avec zéro de la sécante du sous-terme. */
        return rat_sub(e->a,rat_mul(rat_sub(e->b,e->a),rat_div(a,rat_sub(b,a))));
    }
    if (op=='V') {
        /* Sommet de la parabole passant par les trois observations. */
        Rat d=rat_add(rat_sub(a,m),rat_sub(b,m));
        Rat u=rat_div(rat_sub(a,b),rat_mul(rat(2,1),d));
        return rat_add(e->m,rat_mul(rat_sub(e->m,e->a),u));
    }
    return (Rat){0};
}

static bool explorer(Recherche *r, unsigned profondeur, unsigned lies);

static bool essayer(Recherche *r, unsigned profondeur, unsigned lies, EtapeRecherche action,
                    Rat valeur)
{
    unsigned j=action.axe;
    Intervalle avant=r->boite[j];
    if (!valeur.d || comparer_rat(valeur,avant.bas)<0 ||
        comparer_rat(valeur,avant.haut)>0) return false;
    ++r->essais;
    r->boite[j]=(Intervalle){valeur,valeur};
    r->methode->etapes[profondeur]=action;
    bool ok=explorer(r,profondeur+1,lies|(1u<<j));
    r->boite[j]=avant;
    return ok;
}

static bool explorer(Recherche *r, unsigned profondeur, unsigned lies)
{
    const ProgrammePareto *p=&r->pb->p;
    Intervalle v[IR_MOTS+1]={0};
    if (!images_programme(p,r->boite,v)) return false;
    Intervalle f=v[p->cibles[0]];
    if (comparer_rat(f.bas,r->cible)>0 || comparer_rat(f.haut,r->cible)<0) return false;
    if (profondeur==p->na) {
        if (!rat_egal(f.bas,r->cible) || !rat_egal(f.haut,r->cible)) return false;
        *r->solution=(Optimum){.valeur=f,.optimum=f,.feuilles=1};
        for (unsigned j=0;j<p->na;++j) r->solution->position[j]=r->boite[j].bas;
        r->methode->n=profondeur;
        return true;
    }
    Echantillons e={0};
    if (r->rejouer) {
        EtapeRecherche a=r->methode->etapes[profondeur];
        if (a.axe>=p->na || (lies&(1u<<a.axe)) || a.noeud>p->n ||
            !a.op || !strchr("ZVBHM",a.op) || (!!a.noeud!=(a.op=='Z' || a.op=='V')) ||
            !echantillonner(r,a.axe,&e)) return false;
        return essayer(r,profondeur,lies,a,proposer(&e,a.op,a.noeud));
    }
    for (unsigned j=0;j<p->na;++j) {
        if ((lies&(1u<<j)) || !echantillonner(r,j,&e)) continue;
        Rat vus[LIMITE_VALEURS];
        unsigned n=0;
        for (const char *op="ZVBHM";*op;++op) {
            unsigned debut=(*op=='Z' || *op=='V')?p->n:0;
            for (unsigned k=0;k<(debut?debut:1);++k) {
                if (r->essais>=LIMITE_ESSAIS) return false;
                unsigned i=debut-k;
                Rat x=proposer(&e,*op,i);
                if (!x.d) continue;
                unsigned id=0;
                while (id<n && !rat_egal(vus[id],x)) ++id;
                if (id<n) continue;
                vus[n++]=x;
                if (essayer(r,profondeur,lies,(EtapeRecherche){*op,j,i},x)) return true;
            }
        }
    }
    return false;
}

bool chercher_strategie(const ProblemeContinu *pb, Strategie *methode, bool rejouer,
                        Optimum *solution, unsigned *essais)
{
    const ProgrammePareto *p=&pb->p;
    if (rejouer && methode->n!=p->na) return false;
    Intervalle v[IR_MOTS+1]={0};
    if (!images_programme(p,pb->domaine,v)) return false;
    Intervalle f=v[p->cibles[0]];
    Recherche r={.pb=pb,.cible=p->sens[0]=='+'?f.haut:f.bas,.rejouer=rejouer,
                 .methode=methode,.solution=solution};
    memcpy(r.boite,pb->domaine,p->na*sizeof *r.boite);
    bool trouve=explorer(&r,0,0);
    *essais+=r.essais;
    return trouve;
}

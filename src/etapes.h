/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_ETAPES_H
#define UKLEAN_ETAPES_H
#include "releve.h"
#include "numeraux.h"
#include <string.h>

static inline RefIR retirer(const Releve *r, RefIR tout, RefIR part)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',part) || !ir_controle(g,part,'L',tout)) return 0;
    RefIR reste=ir_calcul(g,tout,'-',part);
    return ir_controle(g,ir_calcul(g,reste,'+',part),'=',tout)?reste:0;
}

static inline RefIR nombre(const Releve *r, unsigned k)
{
    return ir_constante(&r->c->t.graphe,rat(k,1));
}

static inline RefIR partager(const Releve *r, RefIR total, RefIR diviseur)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',diviseur)) return 0;
    RefIR q=ir_calcul(g,total,'/',diviseur);
    return ir_controle(g,ir_calcul(g,q,'*',diviseur),'=',total)?q:0;
}

static inline RefIR entier(const Releve *r, RefIR a)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!a || g->erreur || g->noeuds[a].q.valeur.d!=1) return 0;
    return ir_controle(g,r->zero,'L',a)?a:0;
}

static inline bool cible(const Releve *r, const char *formes)
{
    return ir_est(mot_recit(r->c,r->question+1),formes);
}

/* Lire un unique effectif en lettres immédiatement avant son unité. */
static inline unsigned effectif_avant(const Releve *r, unsigned debut, unsigned fin, const char *unites)
{
    unsigned v=0;
    for (unsigned j=debut;j+1<fin;++j) {
        if (!ir_est(mot_recit(r->c,j+1),unites)) continue;
        const char *mot=mot_recit(r->c,j);
        unsigned k=cardinal(mot);
        if (!k && !strpbrk(mot,"0123456789")) lire_numeral(&mot,1,&k);
        if (k && v) return 0;
        if (k) v=k;
    }
    return v;
}

static inline unsigned multiple(const Releve *r, unsigned debut, unsigned fin, const char *sens)
{
    unsigned v=0;
    for (unsigned i=debut;i+1<fin;++i) {
        unsigned k=coefficient_recit(mot_recit(r->c,i));
        if (!k || !ir_est(mot_recit(r->c,i+1),sens)) continue;
        if (v) return 0;
        v=k;
    }
    return v;
}

RefIR minute_du_jour(const Releve *r, unsigned i);
RefIR ventiler_budget(const Releve *r);
RefIR arrondir_entier(const Releve *r, RefIR valeur);
RefIR agenda(const Releve *r);
RefIR tarifs_etapes(const Releve *r);
RefIR ecart_absolu(const Releve *r, RefIR a, RefIR b);
RefIR lier_coefficients(const Releve *r);
RefIR comparer_soldes(const Releve *r);
const char *relire_portee(const Releve *r, RefIR *a, RefIR *b, Convention *profil);
#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_parts.h"

bool ir_partager(RegistreIR *r, PartageIR *p, RefIR fraction, bool sur_reste)
{
    if (!p->initial || !fraction || p->initial>r->n || fraction>r->n ||
        p->reste>r->n || p->retires>r->n) { r->erreur=true; return false; }
    Grandeur f=r->noeuds[fraction].q;
    if (!ir_meme_dim(f.dim,(Dim){0}) || f.valeur.n<0 || f.valeur.n>f.valeur.d) {
        r->erreur=true;
        return false;
    }
    RefIR avant=p->reste?p->reste:p->initial;
    RefIR part=ir_calcul(r,sur_reste?avant:p->initial,'*',fraction);
    RefIR reste=ir_calcul(r,avant,'-',part);
    RefIR cumul=p->retires?ir_calcul(r,p->retires,'+',part):part;
    RefIR bilan=ir_calcul(r,cumul,'+',reste);
    Grandeur zero=r->noeuds[p->initial].q;
    zero.valeur=rat(0,1);
    RefIR borne=ir_nombre(r,zero);
    if (!ir_controle(r,borne,'L',reste) || !ir_controle(r,bilan,'=',p->initial)) return false;
    if (zero.dim.exposant[COMPTE_IR] && r->noeuds[part].q.valeur.d!=1) {
        r->erreur=true;
        return false;
    }
    p->reste=reste;
    p->retires=cumul;
    p->dernier=part;
    return true;
}

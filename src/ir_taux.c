/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_taux.h"

RefIR ir_varier(RegistreIR *r, RefIR initial, RefIR actuel, VariationIR op)
{
    if (!initial || initial>r->n || !actuel || actuel>r->n || !op.taux || op.taux>r->n ||
        (op.signe!=1 && op.signe!=-1) || r->noeuds[op.taux].q.valeur.n<0 ||
        !ir_meme_dim(r->noeuds[op.taux].q.dim,(Dim){0}) ||
        !ir_meme_dim(r->noeuds[initial].q.dim,r->noeuds[actuel].q.dim)) {
        r->erreur=true;
        return 0;
    }
    char signe=op.signe==1?'+':'-';
    RefIR resultat;
    if (op.sur_initial) {
        /* Seule la variation est calculée sur la base de départ. */
        RefIR ecart=ir_calcul(r,initial,'*',op.taux);
        resultat=ir_calcul(r,actuel,signe,ecart);
    } else {
        RefIR un=ir_constante(r,rat(1,1));
        RefIR facteur=ir_calcul(r,un,signe,op.taux);
        resultat=ir_calcul(r,actuel,'*',facteur);
    }
    Grandeur zero=r->noeuds[actuel].q;
    zero.valeur=rat(0,1);
    RefIR borne=ir_nombre(r,zero);
    return ir_controle(r,borne,'L',resultat)?resultat:0;
}

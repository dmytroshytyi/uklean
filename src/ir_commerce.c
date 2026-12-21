/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_commerce.h"

static RefIR cumuler(RegistreIR *r, RefIR cumul, RefIR terme)
{
    return cumul ? ir_calcul(r,cumul,'+',terme) : terme;
}

/* Deux coûts différents pour une vente partielle nécessitent une
   identification des lots. Ne pas inventer d'ordre de consommation. */
static bool destocker(RegistreIR *r, CommerceIR *c, RefIR pieces)
{
    RefIR stock=ir_solde(r,c->agent,c->objet);
    if (!stock) return false;
    bool total=rat_egal(r->noeuds[stock].q.valeur,r->noeuds[pieces].q.valeur);
    RefIR tarif=0;
    for (unsigned i=0;i<c->n;++i) {
        LotIR lot=c->lots[i];
        if (!r->noeuds[lot.reste].q.valeur.n) continue;
        if (!total && tarif && !rat_egal(r->noeuds[tarif].q.valeur,r->noeuds[lot.prix].q.valeur))
            return false;
        tarif=lot.prix;
    }
    RefIR manque=pieces;
    for (unsigned i=0;i<c->n && r->noeuds[manque].q.valeur.n>0;++i) {
        LotIR *lot=c->lots+i;
        Rat reste=r->noeuds[lot->reste].q.valeur;
        if (!reste.n) continue;
        Rat ecart=rat_sub(reste,r->noeuds[manque].q.valeur);
        if (!ecart.d) return false;
        RefIR vendu=ecart.n<0?lot->reste:manque;
        RefIR cout=ir_calcul(r,vendu,'*',lot->prix);
        c->cout_vendu=cumuler(r,c->cout_vendu,cout);
        lot->reste=ir_calcul(r,lot->reste,'-',vendu);
        manque=ir_calcul(r,manque,'-',vendu);
    }
    return !r->erreur && !r->noeuds[manque].q.valeur.n;
}

static bool transaction(RegistreIR *r, CommerceIR *c, bool vente, RefIR pieces, RefIR tarif)
{
    if (!pieces || !tarif || pieces>r->n || tarif>r->n || !c->agent ||
        !c->objet || c->objet==TRESORERIE_IR) return false;
    Grandeur q=r->noeuds[pieces].q, p=r->noeuds[tarif].q;
    if (q.valeur.n<=0 || q.valeur.d!=1 || p.valeur.n<0 ||
        !ir_meme_dim(q.dim,ir_dimension(COMPTE_IR,c->objet,0)) || !p.dim.devise) return false;
    Dim argent=ir_dimension(ARGENT_IR,0,p.dim.devise);
    if (ir_lier(q,p,argent)!='*') return false;
    RefIR montant=ir_calcul(r,pieces,'*',tarif);
    if (c->achats && !ir_meme_dim(r->noeuds[c->achats].q.dim,argent)) return false;
    char op=vente?'-':'+';
    if (vente) {
        if (!destocker(r,c,pieces)) return false;
        c->recettes=cumuler(r,c->recettes,montant);
    } else {
        if (c->n==MAX_LOTS_IR) return false;
        if (!c->n && !ir_solde(r,c->agent,c->objet)) op='=';
        c->lots[c->n++]=(LotIR){pieces,tarif};
        c->achats=cumuler(r,c->achats,montant);
    }
    if (!ir_mouvement(r,c->agent,c->objet,op,pieces)) return false;
    if (ir_solde(r,c->agent,TRESORERIE_IR))
        return ir_mouvement(r,c->agent,TRESORERIE_IR,vente?'+':'-',montant);
    return !r->erreur;
}

bool ir_transaction(RegistreIR *r, CommerceIR *c, bool vente, RefIR pieces, RefIR tarif)
{
    if (r->erreur || !transaction(r,c,vente,pieces,tarif)) r->erreur=true;
    return !r->erreur;
}

RefIR ir_benefice(RegistreIR *r, const CommerceIR *c)
{
    RefIR marge=ir_calcul(r,c->recettes,'-',c->cout_vendu);
    RefIR total=ir_calcul(r,marge,'+',c->cout_vendu);
    return ir_controle(r,total,'=',c->recettes)?marge:0;
}

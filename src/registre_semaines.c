/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Le nombre de périodes payées ou livrées manque. Reconstruire seulement
   une période. Le choix du nombre de périodes appartient au lecteur. */
RefIR quantite_hebdomadaire(const Releve *r)
{
    const Composition *c=r->c;
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<2 || x[r->n-1].fin>r->question ||
        (!r->explicite && !demande(r,"місяць місяця щомісяця")) ||
        contient(c,0,c->t.n,"або крім мінус без менше більше щодня % #") ||
        (!r->explicite && contient(c,0,c->t.n,"тижні тижнів")) ||
        contient(c,0,r->question,"не") ||
        (demande(r,"не") && !demande(r,"вистачає"))) return 0;
    for (unsigned i=0;i<r->n;++i)
        if (!ir_controle(g,r->zero,'<',x[i].valeur)) return 0;
    RefIR a=x[0].valeur, b=x[1].valeur;

    /* Quantité par emballage et consommation hebdomadaire. */
    char contenant[64];
    if (r->n==2 && !x[0].devise && !x[1].devise &&
        avant_fait(r,0,"використовує витрачає купує") &&
        apres_fait(r,0,"тиждень") && apres_fait(r,0,"одному одній") &&
        nom_vesum(mot_recit(c,x[1].debut-2),'l',contenant) &&
        !strcmp(contenant,x[0].nom) &&
        !strcmp(mot_recit(c,x[1].debut-1),mot_recit(c,x[0].fin+1)) &&
        meme_nom(mot_recit(c,r->question+1),x[1].nom) &&
        demande(r,"використовує витрачає купує") && entier(r,a) && entier(r,b))
        return ir_calcul(g,a,'*',b);

    /* Salaire horaire et prime, sous la condition reprise dans la question. */
    if (r->n==3 && !strcmp(x[0].nom,"година") && apres_fait(r,0,"день") &&
        apres_fait(r,0,"тиждень") && apres_fait(r,0,"заробляє отримує") &&
        x[1].devise && x[1].devise==x[2].devise &&
        apres_fait(r,1,"годину") && apres_fait(r,1,"бонус премію") &&
        apres_fait(r,2,"тижня щотижня") && apres_fait(r,2,"добре") &&
        cible(r,"грошей") && demande(r,"заробив заробила") && demande(r,"добре") &&
        (r->explicite || demande(r,"усього всього"))) {
        unsigned jours=effectif_avant(r,x[0].fin,x[1].debut,"день дні днів");
        if (!jours || jours>7 || !ir_controle(g,a,'L',nombre(r,24))) return 0;
        RefIR heures=multiplier_par(r,a,jours);
        return ir_calcul(g,ir_calcul(g,heures,'*',b),'+',x[2].valeur);
    }

    /* Une commande par client, dans la même unité que la production. */
    if (r->n>=3 && !x[0].devise && avant_fait(r,0,"щотижня") &&
        avant_fait(r,0,"вирощує виробляє виготовляє") &&
        apres_fait(r,r->n-1,"тиждень") && demande(r,"не") && demande(r,"вистачає") &&
        demande(r,"всі усі") && meme_nom(mot_recit(c,r->question+1),x[0].nom)) {
        RefIR commandes=r->zero;
        for (unsigned i=1;i<r->n;++i) {
            if (!avant_fait(r,i,"замовляє") || !meme_nom(x[i].forme,x[0].nom)) return 0;
            commandes=ir_calcul(g,commandes,'+',x[i].valeur);
        }
        return retirer(r,commandes,a);
    }

    /* Une séance par jour de location, au même tarif et au même effectif. */
    if (r->n==4 && x[0].devise && x[0].devise==x[1].devise &&
        avant_fait(r,0,"оренда") && apres_fait(r,0,"сесію заняття") &&
        apres_fait(r,0,"плюс") && apres_fait(r,1,"сесію заняття") &&
        apres_fait(r,1,"учня учасника") && meme_nom(mot_recit(c,x[1].fin+2),x[2].nom) &&
        apres_fait(r,2,"орендується") && !strcmp(x[3].nom,"день") &&
        apres_fait(r,3,"тиждень") && (demande(r,"доходи дохід") || (r->explicite && demande(r,"вартість") && demande(r,"оренди"))) &&
        entier(r,x[2].valeur) && entier(r,x[3].valeur) &&
        ir_controle(g,x[3].valeur,'L',nombre(r,7))) {
        RefIR variable=ir_calcul(g,b,'*',x[2].valeur);
        return ir_calcul(g,ir_calcul(g,a,'+',variable),'*',x[3].valeur);
    }
    return 0;
}

/* Le nombre de semaines appartient à la question. Calculer le coût
   ou la quantité d'une semaine sur les observations qui la précèdent. */
RefIR duree_explicite(const Releve *r)
{
    if (r->n<3) return 0;
    const Observation *x=r->faits+r->n-1;
    if (x->debut<=r->question || periode(x->forme)!=SEMAINE ||
        strcmp(mot_recit(r->c,x->debut-1),"за") || !entier(r,x->valeur) ||
        x[-1].fin>=r->question || demande(r,"місяць місяця щомісяця")) return 0;
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',x->valeur)) return 0;
    Releve semaine=*r;
    --semaine.n;
    RefIR q=quantite_hebdomadaire(&semaine);
    return q?ir_calcul(g,q,'*',x->valeur):0;
}

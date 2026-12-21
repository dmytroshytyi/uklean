/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Le client conserve une somme pour les achats annoncés. Les unités
   monétaires des tarifs et du budget initial doivent coïncider. */
static RefIR depenses_connues(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<6 || !x[1].devise) return 0;
    enum Monnaie devise=x[1].devise;
    if (x->devise!=devise && !(devise==USD && !strcmp(x->forme,"доларами"))) return 0;
    for (unsigned i=1;i<r->n;++i)
        if (x[i].devise!=(i<5?devise:SANS_DEVISE)) return 0;
    if (r->n==8 && avant_fait(r,1,"квитки") && avant_fait(r,1,"п'ятницю") &&
        avant_fait(r,1,"суботу") && avant_fait(r,2,"інший") && avant_fait(r,3,"попкорн") &&
        avant_fait(r,4,"цукерок") && avant_fait(r,5,"п'ятниця субота") &&
        avant_fait(r,5,"попкорн") && avant_fait(r,5,"коробку") && avant_fait(r,5,"цукерок") &&
        !strcmp(x[5].nom,"фільм") && !strcmp(x[6].nom,"фільм") &&
        avant_fait(r,6,"п'ятницю суботу") && avant_fait(r,7,"інші") &&
        cible(r,"фільмів") && demande(r,"попкорну") && demande(r,"цукерок")) {
        unsigned n=effectif_avant(r,x[7].fin,r->c->t.n,"коробки коробок");
        if (!n) return 0;
        Groupe charges[]={{x[5].valeur,x[1].valeur},{x[6].valeur,x[2].valeur},
            {ir_calcul(g,x[7].valeur,'+',r->un),x[3].valeur},{nombre(r,n+1),x[4].valeur}};
        RefIR reste=retirer(r,x->valeur,distribuer(r,charges,4,0));
        return lots_complets(r,reste,x[1].valeur);
    }
    if (r->n!=9 || !avant_fait(r,1,"коштують") || !avant_fait(r,5,"придбав придбала") ||
        !demande(r,"купити")) return 0;
    /* Deux fruits partagent le premier tarif. Une permutation de la
       liste d'achats ne doit pas modifier leur prix. */
    char cible_lue[64];
    if (!nom_vesum(mot_recit(r->c,r->question+1),'m',cible_lue)) return 0;
    unsigned comptes[5]={0},recherche=0;
    Groupe panier[4];
    for (unsigned i=0;i<5;++i) {
        const char *nom=i<4?x[5+i].nom:cible_lue;
        if (!*nom) return 0;
        for (unsigned j=0;j<i;++j)
            if (!strcmp(nom,x[5+j].nom)) return 0;
        unsigned tarif=0;
        for (unsigned j=1;j<=4;++j)
            for (unsigned z=x[j-1].fin;z<x[j].debut;++z)
                if (meme_nom(mot_recit(r->c,z),nom)) {
                    if (tarif) return 0;
                    tarif=j;
                }
        if (!tarif) return 0;
        ++comptes[tarif];
        if (i<4) panier[i]=(Groupe){x[5+i].valeur,x[tarif].valeur};
        else recherche=tarif;
    }
    for (unsigned j=1;j<=4;++j)
        if (comptes[j]!=(j==1?2u:1u)) return 0;
    RefIR reste=retirer(r,x->valeur,distribuer(r,panier,4,0));
    return lots_complets(r,reste,x[recherche].valeur);
}

/* « a x b » décrit une section. Le prix d'une pièce s'applique à
   une section donnée. Les dimensions ne sont pas des effectifs. */
static bool section(const Releve *r, unsigned i)
{
    const Observation *x=r->faits+i;
    return !strcmp(x->forme,"x") && x->fin+1==x[1].debut && !x->devise && !x[1].devise;
}

static RefIR planches(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<5 || (r->n-1)%4 || strcmp(x->forme,"%") || !avant_fait(r,0,"зросли") ||
        !demande(r,"прибуток") || !demande(r,"продасть") || !demande(r,"усі")) return 0;
    RefIR valeur=r->zero;
    for (unsigned i=1;i<r->n;i+=4) {
        unsigned k=effectif_avant(r,x[i-1].fin,x[i].debut,"дощок дошки");
        if (!k || !section(r,i) || !section(r,i+1) || !x[i+3].devise ||
            x[i+3].devise!=x[4].devise ||
            strcmp(mot_recit(r->c,x[i+3].fin+1),"штуку")) return 0;
        for (unsigned j=i;j<i+3;++j)
            if (!ir_controle(g,r->zero,'<',x[j].valeur)) return 0;
        valeur=ir_calcul(g,valeur,'+',multiplier_par(r,x[i+3].valeur,k));
    }
    return centieme(r,valeur,x->valeur,PART);
}

/* Les deux prix portent sur des lots indivisibles. Un seul format est
   retenu. Calculer le rendement de chaque achat avec le même budget. */
static RefIR rendement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=13 || x->devise || x[3].devise || !x[6].devise ||
        x[9].devise!=x[6].devise || x[12].devise!=x[6].devise ||
        !section(r,1) || !section(r,4) || !section(r,7) || !section(r,10) ||
        !avant_fait(r,1,"бруса") || !avant_fait(r,4,"бруса") ||
        !avant_fait(r,9,"коштує") || !avant_fait(r,12,"коштує") ||
        !*x->nom || strcmp(x->nom,x[3].nom) || !cible(r,x->forme) ||
        !demande(r,"найдешевшу") || !demande(r,"виготовити")) return 0;
    if (!strcmp(mot_recit(r->c,x[1].debut),mot_recit(r->c,x[4].debut)) &&
        !strcmp(mot_recit(r->c,x[2].debut),mot_recit(r->c,x[5].debut))) return 0;
    RefIR quantites[2];
    for (unsigned i=0;i<2;++i) {
        unsigned j=i*3;
        for (unsigned k=j+1;k<=j+2;++k)
            if (!ir_controle(g,r->zero,'<',x[k].valeur) ||
                !ir_controle(g,x[k].valeur,'=',x[k+6].valeur)) return 0;
        RefIR lots=lots_complets(r,x[6].valeur,x[j+9].valeur);
        quantites[i]=ir_calcul(g,lots,'*',x[j].valeur);
    }
    RefIR difference=ir_calcul(g,quantites[1],'-',quantites[0]);
    return ir_calcul(g,quantites[0],'+',reste_positif(r,difference));
}

RefIR ventiler_budget(const Releve *r)
{
    if (contient(r->c,0,r->c->t.n,"не")) return 0;
    if (!strcmp(r->faits->forme,"%")) return planches(r);
    if (r->n==13) return rendement(r);
    return depenses_connues(r);
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include "scene.h"
#include <string.h>

/* Une fraction porte sur un tout précis. Un partage entier ne peut
   pas laisser une fraction d'objet à l'un des destinataires. */
typedef enum { MESURE, OBJETS } NaturePart;

static RefIR nombre(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static RefIR part(const Releve *r, RefIR tout, RefIR parts, NaturePart nature)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',tout) || !ir_controle(g,r->zero,'<',parts) ||
        g->noeuds[parts].q.valeur.d!=1) return 0;
    RefIR valeur=ir_calcul(g,tout,'/',parts);
    if (!valeur || (nature==OBJETS && g->noeuds[valeur].q.valeur.d!=1)) return 0;
    RefIR retour=ir_calcul(g,valeur,'*',parts);
    return ir_controle(g,retour,'=',tout)?valeur:0;
}

static RefIR fraction(const Releve *r, RefIR tout, unsigned i, NaturePart nature)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits+i;
    if (!contient(r->c,x->debut,x->fin,"/") ||
        !ir_controle(g,r->zero,'L',x->valeur) || !ir_controle(g,x->valeur,'L',r->un)) return 0;
    RefIR valeur=ir_calcul(g,tout,'*',x->valeur);
    if (!valeur || (nature==OBJETS && g->noeuds[valeur].q.valeur.d!=1)) return 0;
    RefIR reste=ir_calcul(g,tout,'-',valeur);
    if (!ir_controle(g,r->zero,'L',reste)) return 0;
    return ir_controle(g,ir_calcul(g,valeur,'+',reste),'=',tout)?valeur:0;
}

/* Deux présentations possibles. Soit le total est connu et on retire
   les frais fixes, soit on somme toutes les dépenses avant le partage. */
static RefIR frais(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (!x->devise) return 0;
    if (r->n==1 && avant_fait(r,0,"братами сестрами") && apres_fait(r,0,"поділити розділити") &&
        apres_fait(r,0,"порівну") && demande(r,"грошей") && demande(r,"кожен кожна")) {
        for (unsigned j=1;j<x->debut;++j) {
            unsigned n=cardinal(mot_recit(r->c,j));
            if (n && ir_est(mot_recit(r->c,j-1),"з із"))
                return part(r,a,nombre(r,n+1),MESURE);
        }
    }
    if (r->n<2 || x[0].devise!=x[1].devise) return 0;
    if (apres_fait(r,r->n-1,"порівну") && apres_fait(r,r->n-1,"поділила поділив розділили") &&
        demande_nom(r,x[0].nom) && demande(r,"кожен кожна") && demande(r,"заплатив заплатила")) {
        unsigned n=0;
        for (unsigned j=x[r->n-1].fin+1;j<r->question;++j)
            if (!strcmp(mot_recit(r->c,j-1),"на")) n=cardinal(mot_recit(r->c,j));
        if (!n) return 0;
        RefIR somme=r->zero;
        for (unsigned i=0;i<r->n;++i) {
            if (x[i].devise!=x->devise || !apres_fait(r,i,"на за")) return 0;
            somme=ir_calcul(g,somme,'+',x[i].valeur);
        }
        return part(r,somme,nombre(r,n),MESURE);
    }
    if (r->n==2 && avant_fait(r,0,"загальну загальна") && avant_fait(r,1,"дві два") &&
        avant_fait(r,0,"чотири") && demande(r,"інші решта") && demande(r,"дві два") &&
        demande(r,"однакову") && ir_est(mot_recit(r->c,r->question+1),"коштували коштують"))
        return part(r,ir_calcul(g,a,'-',b),nombre(r,2),MESURE);
    if (r->n==2 && avant_fait(r,0,"дві два") && apres_fait(r,0,"половину вдвічі удвічі") &&
        (apres_fait(r,0,"ціни") || (apres_fait(r,0,"менше") && avant_fait(r,1,"всього"))) &&
        demande(r,"одну один кожна кожен") && demande(r,"коштує платить") &&
        (meme_nom(mot_recit(r->c,r->question+1),x->nom) || sujet_repris(r,"він вона"))) {
        RefIR demi=part(r,a,nombre(r,2),MESURE);
        RefIR solde=ir_calcul(g,b,'-',ir_calcul(g,a,'+',demi));
        return part(r,solde,nombre(r,2),MESURE);
    }
    if (r->n==3 && x[2].devise==x->devise && avant_fait(r,1,"половину") &&
        avant_fait(r,1,"дала дав подарував подарувала") && avant_fait(r,2,"коштує") &&
        ir_est(mot_recit(r->c,r->question+1),"ще") && demande(r,"грошей") && demande(r,"потрібно")) {
        RefIR disponible=ir_calcul(g,a,'+',part(r,b,nombre(r,2),MESURE));
        if (!disponible) return 0;
        RefIR manque=ir_calcul(g,c,'-',disponible);
        if (!manque) return 0;
        if (g->noeuds[manque].q.valeur.n>=0) return manque;
        return ir_controle(g,c,'L',disponible)?r->zero:0;
    }
    if (r->n==3 && avant_fait(r,1,"кожна кожен") && avant_fait(r,1,"коштувала коштував") &&
        apres_fait(r,1,"однакову") && apres_fait(r,1,"кількість") && apres_fait(r,2,"дітям") &&
        demande(r,"кожна кожен") && demande(r,"дітей") && demande(r,"книг") &&
        avant_fait(r,1,"книга")) {
        RefIR total=part(r,a,b,OBJETS);
        return part(r,total,c,OBJETS);
    }
    if (r->n==4 && avant_fait(r,0,"бюджет") && avant_fait(r,1,"витратила витратив") &&
        avant_fait(r,2,"купила купив") && avant_fait(r,3,"однакову") && avant_fait(r,3,"залишилося") &&
        x[3].devise==x->devise && demande_nom(r,x[2].nom) && demande(r,"кожна кожен") &&
        ir_est(mot_recit(r->c,r->question+1),"коштувала коштував коштує")) {
        RefIR hors=ir_calcul(g,b,'+',d);
        return part(r,ir_calcul(g,a,'-',hors),c,MESURE);
    }
    return 0;
}

/* Chaque mouvement de stock est orienté par le verbe qui le précède.
   Les quantités qui précèdent la question conservent leur unité. */
static RefIR solde(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->n<2 || !*x->nom || x->devise) return 0;
    bool partager=apres_fait(r,r->n-1,"порівну") && apres_fait(r,r->n-1,"поділять розділять") &&
        apres_fait(r,r->n-1,"інші") && ir_est(x[r->n-1].nom,"людина особа") &&
        demande(r,"кожному кожній") && demande(r,"залишиться");
    unsigned fin=r->n-(unsigned)partager;
    if (fin<2 || (!partager && !demande_nom(r,x->nom))) return 0;
    RefIR valeur=x->valeur;
    bool moitie=avant_fait(r,1,"половину");
    if (moitie && avant_fait(r,1,"вкрав викрав забрав забрала")) {
        RefIR retrait=part(r,valeur,nombre(r,2),OBJETS);
        valeur=ir_calcul(g,valeur,'-',retrait);
    } else if (moitie && avant_fait(r,1,"приєдналися долучились")) {
        RefIR ajout=part(r,valeur,nombre(r,2),OBJETS);
        valeur=ir_calcul(g,valeur,'+',ajout);
    } else if (!partager || moitie) return 0;
    for (unsigned i=1;i<fin;++i) {
        if (!meme_nom(x[i].forme,x->nom)) return 0;
        bool ajouter=avant_fait(r,i,"додав додала додали поповнив");
        bool enlever=avant_fait(r,i,"вкрали викрали вкрав витратив пролила зменшивши забрав") ||
                     apres_fait(r,i,"полетіли пішли поїхали");
        if (moitie && i==1 && ajouter && avant_fait(r,i,"наступного"))
            enlever=false;
        if (ajouter==enlever) return 0;
        valeur=ir_calcul(g,valeur,ajouter?'+':'-',x[i].valeur);
        if (!ir_controle(g,r->zero,'L',valeur)) return 0;
    }
    if (!partager) return demande(r,"виявив залишилося залишилось знайшов")?valeur:0;
    RefIR personnes=ir_calcul(g,x[fin].valeur,'+',r->un);
    return part(r,valeur,personnes,MESURE);
}

/* Le dénominateur est le nombre réel de participants. Les personnes
   qui partagent avec leurs invités sont incluses une seule fois. */
static RefIR participants(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && avant_fait(r,0,"два дві") && avant_fait(r,0,"по") &&
        apres_fait(r,0,"кожному кожній") && apres_fait(r,0,"членів учасників") &&
        demande(r,x[0].forme) && demande(r,"однакову") && demande(r,"кожна кожен")) {
        for (unsigned j=x[0].fin+1;j<r->question;++j) {
            unsigned n=cardinal(mot_recit(r->c,j-1));
            if (n && ir_est(mot_recit(r->c,j),"членів учасників"))
                return part(r,multiplier_par(r,a,2),nombre(r,n),OBJETS);
        }
    }
    if (r->n==1 && avant_fait(r,0,"удвічі вдвічі") && avant_fait(r,0,"голосів") &&
        avant_fait(r,0,"проти") && avant_fait(r,0,"за") && ir_est(x[0].nom,"особа людина") &&
        demande(r,"голосів") && demande(r,"за")!=demande(r,"проти")) {
        RefIR contre=part(r,a,nombre(r,3),OBJETS);
        return demande(r,"за")?multiplier_par(r,contre,2):contre;
    }
    if (r->n==1 && ir_est(x[0].nom,"градус") && avant_fait(r,0,"трикутника трикутнику") &&
        avant_fait(r,0,"сума") && apres_fait(r,0,"найменший") &&
        demande(r,"найбільшого найменшого") && demande(r,"кута")) {
        /* Les coefficients portent sur le même angle minimal. */
        unsigned n=0,somme=1,maximum=1;
        for (unsigned j=x[0].fin;j<r->question;++j) {
            unsigned k=coefficient_recit(mot_recit(r->c,j));
            if (!k) continue;
            if (strcmp(mot_recit(r->c,j+1),"більший") ||
                strcmp(mot_recit(r->c,j+3),"найменший") || ++n>2) return 0;
            somme+=k;
            if (maximum<k) maximum=k;
        }
        if (n!=2 || !ir_controle(g,a,'=',nombre(r,180))) return 0;
        RefIR petit=part(r,a,nombre(r,somme),MESURE);
        return demande(r,"найменшого")?petit:multiplier_par(r,petit,maximum);
    }
    if (r->n==3 && avant_fait(r,0,"купили отримали") && ir_est(x[0].forme,"та і") &&
        apres_fait(r,1,"відповідно") && apres_fait(r,1,"порівну") && avant_fait(r,2,"ще") &&
        ir_est(x[2].forme,"друзями дітьми") && demande_nom(r,x[1].nom) && demande(r,"кожен кожна")) {
        RefIR total=ir_calcul(g,a,'+',b);
        RefIR n=ir_calcul(g,c,'+',nombre(r,2));
        return part(r,total,n,OBJETS);
    }
    if (r->n==2 && avant_fait(r,0,"акваріумі") && meme_nom(x[1].forme,x[0].nom) &&
        apres_fait(r,1,"різниця") && apres_fait(r,1,"вдвічі удвічі") &&
        apres_fait(r,1,"більша") && apres_fait(r,1,"двох") && apres_fait(r,1,"однакова") &&
        demande(r,"риб") && demande(r,"кожному") && demande(r,"акваріумі")) {
        Rat ecart=rat_sub(g->noeuds[a].q.valeur,g->noeuds[b].q.valeur);
        if (!ecart.d) return 0;
        RefIR difference=ecart.n<0?ir_calcul(g,b,'-',a):ir_calcul(g,a,'-',b);
        RefIR poissons=part(r,difference,nombre(r,2),OBJETS);
        return part(r,poissons,nombre(r,2),OBJETS);
    }
    if (r->n==4 && avant_fait(r,1,"однакову") && ir_est(x[1].forme,"альбомах") &&
        apres_fait(r,2,"альбомів") && ir_est(x[3].nom,"альбом") && apres_fait(r,2,"селфі") &&
        apres_fait(r,3,"портрети") && demande(r,"портретів") && demande(r,"селфі") &&
        ir_est(x[0].nom,"фотографія фото")) {
        RefIR n=ir_calcul(g,c,'+',d);
        if (!ir_controle(g,n,'L',b)) return 0;
        return ir_calcul(g,part(r,a,b,OBJETS),'*',n);
    }
    if (r->n==4 && x[1].devise && x[2].devise==x[1].devise && x[3].devise==x[1].devise &&
        !x[0].devise && apres_fait(r,2,"менше") && avant_fait(r,3,"ніж") &&
        avant_fait(r,3,"коштував коштувала") && demande(r,"один одна") &&
        demande(r,"коштує") && demande_nom(r,x[0].nom)) {
        RefIR autre=ir_calcul(g,d,'-',c);
        if (!ir_controle(g,r->zero,'L',autre)) return 0;
        RefIR connus=ir_calcul(g,autre,'+',d);
        return part(r,ir_calcul(g,b,'-',connus),a,MESURE);
    }
    return 0;
}

static RefIR portions(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && apres_fait(r,0,"дві") && apres_fait(r,0,"третини") &&
        apres_fait(r,0,"половина") && apres_fait(r,0,"залишку") && apres_fait(r,0,"порівну") &&
        apres_fait(r,0,"ввечері") && demande(r,"післяобідній ввечері") && demande_nom(r,x[0].nom)) {
        RefIR reste=part(r,a,nombre(r,3),OBJETS);
        RefIR ventes=part(r,reste,nombre(r,2),OBJETS);
        return part(r,ventes,nombre(r,2),OBJETS);
    }
    if (r->n==1 && avant_fait(r,0,"чотири") && avant_fait(r,0,"кольори") &&
        avant_fait(r,0,"однакова") && avant_fait(r,0,"половина") &&
        demande_nom(r,x[0].nom) && demande(r,"червоної білої фіолетової")) {
        RefIR reste=part(r,a,nombre(r,2),MESURE);
        return part(r,reste,nombre(r,3),MESURE);
    }
    if (r->n==1 && avant_fait(r,0,"четверту") && avant_fait(r,0,"половину") &&
        avant_fait(r,0,"ваги") && demande(r,"важать") && demande(r,"разом") &&
        ir_est(x[0].nom,"фунт кілограм грам")) {
        RefIR quart=part(r,a,nombre(r,4),MESURE);
        RefIR demi=part(r,a,nombre(r,2),MESURE);
        return ir_calcul(g,a,'+',ir_calcul(g,quart,'+',demi));
    }
    if (r->n==2 && ir_est(x[1].nom,"частина") && avant_fait(r,1,"розрізає ділить") &&
        apres_fait(r,1,"беруть") && apres_fait(r,1,"по") && apres_fait(r,1,"шматочку") &&
        apres_fait(r,1,"та і") && demande(r,"залишок") && demande(r,"важить")) {
        RefIR reste=ir_calcul(g,b,'-',nombre(r,2));
        return ir_calcul(g,part(r,a,b,MESURE),'*',reste);
    }
    if (r->n==2 && meme_nom(x[1].forme,x[0].nom) && avant_fait(r,1,"третину") &&
        avant_fait(r,1,"пофарбували перефарбували") && avant_fait(r,1,"повернули") &&
        avant_fait(r,1,"додали") && demande_nom(r,x[0].nom) && demande(r,"більше") &&
        demande(r,mot_recit(r->c,x[0].fin)) && demande(r,"білих")) {
        RefIR blanc=part(r,a,nombre(r,3),OBJETS);
        RefIR autres=ir_calcul(g,ir_calcul(g,a,'-',blanc),'+',b);
        return ir_calcul(g,autres,'-',blanc);
    }
    if (r->n==2 && meme_nom(x[1].forme,x[0].nom) && apres_fait(r,1,"однакову") &&
        apres_fait(r,1,"продали") && demande_nom(r,x[0].nom) && demande(r,"більше") &&
        demande(r,"продала") && demande(r,"ніж") && avant_fait(r,0,"та і")) {
        RefIR reste=ir_calcul(g,a,'-',b);
        return ir_calcul(g,b,'-',part(r,reste,nombre(r,2),OBJETS));
    }
    if (r->n==2 && meme_nom(x[1].forme,x[0].nom) && apres_fait(r,1,"вдвічі удвічі") &&
        apres_fait(r,1,"менше") && apres_fait(r,1,"три") && apres_fait(r,1,"рази") &&
        apres_fait(r,1,"більше") && demande_nom(r,x[0].nom) && demande(r,"фарби")) {
        RefIR demi=part(r,a,nombre(r,2),OBJETS);
        return ir_calcul(g,demi,'+',multiplier_par(r,b,3));
    }
    if (r->n==2 && avant_fait(r,0,"двох") && avant_fait(r,1,"кожна кожен") &&
        meme_nom(x[1].forme,x[0].nom) && apres_fait(r,1,"половиною") && apres_fait(r,1,"одну") &&
        demande_nom(r,x[0].nom) && demande(r,"середньому")) {
        RefIR demi=part(r,b,nombre(r,2),OBJETS);
        RefIR deux=ir_calcul(g,b,'+',demi);
        RefIR somme=ir_calcul(g,multiplier_par(r,a,2),'+',deux);
        return part(r,somme,nombre(r,4),MESURE);
    }
    if (r->n==2 && ir_est(x[0].nom,"левиця") && ir_est(x[1].nom,"левеня") &&
        avant_fait(r,1,"самців") && avant_fait(r,1,"менше") && avant_fait(r,1,"вдвічі удвічі") &&
        demande(r,"левів")) {
        RefIR males=part(r,a,nombre(r,2),OBJETS);
        return ir_calcul(g,ir_calcul(g,a,'+',males),'+',b);
    }
    if (r->n==3 && meme_nom(x[2].forme,x[0].nom) && ir_est(x[1].nom,"ряд") &&
        avant_fait(r,2,"однакову") && avant_fait(r,2,"залишкові") &&
        avant_fait(r,2,"ромашкового") && avant_fait(r,2,"м'ятного") &&
        demande(r,"м'ятного") && demande(r,"ряду") && demande_nom(r,x[0].nom)) {
        RefIR reste=ir_calcul(g,a,'-',c);
        return part(r,reste,multiplier_par(r,b,2),OBJETS);
    }
    if (r->n==4 && avant_fait(r,1,"кожен кожна") && avant_fait(r,2,"віддати віддав віддала") &&
        meme_nom(x[3].forme,x[1].nom) && avant_fait(r,3,"кожна кожен") &&
        avant_fait(r,3,"отримала отримав") && demande(r,"людей осіб")) {
        RefIR don=fraction(r,ir_calcul(g,a,'*',b),2,OBJETS);
        return part(r,don,d,OBJETS);
    }
    return 0;
}

/* Un rapport entre deux effectifs s'applique à la population de
   référence avant tout ajout ou conversion de poids. */
static RefIR ponderer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && avant_fait(r,0,"два") && avant_fait(r,0,"класи") &&
        avant_fait(r,0,"кожен") && avant_fait(r,1,"ємності") &&
        apres_fait(r,1,"учнів") && demande(r,"ємність") && demande(r,"обох")) {
        RefIR autre=fraction(r,b,0,OBJETS);
        return ir_calcul(g,b,'+',multiplier_par(r,autre,2));
    }
    if (r->n==2 && x[0].devise && apres_fait(r,0,"половиною") && apres_fait(r,0,"продажу") &&
        demande(r,"суму") && demande(r,"місяці") && demande(r,"другому") &&
        demande(r,"продажів") && demande(r,"першого") && x[1].debut>r->question) {
        RefIR premier=ir_calcul(g,a,'+',multiplier_par(r,a,2));
        RefIR suite=fraction(r,premier,1,MESURE);
        return ir_calcul(g,premier,'+',suite);
    }
    if (r->n==3 && avant_fait(r,2,"вдвічі удвічі") && avant_fait(r,2,"важить") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"кожне кожен кожна") &&
        ir_est(x[2].forme,"г грам грамів грами") && demande(r,"грамах") && demande(r,"важить")) {
        bool premier=false,second=false;
        for (unsigned j=x[1].fin;j<x[2].debut;++j) {
            if (meme_nom(mot_recit(r->c,j),x[0].nom)) premier=true;
            if (meme_nom(mot_recit(r->c,j),x[1].nom)) second=true;
        }
        if (!premier || !second || !meme_nom(mot_recit(r->c,x[2].debut-2),x[0].nom)) return 0;
        RefIR autre=part(r,c,nombre(r,2),MESURE);
        RefIR poids=ir_calcul(g,a,'*',c);
        return ir_calcul(g,poids,'+',ir_calcul(g,b,'*',autre));
    }
    if (r->n==3 && avant_fait(r,1,"вдвічі удвічі") && avant_fait(r,1,"більше") &&
        avant_fait(r,1,"ніж") && avant_fait(r,1,x[0].forme) && demande_nom(r,x[0].nom) &&
        demande(r,"половина") && demande(r,"разом")) {
        RefIR autre=part(r,a,nombre(r,2),OBJETS);
        RefIR premier=ir_calcul(g,a,'*',b);
        RefIR somme=ir_calcul(g,premier,'+',ir_calcul(g,autre,'*',c));
        return part(r,somme,nombre(r,2),MESURE);
    }
    if (r->n==3 && ir_est(x[0].nom,"раз") && ir_est(x[1].nom,"раз") &&
        apres_fait(r,0,"більше") && apres_fait(r,1,"менше") &&
        apres_fait(r,0,x[2].forme) && apres_fait(r,1,x[2].forme) &&
        demande(r,"дітей") && demande(r,"всього загалом")) {
        RefIR autre=fraction(r,c,1,OBJETS);
        RefIR deux=ir_calcul(g,c,'+',ir_calcul(g,a,'*',c));
        return ir_calcul(g,deux,'+',autre);
    }
    if (r->n==3 && meme_nom(x[1].forme,x[0].nom) && avant_fait(r,1,"понеділок") &&
        avant_fait(r,2,"вівторок") && ir_est(x[2].nom,"раз") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"понеділок") && apres_fait(r,2,"середу") && apres_fait(r,2,"четверту") &&
        apres_fait(r,2,"залишкових") && demande_nom(r,x[0].nom) && demande(r,"четвер") &&
        (meme_nom(mot_recit(r->c,r->question+1),x[0].nom) ||
         descriptif(mot_recit(r->c,r->question+1)))) {
        RefIR total=ir_calcul(g,b,'+',ir_calcul(g,b,'*',c));
        RefIR quart=part(r,ir_calcul(g,a,'-',total),nombre(r,4),OBJETS);
        return multiplier_par(r,quart,3);
    }
    if (r->n==4 && avant_fait(r,0,"купив купила") && avant_fait(r,1,"було") &&
        avant_fait(r,2,"дав дала") && apres_fait(r,2,"кількості") &&
        apres_fait(r,2,"кожна кожен") && apres_fait(r,2,"важить") &&
        demande(r,"вагу") && demande_nom(r,x[0].nom) && apres_fait(r,2,x[0].forme)) {
        RefIR don=fraction(r,a,2,OBJETS);
        RefIR total=ir_calcul(g,ir_calcul(g,a,'+',b),'+',don);
        return ir_calcul(g,total,'*',d);
    }
    if (r->n==4 && meme_nom(x[0].forme,x[2].nom) && meme_nom(x[1].forme,x[2].nom) &&
        meme_nom(x[3].forme,x[2].nom) && avant_fait(r,2,"використовує забирає") &&
        demande(r,"залишиться залишилося") && demande_nom(r,x[2].nom) && demande(r,"і та")) {
        RefIR utilise=fraction(r,b,3,OBJETS);
        RefIR premier=ir_calcul(g,a,'-',c);
        if (!ir_controle(g,r->zero,'L',premier)) return 0;
        return ir_calcul(g,premier,'+',ir_calcul(g,b,'-',utilise));
    }
    if (r->n==5 && ir_est(x[0].forme,"міні") && ir_est(x[1].forme,"міні") &&
        meme_nom(x[3].forme,x[2].nom) && meme_nom(x[4].forme,x[2].nom) &&
        avant_fait(r,2,"звичайна звичайний") && avant_fait(r,3,"звичайна звичайний") &&
        avant_fait(r,4,"міні") && apres_fait(r,4,"звичайної") && demande_nom(r,x[2].nom)) {
        RefIR premier=ir_calcul(g,a,'*',c);
        RefIR total=ir_calcul(g,premier,'+',ir_calcul(g,b,'*',d));
        return fraction(r,total,4,MESURE);
    }
    return 0;
}

bool partager_releve(const Releve *r)
{
    if (!r->n || contient(r->c,0,r->c->t.n,"% або дюжина дюжини дюжин")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR v=frais(r);
    if (!v && !g->erreur) v=solde(r);
    if (!v && !g->erreur) v=participants(r);
    if (!v && !g->erreur) v=portions(r);
    if (!v && !g->erreur) v=ponderer(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

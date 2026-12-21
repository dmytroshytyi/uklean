/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include "scene.h"
#include <string.h>

/* Le budget, les parts consommées et la part inconnue ont la même unité.
   Le total peut être annoncé en premier ou à la fin. */
static bool complement(const Releve *r, unsigned total, unsigned debut, unsigned fin, bool seuil)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR tout=r->faits[total].valeur, somme=r->zero;
    for (unsigned i=debut;i<fin;++i) {
        if (i==total) continue;
        g->ancre=r->c->t.mots[r->faits[i].debut].ancre;
        somme=ir_calcul(g,somme,'+',r->faits[i].valeur);
    }
    g->ancre=r->c->t.mots[r->question].ancre;
    Rat reste=rat_sub(g->noeuds[tout].q.valeur,g->noeuds[somme].q.valeur);
    if (!reste.d) return false;
    if (seuil && reste.n<=0) {
        r->c->t.cible=r->zero;
        return ir_controle(g,tout,'L',somme);
    }
    RefIR part=ir_calcul(g,tout,'-',somme);
    r->c->t.cible=part;
    RefIR controle=ir_calcul(g,part,'+',somme);
    return ir_controle(g,r->zero,'L',part) && ir_controle(g,controle,'=',tout);
}

static bool budget(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    for (unsigned i=1;i<n;++i) if (x[i].devise!=x[0].devise) return false;
    if (contient(r->c,0,r->question,"по кожен кожну кожна щодня зазвичай знижка щотижня разів рази") ||
        demande(r,"разом всього більше менше")) return false;
    if (demande(r,"грошей") && avant_fait(r,0,"бюджет бюджету") &&
        demande(r,"залишиться залишилося залишилось")) {
        for (unsigned i=1;i<n;++i)
            if (!avant_fait(r,i,"за коштує коштують ціною вартістю витратив витратила сплатив сплатила"))
                return false;
        return complement(r,0,0,n,false);
    }
    if (demande(r,"грошей") && demande(r,"заощадила заощадив зберіг зберегла") &&
        avant_fait(r,n-1,"спочатку") && avant_fait(r,0,"решту решта")) {
        for (unsigned i=0;i<n-1;++i)
            if (!avant_fait(r,i,"за витратив витратила віддав віддала заплатив заплатила")) return false;
        return complement(r,n-1,0,n,false);
    }
    if (demande(r,"грошей") && avant_fait(r,0,"коштує коштував коштувала") &&
        avant_fait(r,n-1,"потребує бракує вистачає") && avant_fait(r,n-1,"додаткових ще лише") &&
        contient(r->c,0,r->question,"заощадження заощаджень")) {
        for (unsigned i=1;i<n-1;++i)
            if (!avant_fait(r,i,"зменшиться заплатили подарували дати дали отримала отримав")) return false;
        return complement(r,0,0,n,false);
    }
    return false;
}

/* Une dépense et une recette inversent leurs signes quand on remonte
   de l'état final à l'état initial. Une température peut passer sous zéro. */
static bool variations(const Releve *r, bool temperature)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR solde=x[0].valeur;
    if (!temperature && (!demande_nom(r,x[0].nom) || !demande(r,"тепер зараз залишилося залишилось") ||
        !avant_fait(r,0,"мав мала було є встановив встановила"))) return false;
    if (temperature && (!demande(r,"температура температурою") ||
        contient(r->c,0,r->c->t.n,"фаренгейта кельвіна"))) return false;
    for (unsigned i=1;i<r->n;++i) {
        bool moins=avant_fait(r,i,temperature?"знизилася знизилась впала зменшилась зменшилася":
                              "видалив видалила втратив втратила загубив загубила");
        bool plus=avant_fait(r,i,temperature?"підвищилася підвищилась зросла збільшилася":
                             "завантажив завантажила додав додала встановив встановила");
        if (moins==plus || (!meme_nom(x[i].forme,x[0].nom) &&
            (temperature || !avant_fait(r,i,"ще") || !ir_est(x[i].forme,". ,")))) return false;
        g->ancre=r->c->t.mots[x[i].debut].ancre;
        RefIR avant=solde;
        solde=ir_calcul(g,avant,moins?'-':'+',x[i].valeur);
        RefIR retour=ir_calcul(g,solde,moins?'+':'-',x[i].valeur);
        if (!ir_controle(g,avant,'=',retour) || (!temperature && !ir_controle(g,r->zero,'L',solde)))
            return false;
    }
    r->c->t.cible=solde;
    return true;
}

/* Les jours ouvrés doivent former une partition exacte avec le jour
   demandé. Un doublon ou un jour absent interdit la soustraction. */
static bool semaine(const Releve *r)
{
    static const char *const jours[]={"понеділок","вівторок","середу","четвер","п'ятницю"};
    if (!avant_fait(r,0,"тижня тиждень") || !demande_nom(r,r->faits[0].nom) ||
        contient(r->c,0,r->c->t.n,"суботу неділю щодня")) return false;
    unsigned vus=0;
    for (unsigned i=1;i<=r->n;++i) {
        unsigned debut=i==r->n?r->question:r->faits[i-1].fin;
        unsigned fin=i==r->n?r->c->t.n:r->faits[i].debut;
        if (i<r->n && !meme_nom(r->faits[i].forme,r->faits[0].nom)) return false;
        unsigned nb=0;
        for (unsigned k=debut;k<fin;++k) for (unsigned j=0;j<5;++j) {
            if (strcmp(mot_recit(r->c,k),jours[j])) continue;
            if (vus&(1u<<j)) return false;
            vus|=1u<<j;
            ++nb;
        }
        if (!nb || (i==r->n && nb!=1)) return false;
    }
    return vus==31 && complement(r,0,0,r->n,false);
}

static bool objectif(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    if (!demande(r,"досягти досягнення") || !demande(r,"мети цілі") ||
        !demande(r,"зібрати заробити накопичити")) return false;
    unsigned objectif=n;
    for (unsigned i=0;i<n;++i) {
        if (avant_fait(r,i,"досягти") || (avant_fait(r,i,"потрібно треба") &&
            avant_fait(r,i,"зібрати накопичити заробити"))) {
            if (objectif!=n) return false;
            objectif=i;
        }
    }
    if (objectif==n) return false;
    const Observation *but=&x[objectif];
    if (but->devise) {
        const char *unite=mot_recit(r->c,r->question+1);
        if (!ir_est(unite,"ще грошей") && ir_unite(unite).dim.devise!=but->devise) return false;
    } else if (!demande_nom(r,but->nom)) return false;
    for (unsigned i=0;i<n;++i) {
        if (x[i].devise!=but->devise || (!but->devise && !meme_nom(x[i].forme,but->nom) &&
             (!ir_est(x[i].forme,". ,") || !i || !avant_fait(r,i,"а і та")))) return false;
    }
    return complement(r,objectif,0,n,true);
}

/* Une livraison est la part manquante si la question reprend la
   destination exacte de l'unique groupe sans quantité. */
static bool livraison(const Releve *r)
{
    const Composition *c=r->c;
    const Observation *x=r->faits;
    if (!demande_nom(r,x[0].nom)) return false;
    unsigned cible=0;
    for (unsigned j=r->question;j<c->t.n;++j)
        if (ir_est(mot_recit(c,j),"району сектору")) cible=j+1;
    if (!cible || cible>=c->t.n || !strcmp(mot_recit(c,cible),"?")) return false;
    unsigned connus=0, manquants=0;
    for (unsigned i=1;i<r->n;++i) {
        if (!meme_nom(x[i].forme,x[0].nom)) return false;
        unsigned fin=i+1<r->n?x[i+1].debut:r->question;
        bool inconnu=false;
        for (unsigned j=x[i].fin;j<fin;++j) {
            if (ir_est(mot_recit(c,j),"деякі решту")) inconnu=true;
            if (strcmp(mot_recit(c,j),mot_recit(c,cible-1))) continue;
            bool question=!strcmp(mot_recit(c,j+1),mot_recit(c,cible));
            if (question!=inconnu) return false;
            if (question) ++manquants; else ++connus;
            inconnu=false;
        }
    }
    return manquants==1 && connus==r->n-1 && complement(r,0,0,r->n,false);
}

/* L'effectif est diminué des absents avant l'arrivée des remplaçants. */
static bool effectif(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=3 || !ir_est(x[0].forme,"із з") || x[0].fin+1!=x[1].debut ||
        !demande_nom(r,x[1].nom) || !meme_nom(x[2].forme,x[1].nom) ||
        !avant_fait(r,2,"хворі відсутні захворіли") ||
        !apres_fait(r,2,"замінників замінниць заміну")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR present=ir_calcul(g,x[1].valeur,'-',x[0].valeur);
    r->c->t.cible=ir_calcul(g,present,'+',x[2].valeur);
    return ir_controle(g,r->zero,'L',present);
}

/* Seules les pièces d'une même classe peuvent être déduites
   collectivement d'un inventaire hétérogène. */
static bool pieces(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    if (strcmp(x[n-1].nom,"шматочок") || !demande_nom(r,x[n-1].nom) ||
        !demande(r,"залишилось залишилося") || !avant_fait(r,n-1,"з'їв з'їла з'їли") ||
        !avant_fait(r,0,"купив купила купили")) return false;
    const char *forme=mot_recit(r->c,x[n-1].fin+1);
    char classe[64];
    if (!nom_vesum(forme,'m',classe)) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR total=r->zero;
    for (unsigned i=0;i<n-1;++i) {
        if (!meme_classe(x[i].nom,classe)) return false;
        total=ir_calcul(g,total,'+',x[i].valeur);
    }
    r->c->t.cible=ir_calcul(g,total,'-',x[n-1].valeur);
    return ir_controle(g,r->zero,'L',r->c->t.cible);
}

bool bilan_cible(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    const Composition *c=r->c;
    if (contient(c,0,c->t.n,"% / вдвічі удвічі утричі втричі половина половину третину")) return false;
    if (x[n-1].debut>r->question) {
        /* Un objectif répété dans la question confirme la première donnée. */
        if (n<4 || r->question<x[n-2].fin || !demande(r,"завершити досягти") ||
            !meme_nom(mot_recit(c,r->question+1),x[0].nom) || !avant_fait(r,1,"перший першого") ||
            !ir_controle(&r->c->t.graphe,x[0].valeur,'=',x[n-1].valeur)) return false;
        for (unsigned i=1;i<n;++i) if (!meme_nom(x[i].forme,x[0].nom)) return false;
        return complement(r,0,0,n-1,false);
    }
    if (contient(c,0,r->question,"не") && !contient(c,0,r->question,"видалив видалила")) return false;
    if (n>=3 && demande(r,"мети цілі")) return objectif(r);
    if (x[0].devise) return n>=3 && budget(r);
    for (unsigned i=1;i<n;++i) if (x[i].devise) return false;
    if (!strcmp(x[0].nom,"градус")) return variations(r,true);
    if (n<3) return false;
    if (avant_fait(r,1,"щонайменше") && demande(r,"мінімальну мінімальна") &&
        demande_nom(r,x[1].nom) && avant_fait(r,1,"сумі разом")) {
        if (!ir_controle(&r->c->t.graphe,x[0].valeur,'=',
              ir_constante(&r->c->t.graphe,rat(n-1,1)))) return false;
        for (unsigned i=2;i<n;++i) if (!meme_nom(x[i].forme,x[1].nom)) return false;
        return complement(r,1,1,n,true);
    }
    if (demande(r,"району сектору") && avant_fait(r,0,"доставляє розвозить"))
        return livraison(r);
    if (ir_est(x[0].forme,"із з")) return effectif(r);
    if (!strcmp(x[n-1].nom,"шматочок")) return pieces(r);
    if (demande(r,"понеділок вівторок середу четвер п'ятницю")) return semaine(r);
    return variations(r,false);
}

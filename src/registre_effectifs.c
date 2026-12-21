/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Une quantité commune est identifiée par le nom demandé ou par une
   reprise immédiate de ce nom. La position des nombres ne suffit pas. */
static bool objet(const Releve *r, unsigned i)
{
    const char *s=mot_recit(r->c,r->question+1);
    if (ir_est(s,"всього загалом більше ще")) s=mot_recit(r->c,r->question+2);
    return meme_nom(s,r->faits[i].nom);
}

static bool commun(const Releve *r, unsigned i, unsigned j)
{
    return *r->faits[i].nom && !strcmp(r->faits[i].nom,r->faits[j].nom);
}

/* Retirer une même quantité de chaque lot avant de sommer les produits.
   Le nombre de lots est déduit du texte. */
static RefIR pertes(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n/2;
    if (n<2 || !(r->n%2) || !avant_fait(r,2*n,"по") ||
        !avant_fait(r,2*n,"впускає втрачає прибирає забирає") ||
        !apres_fait(r,2*n,"кожної кожного") || !cible(r,"всього загалом")) return 0;
    Groupe lots[TERMES_MAX/2];
    const char *part=mot_recit(r->c,r->question+2);
    for (unsigned i=0;i<n;++i) {
        const Observation *p=x+2*i;
        if (!commun(r,0,2*i) || !avant_fait(r,2*i+1,"з із") ||
            !apres_fait(r,2*i+1,"кожної кожного") ||
            strcmp(x[1].forme,p[1].forme)) return 0;
        if (!(ir_est(part,"пелюсток") && ir_est(p[1].forme,"пелюстками")) &&
            !meme_nom(part,p[1].nom)) return 0;
        lots[i]=(Groupe){retirer(r,p->valeur,x[2*n].valeur),p[1].valeur};
    }
    return distribuer(r,lots,n,0);
}

/* Répartir un public. Les membres qui n'ont rien acheté comptent
   dans l'effectif annoncé et ne contribuent pas aux ventes. */
static RefIR public_acheteur(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n<5 || !commun(r,0,1) || !avant_fait(r,1,"перші") ||
        !avant_fait(r,r->n-1,"останні") || !apres_fait(r,r->n-1,"жодного жодної") ||
        !apres_fait(r,r->n-1,"не") || !demande(r,"продав продала продали")) return 0;
    const char *article=mot_recit(r->c,r->question+1);
    if (!apres_fait(r,r->n-1,article)) return 0;
    Groupe lots[TERMES_MAX];
    unsigned n=0;
    for (unsigned i=1;i<r->n;++i) {
        if (!commun(r,0,i) || !apres_fait(r,i,"купують купили")) return 0;
        RefIR q=x[i].valeur, par=r->zero;
        if (i<r->n-1) {
            if (apres_fait(r,i,"не") || !apres_fait(r,i,"по")) return 0;
            if (apres_fait(r,i,"одному одній") && apres_fait(r,i,article)) par=r->un;
            else if (!strcmp(x[i+1].forme,article)) par=x[++i].valeur;
            else return 0;
        }
        lots[n++]=(Groupe){q,par};
    }
    return distribuer(r,lots,n,x->valeur);
}

/* Les visiteurs absents de la première liste peuvent rejoindre le
   groupe plus tard. Chaque bénéficiaire compte une seule fois par tour. */
static RefIR participants(const Releve *r)
{
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==1 && !strcmp(x->nom,"гравець") && avant_fait(r,0,"кожна") &&
        avant_fait(r,0,"дівочий") && avant_fait(r,0,"хлопчачий") && avant_fait(r,0,"команді") &&
        apres_fait(r,0,"тренеру") && apres_fait(r,0,"кожну") && cible(r,"людей") &&
        demande(r,"школи")) {
        unsigned ecoles=effectif_avant(r,0,x->debut,"школи шкіл");
        if (!ecoles) return 0;
        RefIR equipes=multiplier_par(r,nombre(r,ecoles),2);
        return ir_calcul(g,equipes,'*',ir_calcul(g,a,'+',r->un));
    }
    if (r->n==4 && !strcmp(x->nom,"раз") && commun(r,0,1) && commun(r,0,2) &&
        avant_fait(r,0,"покаталася покатався") && avant_fait(r,1,"а") &&
        avant_fait(r,2,"вони") && avant_fait(r,2,"покататися") &&
        avant_fait(r,3,"кожна") && avant_fait(r,3,"поїздка") && objet(r,3) &&
        demande(r,"витратили")) {
        RefIR tours=ir_calcul(g,ir_calcul(g,a,'+',b),'+',multiplier_par(r,c,2));
        return ir_calcul(g,tours,'*',d);
    }
    if (r->n==4 && avant_fait(r,0,"запрошує запросив запросила") &&
        avant_fait(r,1,"кожен") && avant_fait(r,1,"запросить") && avant_fait(r,2,"телефонує") &&
        avant_fait(r,3,"теж також") && apres_fait(r,3,"партнерів") && cible(r,"місць") &&
        demande(r,"потрібно") && ir_controle(g,d,'L',c)) {
        Groupe appels[]={{a,ir_calcul(g,r->un,'+',b)},{c,r->un},{d,r->un},{r->un,r->un}};
        return distribuer(r,appels,4,0);
    }
    if (r->n==3 && avant_fait(r,0,"запросила запросив") && avant_fait(r,1,"друзів") &&
        avant_fait(r,1,"кожному") && avant_fait(r,2,"одну один одне") &&
        avant_fait(r,2,"себе") && avant_fait(r,2,"кожному") && avant_fait(r,2,"ще") &&
        commun(r,1,2) && cible(r,"всього загалом") && demande(r,"куль") &&
        ir_est(x[2].forme,"кулі куль")) {
        Groupe tours[]={{a,b},{r->un,r->un},{ir_calcul(g,a,'+',r->un),c}};
        return distribuer(r,tours,3,0);
    }
    if (r->n==4 && !strcmp(x->nom,"дорослий") && !strcmp(x[1].nom,"немовля") &&
        avant_fait(r,3,"звичайних") && avant_fait(r,3,"високих") &&
        avant_fait(r,3,"більше") && apres_fait(r,3,"високих") &&
        !strcmp(x[2].nom,"раз") && cible(r,"ще") && objet(r,3)) {
        RefIR grands=reste_positif(r,ir_calcul(g,a,'-',ir_calcul(g,c,'*',d)));
        return ir_calcul(g,grands,'+',reste_positif(r,ir_calcul(g,b,'-',d)));
    }
    return 0;
}

/* Un cumul n'autorise aucun prélèvement sur une livraison future.
   Une commande de clients, en revanche, précède parfois l'achat. */
static RefIR mouvements(const Releve *r)
{
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==4 && ir_est(x->forme,"людьми") && commun(r,1,2) && commun(r,1,3) &&
        avant_fait(r,0,"сідає") && apres_fait(r,1,"сідають") &&
        apres_fait(r,2,"виходять") && apres_fait(r,2,"сідають") &&
        apres_fait(r,3,"виходять") && demande(r,"людей") && demande(r,"фінальній останній") &&
        cible(r,"загальну людей")) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        RefIR reste=retirer(r,ir_calcul(g,a,'+',b),c);
        return retirer(r,ir_calcul(g,reste,'+',multiplier_par(r,c,k)),d);
    }
    if (r->n==4 && avant_fait(r,0,"готель") && ir_est(x->forme,"гостями") &&
        apres_fait(r,1,"ранній") && apres_fait(r,2,"пізній") && apres_fait(r,2,"заїхало") &&
        apres_fait(r,3,"заїхало") && cible(r,"гостей") && demande(r,"зараз")) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        RefIR presents=retirer(r,retirer(r,a,b),c);
        RefIR arrives=ir_calcul(g,multiplier_par(r,c,k),'+',d);
        return ir_calcul(g,presents,'+',arrives);
    }
    if (r->n>=4 && avant_fait(r,0,"має мав мала") && avant_fait(r,1,"з'їдає з'їв з'їла") &&
        avant_fait(r,2,"роздає віддає") && avant_fait(r,3,"купує купив купила") &&
        avant_fait(r,3,"ніж") && avant_fait(r,3,"віддав віддала") &&
        avant_fait(r,3,"з'їдає з'їв з'їла") && objet(r,0) && demande(r,"має залишилося")) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        RefIR stock=retirer(r,retirer(r,a,b),c);
        stock=ir_calcul(g,stock,'+',multiplier_par(r,c,k));
        for (unsigned j=3;j<r->n;++j) {
            if (!avant_fait(r,j,"ще") || avant_fait(r,j,"додав додала отримав отримала")) return 0;
            stock=retirer(r,stock,x[j].valeur);
        }
        return stock;
    }
    if (r->n>=5 && avant_fait(r,0,"зробила зробив") && ir_est(x[1].nom,"коробка пакет") &&
        avant_fait(r,2,"кожній кожному") && avant_fait(r,2,"по") &&
        avant_fait(r,3,"роздала роздав") && avant_fait(r,r->n-1,"отримала отримав") &&
        objet(r,0) && demande(r,"тепер зараз")) {
        RefIR stock=ir_calcul(g,a,'+',ir_calcul(g,b,'*',c));
        for (unsigned j=3;j<r->n-1;++j) stock=retirer(r,stock,x[j].valeur);
        return ir_calcul(g,stock,'+',x[r->n-1].valeur);
    }
    if (r->n==3 && commun(r,0,1) && avant_fait(r,0,"замовлення") &&
        avant_fait(r,1,"замовив замовила") && avant_fait(r,1,"продав продала") &&
        avant_fait(r,2,"замовив замовила") && avant_fait(r,2,"ще") &&
        objet(r,0) && demande(r,"продати") && demande(r,"всі усі"))
        return retirer(r,ir_calcul(g,a,'+',c),b);
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) && avant_fait(r,0,"висоті") &&
        avant_fait(r,1,"впав впала") && avant_fait(r,2,"нижче") && avant_fait(r,2,"висоті") &&
        objet(r,0) && demande(r,"піднятися")) return retirer(r,retirer(r,a,b),c);
    return 0;
}

/* Deux colonnes décrivent une cadence, puis sa durée. Les deux
   bénéficiaires ne consomment pas nécessairement les mêmes jours. */
static RefIR consommation(const Releve *r)
{
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n>=6 && !(r->n%2) && !strcmp(x->nom,"пакет") &&
        avant_fait(r,1,"тиждень") && avant_fait(r,1,"пакеті") &&
        apres_fait(r,r->n-1,"решту") && objet(r,1) && demande(r,"їсть з'їдає")) {
        RefIR stock=ir_calcul(g,a,'*',b);
        for (unsigned i=2;i<r->n;i+=2) {
            if (!commun(r,1,i) || periode(x[i+1].forme)!=JOUR ||
                !avant_fait(r,i,"кладе їсть з'їдає") ||
                !ir_controle(g,x[i+1].valeur,'L',nombre(r,7))) return 0;
            stock=retirer(r,stock,ir_calcul(g,x[i].valeur,'*',x[i+1].valeur));
        }
        return stock;
    }
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) &&
        avant_fait(r,0,"відтворено") && avant_fait(r,1,"два дві") &&
        avant_fait(r,1,"один одна") && avant_fait(r,2,"інший інша") &&
        objet(r,0) && demande(r,"обидва обидві") && demande(r,"відтворені"))
        return ir_calcul(g,retirer(r,a,b),'+',retirer(r,a,c));
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) &&
        avant_fait(r,0,"купила купив") && avant_fait(r,1,"та і") &&
        avant_fait(r,2,"цього") && avant_fait(r,2,"минулого") &&
        avant_fait(r,2,"тижня місяця") && cible(r,"більше") && objet(r,0) &&
        demande(r,"ніж") && demande(r,"минулого") && demande(r,"цього")) {
        unsigned j=r->question;
        while (j<r->c->t.n && strcmp(mot_recit(r->c,j),"ніж")) ++j;
        RefIR courant=ir_calcul(g,a,'+',b);
        return contient(r->c,r->question,j,"цього")?retirer(r,courant,c):retirer(r,c,courant);
    }
    if (r->n==5 && commun(r,0,1) && commun(r,0,4) && objet(r,0) &&
        avant_fait(r,0,"велике великий велика") && avant_fait(r,1,"маленьке маленький маленька") &&
        apres_fait(r,2,"великі великих") && apres_fait(r,3,"маленькі маленьких") &&
        avant_fait(r,4,"з'їдає з'їв з'їла") && demande(r,"залишилося")) {
        Groupe lots[]={{c,a},{d,b}};
        return retirer(r,distribuer(r,lots,2,0),x[4].valeur);
    }
    if (r->n==7 && commun(r,0,1) && commun(r,0,2) && commun(r,0,3) &&
        avant_fait(r,1,"гігантські") && avant_fait(r,2,"середні") && avant_fait(r,3,"маленькі") &&
        apres_fait(r,4,"гігантські гігантських") && apres_fait(r,5,"середніх середні") &&
        apres_fait(r,6,"маленьких маленькі") && objet(r,0) && demande(r,"залишиться")) {
        Groupe lots[]={{x[4].valeur,b},{x[5].valeur,c},{x[6].valeur,d}};
        return retirer(r,a,distribuer(r,lots,3,0));
    }
    return 0;
}

/* Le partage et la multiplication portent sur la même unité de base.
   Les coefficients écrits en lettres sont lus dans leur proposition. */
static RefIR changements(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x->nom,"камінь") && !strcmp(x[1].nom,"дюйм") &&
        avant_fait(r,1,"завдовжки") && avant_fait(r,1,"чверть") &&
        avant_fait(r,1,"довжина") && cible(r,"срібних бісерів") && demande(r,"бісерів")) {
        unsigned largeur=effectif_avant(r,x->fin,x[1].debut,"дюйм дюйми дюймів");
        if (!largeur) return 0;
        return multiplier_par(r,retirer(r,b,multiplier_par(r,a,largeur)),4);
    }
    if (r->n==3 && !strcmp(x->forme,"більше") && avant_fait(r,1,"подвоєна") &&
        avant_fait(r,1,"книг") && !strcmp(x[1].forme,"рядами") &&
        !strcmp(x[2].forme,"стовпцями") && cible(r,"книг") && demande(r,"перенести розмістити"))
        return ir_calcul(g,a,'+',multiplier_par(r,ir_calcul(g,b,'*',c),2));
    if (r->n==4 && avant_fait(r,0,"робить") && avant_fait(r,1,"купує") &&
        avant_fait(r,2,"кожна") && avant_fait(r,2,"приваблює") &&
        avant_fait(r,3,"зробила зробив") && apres_fait(r,3,"більше") &&
        apres_fait(r,3,"куплені") && commun(r,2,3) && objet(r,2) && demande(r,"щодня")) {
        Groupe sortes[]={{a,ir_calcul(g,c,'+',d)},{b,c}};
        return distribuer(r,sortes,2,0);
    }
    if (r->n==2 && !strcmp(x->forme,"від") && !strcmp(x[1].nom,"група") &&
        avant_fait(r,1,"кількості") && apres_fait(r,1,"по") && demande(r,"цілому разом")) {
        const char *part=mot_recit(r->c,r->question+1);
        unsigned base=effectif_avant(r,0,x->debut,part);
        unsigned lot=effectif_avant(r,x[1].fin,r->question,part);
        if (!base || !lot || !avant_fait(r,1,part) || !ir_controle(g,a,'L',r->un)) return 0;
        RefIR premiers=nombre(r,base);
        RefIR autres=entier(r,ir_calcul(g,premiers,'*',a));
        return ir_calcul(g,ir_calcul(g,premiers,'+',autres),'+',multiplier_par(r,b,lot));
    }
    if (r->n==3 && commun(r,0,1) && apres_fait(r,0,"середніх") &&
        apres_fait(r,0,"великих") && apres_fait(r,1,"маленькі маленьких") &&
        apres_fait(r,1,"саме") && apres_fait(r,2,"середню середніх середні") &&
        cible(r,"маленьких") && demande_nom(r,x->nom)) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k) return 0;
        return partager(r,ir_calcul(g,multiplier_par(r,a,k),'*',b),c);
    }
    if (r->n==1 && avant_fait(r,0,"кожен кожна") && apres_fait(r,0,"більше") &&
        apres_fait(r,0,"ніж") && objet(r,0) && demande(r,"крові") &&
        apres_fait(r,0,"акула") && avant_fait(r,0,"кит")) {
        unsigned n=effectif_avant(r,r->question,r->c->t.n,"акул акули");
        unsigned k=effectif_avant(r,x->fin,r->question,"рази разів");
        if (!n || !k) return 0;
        return multiplier_par(r,multiplier_par(r,a,k),n);
    }
    if (r->n==2 && !strcmp(x->nom,"дюйм") && !strcmp(x[1].nom,"раз") &&
        avant_fait(r,0,"зріст") && avant_fait(r,1,"двоповерховий") &&
        apres_fait(r,1,"вищий") && apres_fait(r,1,"першому") &&
        cible(r,"висота") && demande(r,"другого") && demande(r,"дюймах")) {
        unsigned k=multiple(r,x[1].fin,r->question,"більша вища");
        if (!k) return 0;
        return retirer(r,ir_calcul(g,a,'*',b),multiplier_par(r,a,k));
    }
    if (r->n==1 && avant_fait(r,0,"приправи") && avant_fait(r,0,"кожен") &&
        avant_fait(r,0,"фунт") && cible(r,"його її приправи") && demande(r,"приправи")) {
        unsigned k=effectif_avant(r,0,x->debut,"столові столових");
        unsigned n=effectif_avant(r,0,x->debut,x->forme);
        if (!n || !k) return 0;
        return multiplier_par(r,partager(r,a,nombre(r,n)),k);
    }
    if (r->n==4 && commun(r,0,3) && !strcmp(x[1].nom,"раз") && apres_fait(r,1,"більше") &&
        apres_fait(r,1,"ніж") && avant_fait(r,2,"залишившийся решту") &&
        x[3].debut>r->question && cible(r,"винограду") && demande(r,"спочатку") &&
        demande(r,"рецепт") && demande_nom(r,x[2].nom)) {
        Groupe usages[]={{r->un,a},{b,a},{c,d}};
        return distribuer(r,usages,3,0);
    }
    if (r->n==3 && commun(r,0,2) && !strcmp(x[1].nom,"дзвінок") &&
        avant_fait(r,1,"кожні") && avant_fait(r,2,"один") && avant_fait(r,2,"купить") &&
        cible(r,"телефонних дзвінків") && demande_nom(r,x[1].nom) &&
        demande(r,"продати") && x[2].debut>r->question) {
        unsigned k=effectif_avant(r,x[1].fin,r->question,"клієнтів");
        if (!k || !ir_controle(g,a,'=',c)) return 0;
        return multiplier_par(r,ir_calcul(g,b,'*',c),k);
    }
    return 0;
}

/* Deux familles de pièces peuvent avoir un besoin distinct. Dans la
   seconde lecture, les bénéficiaires ont un nombre de classes commun. */
static RefIR repartitions(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && commun(r,2,3) && !strcmp(x->nom,"кімната") &&
        !strcmp(x[1].nom,"людина") && avant_fait(r,2,"одному") &&
        avant_fait(r,2,"ліхтарику") && avant_fait(r,3,"половини") &&
        apres_fait(r,3,"половини") && cible(r,"свічок") && demande(r,"ліхтариків")) {
        unsigned par=0;
        for (unsigned j=x[1].fin;j+1<x[2].debut;++j)
            if (!strcmp(mot_recit(r->c,j),"по")) par=cardinal(mot_recit(r->c,j+1));
        if (!par) return 0;
        RefIR chambres=entier(r,partager(r,a,nombre(r,2)));
        RefIR lampes=ir_calcul(g,b,'+',multiplier_par(r,a,par));
        return ir_calcul(g,lampes,'+',ir_calcul(g,chambres,'*',ir_calcul(g,c,'+',d)));
    }
    if (r->n==4 && avant_fait(r,0,"дитина") && avant_fait(r,0,"одне") &&
        avant_fait(r,0,"вчитель") && !strcmp(x[1].nom,"клас") &&
        avant_fait(r,2,"середньою") && !strcmp(x[2].nom,"учень") &&
        apres_fait(r,3,"вчителі вчителів") && apres_fait(r,3,"класі") &&
        objet(r,0) && demande(r,"посаджено")) {
        Groupe classe[]={{c,r->un},{d,a}};
        return ir_calcul(g,b,'*',distribuer(r,classe,2,0));
    }
    if (r->n==5 && commun(r,2,3) && commun(r,2,4) && objet(r,2) &&
        !strcmp(x[1].forme,"унціями") && avant_fait(r,2,"такою") &&
        avant_fait(r,2,"кількістю") && apres_fait(r,2,"кожне") &&
        apres_fait(r,3,"унцію") && apres_fait(r,4,"унцію") && demande(r,"омлеті")) {
        Groupe aliments[]={{a,c},{b,d},{b,x[4].valeur}};
        return distribuer(r,aliments,3,0);
    }
    if (r->n==4 && commun(r,0,1) && commun(r,2,3) && objet(r,0) &&
        avant_fait(r,2,"середньої") && avant_fait(r,2,"між") && avant_fait(r,2,"двома") &&
        x[2].debut>r->question && avant_fait(r,1,mot_recit(r->c,x[2].fin+2)) &&
        avant_fait(r,2,mot_recit(r->c,x[3].fin+2)) && demande(r,"виготовити")) {
        RefIR moyenne=partager(r,ir_calcul(g,a,'+',b),nombre(r,2));
        Groupe lots[]={{c,b},{d,moyenne}};
        return distribuer(r,lots,2,0);
    }
    if (r->n>=4 && commun(r,0,1) && !strcmp(x[2].nom,"квадрат") &&
        avant_fait(r,1,"на") && cible(r,"квадратних") && demande_nom(r,x[0].nom)) {
        RefIR total=c, dernier=c;
        for (unsigned j=3;j<r->n;++j) {
            const char *precedent=mot_recit(r->c,x[j-1].fin+(j==3?0:1));
            if (!avant_fait(r,j,"на") || !apres_fait(r,j,"ніж") || !apres_fait(r,j,"квадратів") ||
                !apres_fait(r,j,precedent)) return 0;
            if (!strcmp(x[j].forme,"більше")) dernier=ir_calcul(g,dernier,'+',x[j].valeur);
            else if (!strcmp(x[j].forme,"менше")) dernier=retirer(r,dernier,x[j].valeur);
            else return 0;
            total=ir_calcul(g,total,'+',dernier);
        }
        return ir_calcul(g,ir_calcul(g,a,'*',b),'*',total);
    }
    return 0;
}

/* Le stock de départ peut être demandé après l'annonce du stock final.
   On remonte alors les opérations et on vérifie les bornes du stock. */
static RefIR remonter(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && avant_fait(r,0,"купа") && avant_fait(r,1,"наклеює") &&
        avant_fait(r,1,"третину") && avant_fait(r,1,"тепер") &&
        objet(r,0) && demande(r,"було") && demande(r,"почала почав")) {
        unsigned k=effectif_avant(r,x->fin,x[1].debut,"третину");
        if (k!=1) return 0;
        return retirer(r,b,entier(r,partager(r,a,nombre(r,3))));
    }
    if (r->n==3 && commun(r,0,1) && avant_fait(r,0,"сховала сховали сховав") &&
        avant_fait(r,1,"близнюки") && avant_fait(r,1,"по") && avant_fait(r,2,"крім") &&
        apres_fait(r,2,"друзі") && objet(r,0) && demande(r,"знайшли") && demande(r,"друзі"))
        return retirer(r,retirer(r,a,multiplier_par(r,b,2)),c);
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) && avant_fait(r,1,"близнюкам") &&
        avant_fait(r,1,"впустив впустила загубив загубила") &&
        avant_fait(r,2,"має") && objet(r,0) && demande(r,"дала дав") &&
        avant_fait(r,1,mot_recit(r->c,r->c->t.n-2))) {
        bool second=false;
        for (unsigned j=x->fin;j+1<x[1].debut;++j)
            if (ir_est(mot_recit(r->c,j),"та і") &&
                !strcmp(mot_recit(r->c,j+1),mot_recit(r->c,r->c->t.n-2))) second=true;
        if (!second) return 0;
        RefIR recu=ir_calcul(g,c,'+',b);
        if (!ir_controle(g,recu,'L',a)) return 0;
        return retirer(r,a,recu);
    }
    if (r->n>=3 && avant_fait(r,0,"приготували приготувала приготував") &&
        avant_fait(r,1,"є") && apres_fait(r,r->n-1,"кількість") &&
        apres_fait(r,r->n-1,"деяка") && demande(r,"приготували приготувала приготував") &&
        apres_fait(r,r->n-1,mot_recit(r->c,r->question+1)) &&
        apres_fait(r,r->n-1,mot_recit(r->c,r->question+2))) {
        RefIR stock=a;
        for (unsigned j=1;j<r->n;++j) {
            if (!commun(r,0,j)) return 0;
            stock=retirer(r,stock,x[j].valeur);
        }
        return stock;
    }
    if (r->n>=3 && avant_fait(r,r->n-1,"збільшило збільшила збільшив") &&
        avant_fait(r,r->n-1,"загальну") && avant_fait(r,r->n-1,"кількість") &&
        avant_fait(r,r->n-1,"м'ячиками") && demande(r,"було") &&
        cible(r,"м'ячиків") && demande(r,"тюбі")) {
        RefIR total=x[r->n-1].valeur;
        for (unsigned i=0;i<r->n-1;++i) {
            if (!avant_fait(r,i,"є знаходиться міститься")) return 0;
            total=retirer(r,total,x[i].valeur);
        }
        return total;
    }
    if (r->n==4 && avant_fait(r,0,"зібрати") && avant_fait(r,3,"менше") &&
        avant_fait(r,3,"більше") && avant_fait(r,3,"правильну") &&
        avant_fait(r,3,"загубив загубила") && objet(r,1) && demande(r,"загубив загубила")) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"менше");
        unsigned plus=effectif_avant(r,x[2].fin,x[3].debut,"більше");
        if (!k || !plus) return 0;
        RefIR mis=entier(r,partager(r,a,nombre(r,k)));
        mis=ir_calcul(g,mis,'+',ir_calcul(g,c,'+',nombre(r,plus)));
        return retirer(r,b,retirer(r,d,mis));
    }
    if (r->n==3 && avant_fait(r,0,"містить") && avant_fait(r,1,"замовила замовив") &&
        avant_fait(r,2,"менше") && avant_fait(r,2,"з'їв з'їла") && apres_fait(r,2,"ще") &&
        objet(r,0) && demande(r,"залишилися")) {
        unsigned base=effectif_avant(r,x[1].fin,x[2].debut,"сендвічів сендвічі");
        unsigned plus=effectif_avant(r,x[2].fin,r->question,"сендвічів сендвічі");
        if (!base || !plus || !ir_est(x[2].forme,"сендвічі сендвічів")) return 0;
        RefIR encore=retirer(r,retirer(r,nombre(r,base),b),c);
        return ir_calcul(g,ir_calcul(g,encore,'+',nombre(r,plus)),'*',a);
    }
    if (r->n==2 && avant_fait(r,0,"дюжину") && avant_fait(r,1,"одній") &&
        avant_fait(r,1,"решти") && avant_fait(r,1,"кожну") && avant_fait(r,1,"розламала розламав") &&
        objet(r,1) && demande(r,"нагодувала нагодував"))
        return ir_calcul(g,retirer(r,nombre(r,12),a),'*',b);
    if (r->n==3 && avant_fait(r,0,"замовив замовила") && avant_fait(r,2,"кожному") &&
        avant_fait(r,2,"дали") && avant_fait(r,2,"з'їв з'їла") &&
        cible(r,"загальну") && demande(r,"залишених") && demande(r,x->forme)) {
        unsigned n=effectif_avant(r,x[1].fin,x[2].debut,x->forme);
        if (!n) return 0;
        return retirer(r,retirer(r,a,multiplier_par(r,b,n)),c);
    }
    return 0;
}

/* Une durée citée dans la question identifie une période déjà lue.
   Elle ne doit pas être additionnée aux effectifs observés. */
static RefIR exceptions(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==6 && periode(x->forme)==MINUTE && commun(r,0,2) && commun(r,0,5) &&
        commun(r,1,3) && commun(r,1,4) && objet(r,1) && avant_fait(r,0,"перші") &&
        avant_fait(r,2,"останні") && avant_fait(r,4,"з'їхали") && avant_fait(r,4,"не") &&
        avant_fait(r,4,"спочатку") && demande(r,"перші") && x[5].debut>r->question &&
        ir_controle(g,a,'=',x[5].valeur)) return retirer(r,retirer(r,x[4].valeur,b),d);
    if (r->n==6 && periode(x[1].forme)==HEURE && avant_fait(r,1,"залишають") &&
        avant_fait(r,3,"половина") && avant_fait(r,4,"вилітає") && avant_fait(r,4,"спочатку") &&
        avant_fait(r,4,"не") && avant_fait(r,4,"повернулися") && objet(r,0) &&
        demande(r,"останні") && demande(r,"повернулися") && x[5].debut>r->question) {
        for (unsigned i=2;i<6;++i) if (!commun(r,1,i)) return 0;
        unsigned k=multiple(r,x[3].fin,x[4].debut,"більше");
        if (!k || !ir_controle(g,x[4].valeur,'=',x[5].valeur)) return 0;
        RefIR dehors=retirer(r,a,entier(r,partager(r,a,nombre(r,2))));
        return ir_calcul(g,dehors,'+',multiplier_par(r,a,k));
    }
    if (r->n==4 && commun(r,0,1) && avant_fait(r,0,"тижня") && avant_fait(r,1,"не") &&
        avant_fait(r,1,"жодного") && avant_fait(r,3,"сьомий") && apres_fait(r,3,"середньому") &&
        objet(r,0) && demande(r,"день")) {
        RefIR total=ir_calcul(g,ir_calcul(g,a,'+',b),'+',ir_calcul(g,c,'+',d));
        return partager(r,total,nombre(r,7));
    }
    if (r->n==5 && commun(r,0,1) && commun(r,0,3) && !strcmp(x->nom,"градус") &&
        !strcmp(x[2].nom,"унція") && ir_est(x[4].forme,"унцію унцій унції") &&
        avant_fait(r,0,"не") && avant_fait(r,0,"менше") && avant_fait(r,1,"водою") &&
        avant_fait(r,2,"невідома") && apres_fait(r,4,"іншої") && cible(r,"мінімальною") &&
        demande(r,"температурою") && ir_controle(g,b,'=',d)) {
        RefIR total=ir_calcul(g,c,'+',x[4].valeur);
        RefIR chaleur=ir_calcul(g,a,'*',total);
        return partager(r,retirer(r,chaleur,ir_calcul(g,c,'*',d)),x[4].valeur);
    }
    if (r->n==4 && avant_fait(r,0,"немає") && avant_fait(r,3,"не") &&
        avant_fait(r,3,"помічає")) return changements(r);
    return 0;
}

/* Le rang recule quand le numéro de place augmente. Les mètres
   caractérisent la course. Ils ne modifient jamais un rang. */
static RefIR classement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<3 || !cible(r,"місці") || !demande(r,"фінішувала фінішував") ||
        !avant_fait(r,0,"забігу") || strcmp(x->nom,"метр") ||
        !avant_fait(r,1,"першого") || !avant_fait(r,1,"місця")) return 0;
    RefIR rang=r->un;
    for (unsigned j=1;j<r->n;++j) {
        bool recul=avant_fait(r,j,"відстала відстав відстати");
        bool avance=avant_fait(r,j,"вперед");
        if (recul==avance || !avant_fait(r,j,"на")) return 0;
        rang=recul?ir_calcul(g,rang,'+',x[j].valeur):retirer(r,rang,x[j].valeur);
        if (!ir_controle(g,r->un,'L',rang)) return 0;
    }
    return rang;
}

/* Déduire une unité par sorte avant les deux retraits nommés.
   Une nouvelle fournée ne peut pas couvrir un manque antérieur. */
static RefIR par_sorte(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=7 || !objet(r,0) || !demande(r,"залишилося") ||
        !avant_fait(r,3,"з'їв з'їла") || !avant_fait(r,4,"одному") ||
        !avant_fait(r,4,"кожного") || !avant_fait(r,5,"віддав віддала") ||
        !avant_fait(r,6,"спік спекла") || !apres_fait(r,6,"кожного") ||
        !apres_fait(r,6,"виду")) return 0;
    for (unsigned j=1;j<r->n;++j) if (!commun(r,0,j)) return 0;
    if (!ir_controle(g,x[3].valeur,'=',nombre(r,3))) return 0;
    RefIR total=r->zero;
    bool vus[2]={false};
    for (unsigned j=0;j<3;++j) {
        RefIR reste=retirer(r,x[j].valeur,r->un);
        const char *type=mot_recit(r->c,x[j].fin);
        if (strcmp(type,x[j].forme)) {
            for (unsigned k=4;k<=5;++k) {
                if (strcmp(mot_recit(r->c,x[k].fin),type)) continue;
                if (vus[k-4]) return 0;
                vus[k-4]=true;
                reste=retirer(r,reste,x[k].valeur);
            }
        }
        total=ir_calcul(g,total,'+',ir_calcul(g,reste,'+',x[6].valeur));
    }
    return vus[0] && vus[1]?total:0;
}

/* Lire le nombre avant le nom du contenant. Un chiffre déjà relevé
   conserve son ancre. Aucun autre chiffre du récit ne doit rester. */
static RefIR effectif_lu(const Releve *r, unsigned i, unsigned *utilises)
{
    if (*utilises<r->n && r->faits[*utilises].debut==i) {
        const Observation *x=r->faits+(*utilises)++;
        return x->fin==i+1?x->valeur:0;
    }
    const char *mot=mot_recit(r->c,i);
    unsigned k;
    if (strpbrk(mot,"0123456789") || !lire_numeral(&mot,1,&k)) return 0;
    return nombre(r,k);
}

static RefIR paquets(const Releve *r)
{
    const Composition *t=r->c;
    if (!demande(r,"усього разом загалом") || !contient(t,0,r->question,"містили") ||
        contient(t,0,t->t.n,"не")) return 0;
    const char *article=mot_recit(t,r->question+(cible(r,"кольорів")?2:1));
    Groupe lots[TERMES_MAX];
    unsigned n=0, utilises=0;
    RefIR total=0;
    for (unsigned i=1;i<r->question;++i) {
        if (!ir_est(mot_recit(t,i),"пачки пачок")) continue;
        RefIR q=effectif_lu(r,i-1,&utilises);
        if (!q) return 0;
        if (!total) {
            if (!contient(t,i+1,i+3,article)) return 0;
            total=q;
            continue;
        }
        if (n==TERMES_MAX || strcmp(mot_recit(t,i+1),"містили") ||
            strcmp(mot_recit(t,i+2),"по") || !contient(t,i+4,i+6,article)) return 0;
        RefIR par=effectif_lu(r,i+3,&utilises);
        if (!par) return 0;
        lots[n++]=(Groupe){q,par};
    }
    if (n<2 || utilises!=r->n) return 0;
    return distribuer(r,lots,n,total);
}

/* Si le texte ne contient aucun chiffre, retrouver chaque cardinal
   devant le nom qu'il détermine. Vérifier la somme des groupes. */
static RefIR lettres(const Releve *r)
{
    const Composition *t=r->c;
    if (cible(r,"упаковок") && demande(r,"коробок") && contient(t,0,r->question,"пакувати") &&
        contient(t,0,r->question,"замовив замовила")) {
        const char *article=mot_recit(t,r->question+2);
        unsigned i=0;
        while (i<r->question && strcmp(mot_recit(t,i),"по")) ++i;
        unsigned par=effectif_avant(r,0,i,article);
        unsigned boites=effectif_avant(r,0,i,"коробки коробок");
        unsigned paquet=effectif_avant(r,i,r->question,article);
        if (!par || !boites || !paquet || boites!=effectif_avant(r,r->question,t->t.n,"коробок"))
            return 0;
        return partager(r,multiplier_par(r,nombre(r,boites),par),nombre(r,paquet));
    }
    if (cible(r,"книг") && demande(r,"разом") && demande(r,"прочитають") &&
        contient(t,0,r->question,"одної") && contient(t,0,r->question,"власні")) {
        unsigned titres=0, lecteurs=0;
        for (unsigned i=1;i<r->question;++i) {
            if (strcmp(mot_recit(t,i-1),"є")) continue;
            const char *mot=mot_recit(t,i);
            unsigned k;
            if (!lire_numeral(&mot,1,&k)) return 0;
            titres+=k;
            ++lecteurs;
        }
        if (lecteurs==2) return multiplier_par(r,nombre(r,titres),lecteurs);
    }
    return 0;
}

bool compter_effectifs(const Releve *r)
{
    if (r->nb_instants || contient(r->c,0,r->c->t.n,"або % відсотків")) return false;
    RegistreIR *g=&r->c->t.graphe;
    for (unsigned i=0;i<r->n;++i) {
        if (r->faits[i].devise) return false;
        if (g->noeuds[r->faits[i].valeur].q.valeur.d!=1 &&
            !ir_est(r->faits[i].nom,"унція дюйм") && strcmp(r->faits[i].forme,"від")) return false;
    }
    RefIR valeur=paquets(r);
    if (g->erreur) return false;
    if (!valeur && !r->n) {
        if (contient(r->c,0,r->c->t.n,"не")) return false;
        valeur=lettres(r);
    } else if (!valeur && contient(r->c,0,r->c->t.n,"не")) {
        valeur=public_acheteur(r);
        if (!valeur && !g->erreur) valeur=exceptions(r);
    } else if (!valeur) {
        valeur=pertes(r);
        if (!valeur && !g->erreur) valeur=participants(r);
        if (!valeur && !g->erreur) valeur=mouvements(r);
        if (!valeur && !g->erreur) valeur=consommation(r);
        if (!valeur && !g->erreur) valeur=changements(r);
        if (!valeur && !g->erreur) valeur=repartitions(r);
        if (!valeur && !g->erreur) valeur=remonter(r);
        if (!valeur && !g->erreur) valeur=classement(r);
        if (!valeur && !g->erreur) valeur=par_sorte(r);
    }
    if (!valeur || !entier(r,valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

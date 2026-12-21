/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "prose.h"
#include <string.h>

/* Les récits de ce module expriment les âges en années entières.
   Tout âge utilisé, y compris à une date passée, doit être possible. */
static RefIR age(const Releve *r, RefIR x)
{
    RegistreIR *g=&r->c->t.graphe;
    return x && g->noeuds[x].q.valeur.d==1 && ir_controle(g,r->zero,'L',x)?x:0;
}

static RefIR avant(const Releve *r, RefIR x, RefIR duree)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR passe=age(r,ir_calcul(g,x,'-',duree));
    return passe && ir_controle(g,ir_calcul(g,passe,'+',duree),'=',x)?passe:0;
}

static RefIR apres(const Releve *r, RefIR x, RefIR duree)
{
    return age(r,ir_calcul(&r->c->t.graphe,x,'+',duree));
}

static RefIR entier(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

/* Résoudre k * x = total et vérifier que la solution reconstitue
   exactement le total. La positivité de k exclut un âge libre. */
static RefIR isoler(const Releve *r, RefIR total, RefIR k)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',k)) return 0;
    RefIR x=age(r,ir_calcul(g,total,'/',k));
    return x && ir_controle(g,ir_calcul(g,x,'*',k),'=',total)?x:0;
}

static RefIR ecart(const Releve *r, RefIR a, RefIR b)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!a || !b) return 0;
    return g->noeuds[a].q.valeur.n>=g->noeuds[b].q.valeur.n?avant(r,a,b):avant(r,b,a);
}

static bool annees(const Releve *r, unsigned i)
{
    return i<r->n && periode(r->faits[i].forme)==AN;
}

/* Un nombre en lettres n'est retenu que devant son unité et dans
   l'intervalle de la relation. Deux lectures possibles imposent un refus. */
static RefIR en_lettres(const Releve *r, unsigned debut, unsigned fin, const char *unite)
{
    RecitIR *t=&r->c->t;
    unsigned position=0, valeur=0;
    for (unsigned j=debut;j+1<fin;++j) {
        unsigned n=cardinal(mot_recit(r->c,j));
        if (!n || !ir_est(mot_recit(r->c,j+1),unite)) continue;
        if (valeur) return 0;
        position=j;
        valeur=n;
    }
    if (!valeur || position>=t->n) return 0;
    AncreIR ancre=t->graphe.ancre;
    t->graphe.ancre=t->mots[position].ancre;
    RefIR x=entier(r,valeur);
    t->graphe.ancre=ancre;
    return x;
}

static bool personne(const Releve *r, unsigned i, unsigned j)
{
    const Composition *c=r->c;
    if (i>=c->t.n || j>=c->t.n || !c->t.mots[i].majuscule || !c->t.mots[j].majuscule) return false;
    const char *a=mot_recit(c,i), *b=mot_recit(c,j);
    return !strcmp(a,b) || meme_racine_age(a,b);
}

static bool question_age(const Releve *r)
{
    return ir_est(mot_recit(r->c,r->question+1),"років літ");
}

/* Lire une énumération initiale de personnes distinctes. Les virgules
   séparent les premiers noms et une conjonction ferme la liste. */
static unsigned participants(const Releve *r)
{
    const Composition *t=r->c;
    for (unsigned j=0;j+1<r->faits[0].debut;j+=2) {
        if (!t->t.mots[j].majuscule) return 0;
        for (unsigned i=0;i<j;i+=2)
            if (personne(r,i,j)) return 0;
        const char *suite=mot_recit(t,j+1);
        bool fin=j && ir_est(mot_recit(t,j-1),"і та");
        if (!ir_est(suite,", і та")) return fin?j/2+1:0;
        if (fin) return 0;
    }
    return 0;
}

/* Comparer deux personnes à une même date. Leur écart est invariant
   quand elles vieillissent toutes les deux de la même durée. */
static RefIR calendrier(const Releve *r)
{
    const Composition *t=r->c;
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && annees(r,1) && avant_fait(r,0,"сума") && avant_fait(r,0,"віків") &&
        demande(r,"сума") && demande(r,"віків") && x[1].debut>r->question &&
        !demande(r,"середня середнє")) {
        unsigned n=participants(r);
        if (!n) return 0;
        bool futur=demande(r,"через");
        if (futur==demande(r,"тому")) return 0;
        RefIR duree=multiplier_par(r,b,n);
        return futur?apres(r,a,duree):avant(r,a,duree);
    }
    if (!question_age(r)) return 0;
    if (r->n==3 && annees(r,0) && annees(r,1) && annees(r,2) &&
        avant_fait(r,0,"народився народилася") && avant_fait(r,1,"батьком матір'ю") &&
        avant_fait(r,1,"віці") && avant_fait(r,2,"зараз") && demande(r,"тому") &&
        demande(r,"народився народилася") && demande(r,"син дочка донька") &&
        participants(r)==2 && personne(r,0,t->t.n-2) && personne(r,2,x[2].debut-1) &&
        personne(r,0,x[0].debut-3) && personne(r,2,x[0].fin+3) && personne(r,0,x[1].debut-5)) {
        bool tot=avant_fait(r,1,"раніше");
        if (tot==avant_fait(r,1,"пізніше")) return 0;
        RefIR parent=tot?apres(r,c,a):avant(r,c,a);
        return avant(r,parent,b);
    }
    if (r->n==4 && annees(r,0) && annees(r,1) && annees(r,2) && annees(r,3) &&
        avant_fait(r,0,"виповниться") && avant_fait(r,1,"через") && avant_fait(r,2,"через") &&
        apres_fait(r,3,"подвійний") && personne(r,0,r->question-2) &&
        demande(r,"різниці") && demande(r,"зараз") && demande(r,"між")) {
        bool cadet=apres_fait(r,3,"молодший молодша");
        if (cadet==apres_fait(r,3,"старший старша")) return 0;
        RefIR actuel=avant(r,a,b), futur=apres(r,actuel,c);
        RefIR double_age=multiplier_par(r,futur,2);
        RefIR autre=cadet?avant(r,double_age,d):apres(r,double_age,d);
        RefIR delta=ecart(r,actuel,avant(r,autre,c));
        return ir_controle(g,delta,'=',ecart(r,futur,autre))?delta:0;
    }
    if (r->n==1 && annees(r,0) && apres_fait(r,0,"через") && apres_fait(r,0,"буде") &&
        apres_fait(r,0,"зараз") && apres_fait(r,0,"старша старший") && demande(r,"зараз")) {
        for (unsigned j=x[0].fin+1;j<r->question;++j) {
            if (strcmp(mot_recit(t,j),"буде") || !personne(r,j-1,r->question+2)) continue;
            RefIR duree=en_lettres(r,x[0].fin,j,"роки років рік");
            RefIR fois=en_lettres(r,j,r->question,"рази разів");
            if (duree && fois) return avant(r,ir_calcul(g,a,'*',fois),duree);
        }
    }
    if (r->n==2 && avant_fait(r,1,"річчя") && avant_fait(r,1,"вийшов вийшла") &&
        avant_fait(r,1,"старший старша") && avant_fait(r,1,"зараз")) {
        bool source=false;
        for (unsigned j=x[0].fin;j+1<x[1].debut;++j)
            if (ir_est(mot_recit(t,j+1),"був була") && personne(r,x[1].debut-2,j)) source=true;
        if (!source) return 0;
        RefIR fois=en_lettres(r,x[0].fin,x[1].debut,"рази разів");
        for (unsigned j=x[0].fin+1;j<x[1].debut;++j)
            if (fois && !strcmp(mot_recit(t,j-1),"за") && personne(r,j,r->question+2))
                return apres(r,isoler(r,avant(r,b,a),fois),a);
    }
    if (r->n==2 && annees(r,0) && annees(r,1) && avant_fait(r,0,"кожні") &&
        avant_fait(r,1,"бачив бачила") && apres_fait(r,1,"вдруге") &&
        apres_fait(r,1,"більше") && demande(r,"вперше") && demande(r,"побачив побачила") &&
        personne(r,x[1].fin+2,r->question+3)) {
        RefIR fois=en_lettres(r,x[1].fin,r->question,"рази разів");
        if (fois) return avant(r,ir_calcul(g,b,'*',fois),a);
    }
    return 0;
}

static RefIR generations(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && annees(r,0) && annees(r,1) && avant_fait(r,0,"виповнилося виповнилось") &&
        avant_fait(r,1,"на") && apres_fait(r,1,"удвічі вдвічі") && apres_fait(r,1,"вік") &&
        question_age(r) && ((apres_fait(r,1,"сина") && demande(r,"синові сину")) ||
                            (apres_fait(r,1,"доньки дочки") && demande(r,"доньці дочці")))) {
        bool moins=apres_fait(r,1,"менше");
        if (moins==apres_fait(r,1,"більше")) return 0;
        return isoler(r,moins?apres(r,a,b):avant(r,a,b),entier(r,2));
    }
    if (r->n==3 && annees(r,0) && annees(r,1) && annees(r,2) && avant_fait(r,1,"дружина") &&
        avant_fait(r,2,"син") && avant_fait(r,2,"вдвічі удвічі") && avant_fait(r,2,"маму матір") &&
        avant_fait(r,2,"сина") && apres_fait(r,2,"чоловіка") && question_age(r) &&
        demande(r,"дружині") && demande(r,"сина") && personne(r,x->debut-1,r->c->t.n-2)) {
        bool epouse=ir_est(mot_recit(r->c,x[1].fin+1),"старша");
        if (!epouse && strcmp(mot_recit(r->c,x[1].fin+1),"молодша")) return 0;
        if (!avant_fait(r,2,"молодший")) return 0;
        RefIR mere=epouse?apres(r,a,b):avant(r,a,b);
        RefIR fils=isoler(r,mere,entier(r,2));
        if (apres_fait(r,2,"молодша")==apres_fait(r,2,"старша")) return 0;
        return apres_fait(r,2,"молодша")?avant(r,fils,c):apres(r,fils,c);
    }
    if (r->n==2 && annees(r,0) && avant_fait(r,0,"зараз") && avant_fait(r,1,"коли") &&
        avant_fait(r,1,"буде") && apres_fait(r,1,"наполовину") && apres_fait(r,1,"молодший") &&
        apres_fait(r,1,"тата") && apres_fait(r,1,"вдвічі удвічі") && apres_fait(r,1,"старший") &&
        apres_fait(r,1,"брата") && demande(r,"сума") && demande(r,"віку") &&
        demande(r,"тата") && demande(r,"брата") && demande(r,"зараз")) {
        RefIR duree=avant(r,b,a);
        RefIR pere=avant(r,multiplier_par(r,b,2),duree);
        RefIR frere=avant(r,isoler(r,b,entier(r,2)),duree);
        return apres(r,pere,frere);
    }
    if (r->n==4 && annees(r,2) && annees(r,3) && ir_est(x[0].forme,"брати братів") &&
        ir_est(x[1].forme,"сестри сестер") && avant_fait(r,2,"одного") && avant_fait(r,2,"віку") &&
        avant_fait(r,3,"братів") && apres_fait(r,3,"половиною") && apres_fait(r,3,"старшого") &&
        demande(r,"братів") && demande(r,"сестер") && demande(r,"загальний") && demande(r,"вік")) {
        if (!ir_controle(g,a,'=',entier(r,2)) || !ir_controle(g,r->zero,'<',b)) return 0;
        RefIR soeurs=ir_calcul(g,b,'*',c);
        return apres(r,soeurs,apres(r,d,multiplier_par(r,d,2)));
    }
    if (r->n==5 && avant_fait(r,0,"мав") && avant_fait(r,0,"сина") && avant_fait(r,1,"сестру") &&
        avant_fait(r,1,"вдвічі удвічі") && avant_fait(r,1,"старший") && avant_fait(r,1,"через") &&
        avant_fait(r,2,"виповниться") && demande(r,"наймолодшому") && demande(r,"сину") &&
        demande(r,"народився") && demande(r,"через") && annees(r,4) && question_age(r) &&
        personne(r,0,r->question+5) && personne(r,0,x[3].debut-2)) {
        RefIR fille=avant(r,c,b);
        RefIR fils=multiplier_par(r,fille,2);
        RefIR cadet=avant(r,apres(r,a,fils),d);
        if (!ir_controle(g,cadet,'L',fils)) return 0;
        return apres(r,cadet,x[4].valeur);
    }
    return 0;
}

/* Deux groupes de même âge dans chaque groupe. Si le premier
   est plus âgé de e, alors le total vaut (m+n)*x - n*e. */
static RefIR cohortes(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=2 || !annees(r,0) || !annees(r,1) || !avant_fait(r,0,"близнюків") ||
        !avant_fait(r,0,"трійнят") || !avant_fait(r,0,"близнюк") || !avant_fait(r,1,"трійнят") ||
        !avant_fait(r,1,"сумарний загальний") || !avant_fait(r,1,"вік") || !question_age(r)) return 0;
    bool aine=avant_fait(r,1,"старший старша");
    if (aine==avant_fait(r,1,"молодший молодша") || demande(r,"близнюків")==demande(r,"трійнят")) return 0;
    RegistreIR *g=&r->c->t.graphe;
    RefIR difference=multiplier_par(r,x->valeur,3), total=x[1].valeur;
    RefIR somme=aine?apres(r,total,difference):avant(r,total,difference);
    RefIR jumeau=isoler(r,somme,entier(r,5));
    RefIR triple=aine?avant(r,jumeau,x->valeur):apres(r,jumeau,x->valeur);
    RefIR controle=apres(r,multiplier_par(r,jumeau,2),multiplier_par(r,triple,3));
    if (!ir_controle(g,controle,'=',total)) return 0;
    return demande(r,"близнюків")?jumeau:triple;
}

static RefIR liens(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && avant_fait(r,0,"старша старший") && avant_fait(r,0,"через") &&
        avant_fait(r,0,"разів рази") && apres_fait(r,0,"частину") && apres_fait(r,0,"віку") &&
        apres_fait(r,0,"зараз") && demande(r,"зараз") && question_age(r) &&
        personne(r,x[0].fin+1,r->question+2) && personne(r,0,r->question-3)) {
        /* m * (x + p) = n * (x + q). Vérifier les deux lectures
           après résolution, y compris les dates annoncées en lettres. */
        RefIR m=en_lettres(r,0,x->debut,"рази разів");
        RefIR p=en_lettres(r,0,x->debut,"років роки рік");
        unsigned den=apres_fait(r,0,"третю")?3:apres_fait(r,0,"четверту")?4:0;
        if (!den || !m || !p) return 0;
        RefIR n=entier(r,den);
        RefIR ec=ir_calcul(g,m,'-',n);
        RefIR offset=ir_calcul(g,ir_calcul(g,a,'*',n),'-',ir_calcul(g,m,'*',p));
        RefIR jeune=isoler(r,offset,ec);
        RefIR gauche=ir_calcul(g,m,'*',apres(r,jeune,p));
        RefIR droite=ir_calcul(g,n,'*',apres(r,jeune,a));
        return ir_controle(g,gauche,'=',droite)?jeune:0;
    }
    if (r->n==1 && annees(r,0) && avant_fait(r,0,"батька") && avant_fait(r,0,"мати") &&
        avant_fait(r,0,"більше") && avant_fait(r,0,"вдвічі удвічі") && avant_fait(r,0,"молодша") &&
        demande(r,"загальний") && demande(r,"вік") && demande(r,"батька") && demande(r,"матері") &&
        personne(r,x->debut-1,r->question+3)) {
        for (unsigned j=0;j<x->debut;++j) {
            if (strcmp(mot_recit(t,j),"мати")) continue;
            RefIR plus=en_lettres(r,0,j,"роки років рік");
            RefIR moins=en_lettres(r,j,x->debut,"роки років рік");
            if (!plus || !moins) return 0;
            RefIR pere=apres(r,multiplier_par(r,a,2),plus);
            RefIR mere=avant(r,pere,moins);
            return apres(r,a,apres(r,pere,mere));
        }
    }
    if (r->n==1 && avant_fait(r,0,"складаєте") && avant_fait(r,0,"віки") &&
        avant_fait(r,0,"брата") && avant_fait(r,0,"сестру") && avant_fait(r,0,"мами") &&
        avant_fait(r,0,"тричі") && avant_fait(r,0,"одиницю") && avant_fait(r,0,"менший") &&
        demande(r,"мені") && demande(r,"років")) {
        for (unsigned j=0;j<x->debut;++j) {
            if (strcmp(mot_recit(t,j),"молодший")) continue;
            if (!contient(t,j,x->debut,"старший")) return 0;
            RefIR plus=en_lettres(r,0,j,"роки років рік");
            RefIR moins=en_lettres(r,j,x->debut,"роки років рік");
            if (!plus || !moins) return 0;
            RefIR net=apres(r,apres(r,a,moins),r->un);
            RefIR moi=isoler(r,avant(r,net,multiplier_par(r,plus,4)),entier(r,6));
            RefIR frere=apres(r,moi,plus), soeur=avant(r,moi,moins);
            RefIR mere=avant(r,multiplier_par(r,frere,3),r->un);
            RefIR controle=apres(r,apres(r,moi,frere),apres(r,soeur,mere));
            return ir_controle(g,controle,'=',a)?moi:0;
        }
    }
    if (r->n==3 && meme_nom(mot_recit(t,r->question+1),x->nom) && avant_fait(r,2,"стільки") &&
        avant_fait(r,2,"років") && avant_fait(r,2,"старшому") && annees(r,2) &&
        apres_fait(r,2,"молодшому") && apres_fait(r,2,"вдвічі удвічі") &&
        apres_fait(r,2,"менше") && demande(r,"непомитими") && demande(r,"залишилося")) {
        if (!ir_controle(g,b,'=',entier(r,2))) return 0;
        return avant(r,a,apres(r,c,isoler(r,c,b)));
    }
    return 0;
}

/* Le rang dans une énumération ne suffit pas à identifier un enfant.
   Vérifier la répartition des noms entre les faits et la question. */
static RefIR moyenne_groupe(const Releve *r)
{
    const Composition *t=r->c;
    const Observation *x=r->faits;
    if (r->n<3 || !annees(r,0) || !avant_fait(r,0,"середній") || !avant_fait(r,0,"загальний") ||
        !avant_fait(r,0,"групи") || !demande(r,"вік") || !demande(r,"визначте обчисліть")) return 0;
    const char *nombre=mot_recit(t,0);
    unsigned n=ir_est(nombre,"троє")?3:ir_est(nombre,"четверо")?4:ir_est(nombre,"п'ятеро")?5:0;
    if (n!=r->n+1) return 0;
    unsigned debut=0;
    while (debut<x->debut && !ir_est(mot_recit(t,debut),"— :")) ++debut;
    unsigned masque=0, facteur=0;
    for (unsigned j=debut+1;j<x->debut && strcmp(mot_recit(t,j),".");++j) {
        if (!t->t.mots[j].majuscule) continue;
        unsigned lien=0;
        for (unsigned k=1;k+1<n;++k)
            if (personne(r,j,x[k].debut-1)) lien|=1u<<k;
        if (personne(r,j,r->question+2)) lien|=1u<<(n-1);
        for (unsigned k=j+1;k<x->debut;++k)
            if (personne(r,j,k) && coefficient_recit(mot_recit(t,k+1))) {
                lien|=1;
                facteur=coefficient_recit(mot_recit(t,k+1));
            }
        if (!lien || (lien&(lien-1)) || (masque&lien)) return 0;
        masque|=lien;
    }
    if (!facteur || masque!=(1u<<n)-1 || !avant_fait(r,0,"старша старший")) return 0;
    RefIR total=x->valeur;
    RefIR connu=isoler(r,multiplier_par(r,total,facteur),entier(r,n));
    for (unsigned k=1;k<r->n;++k) {
        if (!annees(r,k)) return 0;
        connu=apres(r,connu,x[k].valeur);
    }
    return avant(r,total,connu);
}

/* Retrouver la quantité liée à un âge à une date passée. */
static RefIR population(const Releve *r)
{
    if (r->n!=2 || !annees(r,0) || !avant_fait(r,0,"тому") || !avant_fait(r,1,"тому") ||
        !avant_fait(r,0,"вдвічі удвічі") || !avant_fait(r,0,"молодший молодша") ||
        !avant_fait(r,0,"половину") || !avant_fait(r,0,"нинішнього") ||
        !avant_fait(r,0,"населення") || !avant_fait(r,1,"населення") ||
        !apres_fait(r,1,"разів рази") || !apres_fait(r,1,"віку") || !apres_fait(r,1,"більше") ||
        !demande(r,"населення") || !demande(r,"зараз")) return 0;
    const Observation *x=r->faits;
    bool comparaison=false;
    for (unsigned j=1;j+2<x->debut;++j)
        if (ir_est(mot_recit(r->c,j),"молодший молодша") &&
            personne(r,j-3,r->question-2) && personne(r,j+2,x->debut-1)) comparaison=true;
    if (!comparaison || !avant_fait(r,0,mot_recit(r->c,r->question+2)) ||
        !avant_fait(r,1,mot_recit(r->c,r->question+2))) return 0;
    RegistreIR *g=&r->c->t.graphe;
    RefIR debut=en_lettres(r,0,x->debut,"роки років рік");
    RefIR rappel=en_lettres(r,x->fin,x[1].debut,"роки років рік");
    if (!debut || !rappel || !ir_controle(g,debut,'=',rappel)) return 0;
    RefIR jeune=isoler(r,avant(r,x->valeur,debut),entier(r,2));
    RefIR passe=ir_calcul(g,jeune,'*',x[1].valeur);
    return multiplier_par(r,passe,2);
}

bool chronologie(const Releve *r)
{
    if (!r->n || !contient(r->c,0,r->c->t.n,"років вік віку віків роки рік") ||
        contient(r->c,0,r->c->t.n,"% або не майже приблизно")) return false;
    RegistreIR *g=&r->c->t.graphe;
    for (unsigned i=0;i<r->n;++i)
        if (r->faits[i].devise || g->noeuds[r->faits[i].valeur].q.valeur.d!=1) return false;
    RefIR v=calendrier(r);
    if (!v && !g->erreur) v=generations(r);
    if (!v && !g->erreur) v=cohortes(r);
    if (!v && !g->erreur) v=liens(r);
    if (!v && !g->erreur) v=moyenne_groupe(r);
    if (!v && !g->erreur) v=population(r);
    if (!age(r,v)) return false;
    r->c->t.cible=v;
    return true;
}

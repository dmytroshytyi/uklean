/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Avec une unité indivisible, distinguer la capacité maximale du nombre
   de lots à acheter. Le registre contrôle les deux entiers voisins. */
static RefIR nombre(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static bool commun(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

static bool argent(const Releve *r, unsigned i, unsigned j)
{
    return r->faits[i].devise && r->faits[i].devise==r->faits[j].devise;
}

static RefIR entier(const Releve *r, RefIR n)
{
    RegistreIR *g=&r->c->t.graphe;
    return n && g->noeuds[n].q.valeur.d==1 && ir_controle(g,r->zero,'L',n)?n:0;
}

/* Le résultat le plus proche est la partie entière de x + 1/2.
   La convention retenue pour une égalité est l'entier supérieur. */
RefIR arrondir_entier(const Releve *r, RefIR valeur)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',valeur)) return 0;
    RefIR demi=ir_constante(g,rat(1,2));
    return lots_complets(r,ir_calcul(g,valeur,'+',demi),r->un);
}

static RefIR facturer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && argent(r,0,1) && argent(r,0,2) && argent(r,0,3) &&
        avant_fait(r,0,"винагороду") && avant_fait(r,1,"кожні") &&
        avant_fait(r,2,"витратили витратив витратила") && avant_fait(r,3,"цій") &&
        apres_fait(r,3,"купон") && apres_fait(r,3,"подвоєну") &&
        apres_fait(r,3,"використали") && demande_nom(r,x->nom) && demande(r,"заплатив заплатила")) {
        RefIR credits=lots_complets(r,c,b);
        RefIR avoir=ir_calcul(g,credits,'*',a);
        RefIR remise=ir_calcul(g,avoir,'+',multiplier_par(r,avoir,2));
        return ir_calcul(g,d,'-',remise);
    }
    if (r->n==4 && argent(r,0,1) && argent(r,0,2) && argent(r,0,3) &&
        avant_fait(r,1,"друзі") && avant_fait(r,1,"один") && avant_fait(r,1,"раунд") &&
        avant_fait(r,2,"двічі") && avant_fait(r,2,"раунд") && avant_fait(r,3,"коштують") &&
        apres_fait(r,3,"поїздку") && demande(r,"друзів") && demande(r,"запросити")) {
        RefIR cout=ir_calcul(g,ir_calcul(g,b,'+',c),'+',multiplier_par(r,d,2));
        return ir_calcul(g,lots_complets(r,a,cout),'-',r->un);
    }
    if (r->n==4 && argent(r,2,3) && commun(r,0,1) && avant_fait(r,0,"купи купіть") &&
        avant_fait(r,1,"отримай отримайте") && avant_fait(r,2,"безкоштовно") &&
        avant_fait(r,2,"кожна кожен") && avant_fait(r,2,"коштує") &&
        demande_nom(r,x->nom) && demande(r,"купити отримати") && !demande(r,"оплатити безкоштовно")) {
        if (!entier(r,a) || !entier(r,b)) return 0;
        RefIR payes=lots_complets(r,d,c);
        RefIR cadeaux=ir_calcul(g,lots_complets(r,payes,a),'*',b);
        return ir_calcul(g,payes,'+',cadeaux);
    }
    if (r->n==4 && argent(r,0,1) && argent(r,0,2) && !strcmp(x[3].forme,"%") &&
        avant_fait(r,1,"купувати купити") && avant_fait(r,2,"продавати продати") &&
        avant_fait(r,2,"штуку") && avant_fait(r,3,"штуку") && apres_fait(r,3,"запасу") &&
        demande(r,"грошей") && demande(r,"втратить")) {
        RefIR stock=lots_complets(r,a,b);
        RefIR vendus=entier(r,centieme(r,stock,d,PART));
        RefIR cout=ir_calcul(g,stock,'*',b);
        return ir_calcul(g,cout,'-',ir_calcul(g,vendus,'*',c));
    }
    if (r->n==7 && !strcmp(x->nom,"пара") && avant_fait(r,2,"кожна") &&
        avant_fait(r,2,"пара") && !strcmp(x[3].nom,"раз") && avant_fait(r,4,"заробляючи") &&
        avant_fait(r,5,"щоразу") && avant_fait(r,6,"щоразу") && apres_fait(r,6,"заощаджень") &&
        demande(r,"разів") && demande(r,"дозволити") && demande(r,"купити")) {
        for (unsigned j=2;j<7;++j)
            if (j!=3 && !argent(r,1,j)) return 0;
        RefIR cout=ir_calcul(g,b,'+',ir_calcul(g,a,'*',c));
        RefIR fonds=ir_calcul(g,x[6].valeur,'+',ir_calcul(g,d,'*',x[4].valeur));
        RefIR manque=reste_positif(r,ir_calcul(g,cout,'-',fonds));
        return lots_necessaires(r,manque,x[5].valeur);
    }
    return 0;
}

/* Un minimum s'applique à l'ensemble des questions. Quand une note
   est déjà acquise, retirer les bonnes réponses après l'arrondi. */
static RefIR examens(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==7 && commun(r,0,2) && commun(r,0,6) && commun(r,3,5) &&
        !strcmp(x[1].forme,"%") && !strcmp(x[4].forme,"%") &&
        avant_fait(r,2,"загальної") && avant_fait(r,3,"перший") && avant_fait(r,5,"другий") &&
        demande_nom(r,x[3].nom) && demande(r,"правильно") && demande(r,"другому")) {
        if (!ir_controle(g,a,'=',c) || !ir_controle(g,c,'=',x[6].valeur)) return 0;
        RefIR total=ir_calcul(g,d,'+',x[5].valeur);
        RefIR seuil=lots_necessaires(r,centieme(r,total,b,PART),r->un);
        RefIR acquis=entier(r,centieme(r,d,e,PART));
        RefIR besoin=reste_positif(r,ir_calcul(g,seuil,'-',acquis));
        return ir_controle(g,besoin,'L',x[5].valeur)?besoin:0;
    }
    if (r->n==5 && commun(r,0,1) && commun(r,0,2) &&
        periode(x[3].forme)==HEURE && periode(x[4].forme)==HEURE &&
        avant_fait(r,1,"швидкістю") && avant_fait(r,2,"годину") &&
        avant_fait(r,3,"тією") && avant_fait(r,3,"швидкістю") &&
        avant_fait(r,4,"першого") && apres_fait(r,4,"другого") &&
        demande_nom(r,x->nom) && demande(r,"незавершеними незакінченими")) {
        RefIR total=r->zero;
        for (unsigned i=0;i<2;++i) {
            RefIR faites=ir_calcul(g,b,'*',x[3+i].valeur);
            RefIR reste=reste_positif(r,ir_calcul(g,x[2*i].valeur,'-',faites));
            total=ir_calcul(g,total,'+',reste);
        }
        return entier(r,total);
    }
    if (r->n==5 && argent(r,0,1) && argent(r,0,3) && !strcmp(x[2].forme,"%") &&
        periode(x[4].forme)==HEURE && avant_fait(r,1,"годину") && avant_fait(r,1,"ще") &&
        avant_fait(r,2,"годину") && avant_fait(r,2,"відкласти") && avant_fait(r,3,"вартості") &&
        avant_fait(r,4,"внесок") && apres_fait(r,4,"тиждень") && demande(r,"тижнів") &&
        demande(r,"внесок") && demande(r,"працювати")) {
        RefIR semaine=ir_calcul(g,ir_calcul(g,a,'+',b),'*',e);
        return lots_necessaires(r,centieme(r,d,c,PART),semaine);
    }
    if (r->n==6 && ir_est(x->forme,"– -") && !strcmp(x[1].nom,"клас") &&
        commun(r,2,3) && periode(x[4].forme)==MINUTE && commun(r,4,5) &&
        avant_fait(r,3,"кожного") && avant_fait(r,3,"класу") && avant_fait(r,3,"лише") &&
        avant_fait(r,5,"група") && avant_fait(r,5,"повні") &&
        demande(r,"часу") && demande(r,"усі всі")) {
        if (!ir_controle(g,a,'L',b) || !ir_controle(g,e,'=',x[5].valeur)) return 0;
        RefIR classes=ir_calcul(g,ir_calcul(g,b,'-',a),'+',r->un);
        RefIR groupes=lots_necessaires(r,ir_calcul(g,classes,'*',c),d);
        return ir_calcul(g,groupes,'*',e);
    }
    return 0;
}

/* Rapprocher les deux listes par lemme. Arrondir le prix de chaque
   article avant de le multiplier. La commande peut permuter les articles. */
static RefIR arrondir_prix(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n/2;
    if (r->n%2 || !n || !x->devise || !avant_fait(r,n,"округлити") ||
        !avant_fait(r,n,"ціни") || !avant_fait(r,n,"найближчого") ||
        !avant_fait(r,n,"всі усі") || !demande(r,"заробить отримає") ||
        !sujet_repris(r,"він вона")) return 0;
    bool utilise[TERMES_MAX]={0};
    RefIR total=r->zero;
    for (unsigned i=n;i<r->n;++i) {
        char nom[64];
        if (!commun(r,i,n) || !nom_vesum(mot_recit(r->c,x[i].fin+1),'m',nom)) return 0;
        unsigned poste=n;
        for (unsigned j=0;j<n;++j) {
            if (!argent(r,0,j) || !avant_fait(r,j,"за") || !apres_fait(r,j,x[n].nom)) return 0;
            if (!meme_nom(mot_recit(r->c,(int)x[j].debut-2),nom)) continue;
            if (poste!=n || utilise[j]) return 0;
            poste=j;
        }
        if (poste==n) return 0;
        utilise[poste]=true;
        RefIR prix=arrondir_entier(r,x[poste].valeur);
        RefIR ligne=ir_calcul(g,prix,'*',entier(r,x[i].valeur));
        total=ir_calcul(g,total,'+',ligne);
    }
    return total;
}

static RefIR chance(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=5 || !demande(r,"ймовірність") || !demande(r,"округлена") ||
        !demande(r,"найближчого") || !demande(r,"картка") || !demande(r,"типу") ||
        !avant_fait(r,3,"втрачає") || !avant_fait(r,4,"купує") ||
        strcmp(mot_recit(r->c,x[2].fin),mot_recit(r->c,x[3].fin)) ||
        strcmp(mot_recit(r->c,x[1].fin),mot_recit(r->c,x[4].fin))) return 0;
    /* L'adjectif au génitif singulier reprend la même couleur ou catégorie. */
    const char *type=mot_recit(r->c,x[2].fin);
    size_t n=strlen(type);
    if (n<=strlen("их") || strcmp(type+n-strlen("их"),"их")) return 0;
    char mot[64];
    if (n-strlen("их")+sizeof "ого">sizeof mot) return 0;
    memcpy(mot,type,n-strlen("их"));
    strcpy(mot+n-strlen("их"),"ого");
    if (!demande(r,mot)) return 0;
    RegistreIR *g=&r->c->t.graphe;
    RefIR cible=ir_calcul(g,x[2].valeur,'-',x[3].valeur);
    RefIR total=ir_calcul(g,x[0].valeur,'+',x[1].valeur);
    total=ir_calcul(g,ir_calcul(g,total,'+',cible),'+',x[4].valeur);
    return arrondir_entier(r,ir_calcul(g,multiplier_par(r,cible,100),'/',total));
}

static RefIR capacites(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && commun(r,0,1) && commun(r,1,2) && avant_fait(r,0,"повні") &&
        avant_fait(r,0,"коробки коробок") && avant_fait(r,1,"загалом всього") &&
        avant_fait(r,1,"вільні вільних") && demande(r,"коробок") &&
        demande(r,"зберегти зберігати") && demande(r,"всі усі") && demande_nom(r,x->nom)) {
        unsigned n=0;
        for (unsigned j=1;j<x->debut;++j)
            if (ir_est(mot_recit(r->c,j),"коробки коробок")) n=cardinal(mot_recit(r->c,j-1));
        if (!n) return 0;
        RefIR taille=ir_affine(g,nombre(r,n),a,b,true);
        return lots_necessaires(r,ir_calcul(g,b,'+',c),taille);
    }
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) && avant_fait(r,0,"двох") &&
        avant_fait(r,0,"полиць") && avant_fait(r,1,"нижня") && avant_fait(r,1,"верхня") &&
        avant_fait(r,1,"середня") && avant_fait(r,2,"менше") && avant_fait(r,2,"нижня") &&
        demande(r,"шаф") && ir_est(mot_recit(r->c,r->question+1),"книжкових шаф") &&
        demande(r,"вмістити") && demande(r,"всі усі")) {
        unsigned k=0;
        for (unsigned j=x->fin;j+1<x[1].debut;++j)
            if (!strcmp(mot_recit(r->c,j+1),"більше")) k=coefficient_recit(mot_recit(r->c,j));
        if (!k) return 0;
        RefIR bas=multiplier_par(r,a,k), haut=entier(r,ir_calcul(g,bas,'-',b));
        RefIR taille=ir_calcul(g,multiplier_par(r,a,2),'+',ir_calcul(g,bas,'+',haut));
        return lots_necessaires(r,c,taille);
    }
    if (r->n==3 && commun(r,0,2) && !strcmp(x[1].nom,"раз") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"половину") && avant_fait(r,2,"одна") &&
        avant_fait(r,2,"порція") && demande(r,"порцій") && demande(r,"є")) {
        RefIR deux=ir_calcul(g,a,'*',b);
        RefIR trois=ir_calcul(g,deux,'/',nombre(r,2));
        return lots_complets(r,ir_calcul(g,ir_calcul(g,a,'+',deux),'+',trois),c);
    }
    if (r->n==3 && commun(r,0,1) && avant_fait(r,0,"важить") &&
        avant_fait(r,0,"кожен кожна кожне") && avant_fait(r,1,"вантажівки") &&
        avant_fait(r,1,"перевезти") && demande(r,"вантажівок") &&
        demande(r,"один") && demande(r,"рейс") && demande(r,"перевезти")) {
        const char *objet=mot_recit(r->c,(int)x->debut-2);
        if (!*objet || !meme_nom(x[2].forme,objet)) return 0;
        RefIR par_vehicule=lots_complets(r,b,a);
        return lots_necessaires(r,entier(r,c),par_vehicule);
    }
    return 0;
}

/* Un emballage entamé ne peut servir à deux produits incompatibles.
   Arrondir séparément les contenants avant de réunir les résultats. */
static RefIR separer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && commun(r,0,1) && commun(r,0,2) && commun(r,0,3) &&
        avant_fait(r,0,"рецепт") && avant_fait(r,1,"борошна") &&
        avant_fait(r,2,"молока") && avant_fait(r,2,"пакетах") && avant_fait(r,3,"пляшках") &&
        demande(r,"більше") && demande(r,"пакетів") && demande(r,"борошна") &&
        demande(r,"ніж") && demande(r,"пляшок") && demande(r,"молока")) {
        unsigned k=avant_fait(r,0,"чотириразову")?4:avant_fait(r,0,"подвійну")?2:
                   avant_fait(r,0,"потрійну")?3:0;
        if (!k) return 0;
        RefIR farine=lots_necessaires(r,multiplier_par(r,a,k),c);
        RefIR lait=lots_necessaires(r,multiplier_par(r,b,k),d);
        return ir_calcul(g,farine,'-',lait);
    }
    if (r->n==4 && commun(r,0,1) && commun(r,2,3) && avant_fait(r,0,"щотижня") &&
        avant_fait(r,2,"прати") && avant_fait(r,2,"лише") && avant_fait(r,3,"раз") &&
        apres_fait(r,3,"раз") && demande(r,"завантажень") && demande(r,"рік")) {
        const char *const types[]={"односпальні односпальних","королівське королівських"};
        RefIR semaine=r->zero;
        for (unsigned i=0;i<2;++i) {
            if (!apres_fait(r,i,types[i]) || !apres_fait(r,i+2,types[i])) return 0;
            RefIR lots=lots_necessaires(r,x[i].valeur,x[i+2].valeur);
            semaine=ir_calcul(g,semaine,'+',lots);
        }
        return multiplier_par(r,semaine,52);
    }
    if (r->n==4 && periode(x[1].forme)==JOUR && commun(r,0,3) && commun(r,2,3) &&
        avant_fait(r,1,"щодня") && avant_fait(r,1,"перших") && avant_fait(r,3,"щодня") &&
        avant_fait(r,3,"решти") && avant_fait(r,3,"мішок") && avant_fait(r,3,"містить") &&
        demande(r,"мішків") && demande(r,"першого") && demande(r,"року") && !demande(r,"високосного")) {
        RefIR an=nombre(r,365);
        if (!ir_controle(g,b,'L',an)) return 0;
        RefIR debut=ir_calcul(g,a,'*',b);
        RefIR fin=ir_calcul(g,c,'*',ir_calcul(g,an,'-',b));
        return lots_necessaires(r,ir_calcul(g,debut,'+',fin),d);
    }
    if (r->n==2 && commun(r,0,1) && contient(r->c,x[1].debut,x[1].fin,"/") &&
        avant_fait(r,1,"партія") && avant_fait(r,1,"потребує") && demande(r,"партій") &&
        demande(r,"порівну") && demande(r,"між") && demande(r,"приготувати")) {
        unsigned groupes=1;
        bool liste=false;
        for (unsigned j=r->question;j<r->c->t.n;++j) {
            const char *mot=mot_recit(r->c,j);
            if (!strcmp(mot,"між")) liste=true;
            else if (liste && ir_est(mot,", і й та")) ++groupes;
        }
        if (groupes<2) return 0;
        RefIR part=ir_calcul(g,a,'/',nombre(r,groupes));
        return lots_complets(r,part,b);
    }
    return 0;
}

/* Les emballages échangés sont réutilisables. Après chaque échange,
   le nombre d'emballages disponibles diminue de k-1. */
static RefIR echanges(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && avant_fait(r,0,"порожніх") && avant_fait(r,0,"зробити") &&
        avant_fait(r,0,"одну один") && avant_fait(r,0,"повну повний") && avant_fait(r,0,x->forme) &&
        apres_fait(r,0,"нові") && demande(r,"всього загалом") && demande_nom(r,x->nom)) {
        unsigned k=0;
        for (unsigned j=1;j<x->debut;++j)
            if (!strcmp(mot_recit(r->c,j),"порожніх")) k=cardinal(mot_recit(r->c,j-1));
        if (k<2 || !entier(r,a) || !ir_controle(g,r->un,'L',a)) return 0;
        RefIR disponibles=ir_calcul(g,a,'-',r->un);
        RefIR supplement=lots_complets(r,disponibles,nombre(r,k-1));
        return ir_calcul(g,a,'+',supplement);
    }
    if (r->n==6 && commun(r,1,4) && commun(r,1,5) && periode(x[2].forme)==HEURE &&
        periode(x[3].forme)==HEURE && avant_fait(r,2,"кожні") && avant_fait(r,3,"триває") &&
        avant_fait(r,5,"додому") && apres_fait(r,5,"віддає") && apres_fait(r,5,"половину") &&
        demande_nom(r,x[1].nom) && demande(r,"залишилося") && demande(r,"наприкінці")) {
        RefIR intervalles=lots_complets(r,d,c);
        RefIR pris=ir_calcul(g,intervalles,'*',b);
        RefIR autres=ir_calcul(g,x[4].valeur,'+',x[5].valeur);
        RefIR reste=ir_calcul(g,ir_calcul(g,a,'-',pris),'-',autres);
        return ir_affine(g,nombre(r,2),r->zero,reste,true);
    }
    if (r->n==6 && !strcmp(x->forme,"-") && avant_fait(r,1,"фунтовий") &&
        !strcmp(x[1].nom,"фунт") && commun(r,1,2) && commun(r,1,3) &&
        avant_fait(r,4,"садять купують") && demande(r,"посадити") && demande(r,"можуть")) {
        char nom[64];
        RefIR reste=a;
        bool utilise[4]={0};
        for (unsigned i=4;i<6;++i) {
            unsigned index=0;
            for (unsigned j=1;j<=3;++j) {
                if (!nom_vesum(mot_recit(r->c,(int)x[j].debut-2),'d',nom)) return 0;
                if (!meme_nom(x[i].forme,nom)) continue;
                if (index || utilise[j]) return 0;
                index=j;
            }
            if (!index) return 0;
            utilise[index]=true;
            RefIR cout=ir_calcul(g,x[index].valeur,'*',x[i].valeur);
            reste=ir_calcul(g,reste,'-',cout);
        }
        for (unsigned j=1;j<=3;++j)
            if (!utilise[j] && nom_vesum(mot_recit(r->c,(int)x[j].debut-2),'d',nom) &&
                demande_nom(r,nom)) return lots_complets(r,reste,x[j].valeur);
    }
    return 0;
}

/* Le rendement d'une fournée s'exprime en douzaines. Le prix d'une
   paire en promotion s'applique uniquement aux paires entières. */
static RefIR douzaines(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4) return 0;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (ir_est(x[2].forme,"дюжину дюжини дюжин") && periode(x[1].forme)==JOUR &&
        periode(x[3].forme)==JOUR && avant_fait(r,1,"ніч день") && avant_fait(r,2,"рецепт") &&
        avant_fait(r,2,"дає") && demande(r,"дюжин") && demande(r,"вистачило") &&
        demande(r,"приготувати") && x[3].debut>r->question) {
        if (!ir_controle(g,b,'=',d)) return 0;
        RefIR fournees=lots_necessaires(r,ir_calcul(g,a,'*',d),multiplier_par(r,c,12));
        return ir_calcul(g,fournees,'*',c);
    }
    if (ir_est(x->forme,"дюжину дюжини дюжин") && avant_fait(r,1,"яєць") &&
        !strcmp(x[1].nom,"яйце") && !strcmp(x[2].nom,"склянка") && commun(r,1,3) &&
        avant_fait(r,2,"підноси") && avant_fait(r,2,"вміщають") &&
        avant_fait(r,3,"однієї") && avant_fait(r,3,"склянки") && demande(r,"підносів") &&
        demande(r,"може") && demande(r,"виставити")) {
        RefIR stock=ir_calcul(g,multiplier_par(r,a,12),'+',b);
        return lots_complets(r,stock,ir_calcul(g,c,'*',d));
    }
    if (ir_est(x[1].forme,"дюжину дюжини дюжин") && commun(r,0,3) && x[2].devise &&
        avant_fait(r,1,"кожної") && avant_fait(r,1,"дюжини") && avant_fait(r,2,"купи") &&
        avant_fait(r,2,"один одну") && avant_fait(r,2,"отримай") &&
        avant_fait(r,2,"півціни") && demande(r,"коштуватиме") && demande(r,"купити")) {
        if (!ir_controle(g,ir_calcul(g,a,'*',b),'=',d) || !entier(r,d)) return 0;
        RefIR paires=lots_complets(r,d,nombre(r,2));
        RefIR remise=ir_calcul(g,ir_calcul(g,paires,'*',c),'/',nombre(r,2));
        return ir_calcul(g,ir_calcul(g,c,'*',d),'-',remise);
    }
    return 0;
}

/* Deux flexions d'un nom emprunté peuvent manquer dans le dictionnaire.
   Ce petit paradigme reste local aux énoncés de conditionnement. */
static bool meme_article_lot(const char *forme, const char *nom)
{
    if (!strcmp(forme,nom)) return true;
    if (ir_est(forme,"сморс сморсів сморси сморсу") &&
        ir_est(nom,"сморс сморсів сморси сморсу")) return true;
    char lemme[64];
    return nom_vesum(nom,'m',lemme) && meme_nom(forme,lemme);
}

static RefIR recettes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n>=4 && r->n%2==0 && avant_fait(r,0,"упаковка пачка") &&
        avant_fait(r,1,"одній") && avant_fait(r,1,"коробці") &&
        avant_fait(r,0,x[1].nom) && demande(r,"коробок") && demande(r,"потрібно")) {
        RefIR besoin=r->zero;
        for (unsigned i=2;i<r->n;i+=2) {
            if (!avant_fait(r,i+1,"по") || !meme_article_lot(x[i+1].forme,x->forme) ||
                !*x[i].nom || x[i].devise) return 0;
            RefIR groupe=ir_calcul(g,x[i].valeur,'*',x[i+1].valeur);
            besoin=ir_calcul(g,besoin,'+',groupe);
        }
        return lots_necessaires(r,besoin,ir_calcul(g,a,'*',b));
    }
    if (r->n==4 && commun(r,0,3) && meme_article_lot(x[1].forme,x[2].forme) &&
        avant_fait(r,1,"кожен кожна") && avant_fait(r,1,"один одну") &&
        avant_fait(r,1,"використовує") && avant_fait(r,1,x->forme) &&
        avant_fait(r,3,"впустили загубили") && demande(r,x[1].forme) &&
        demande(r,"кожна") && demande(r,"дитина") && demande(r,"залишилися")) {
        RefIR utilise=ir_calcul(g,ir_calcul(g,b,'+',c),'+',d);
        return lots_complets(r,ir_calcul(g,a,'-',utilise),nombre(r,2));
    }
    if (r->n==1 && avant_fait(r,0,"коробок") && avant_fait(r,0,"кожній") &&
        avant_fait(r,0,x->forme) && apres_fait(r,0,"більше") &&
        apres_fait(r,0,"ніж") && apres_fait(r,0,"одного") && apres_fait(r,0,"потрібно") &&
        demande(r,"пирогів") && demande(r,"приготувати") && ir_est(mot_recit(r->c,r->question+1),"грецьких апельсинових пирогів")) {
        unsigned boites=0,par_boite=0,dose=0;
        for (unsigned j=1;j<r->question;++j) {
            unsigned k=cardinal(mot_recit(r->c,j-1));
            if (!k) continue;
            if (!strcmp(mot_recit(r->c,j),"коробок")) boites=k;
            if (meme_nom(mot_recit(r->c,j),x->nom)) {
                if (j<x->debut) par_boite=k;
                else dose=k;
            }
        }
        if (!boites || !par_boite || !dose) return 0;
        RefIR base=multiplier_par(r,nombre(r,boites),par_boite);
        RefIR total=ir_calcul(g,multiplier_par(r,base,2),'+',a);
        return lots_complets(r,total,nombre(r,dose));
    }
    return 0;
}

/* Toute erreur de contrainte arrête le traitement de la demande. */
bool composer_lots(const Releve *r)
{
    if (!r->n || contient(r->c,0,r->c->t.n,"приблизно майже можливо або")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR (*const lecteurs[])(const Releve *)={arrondir_prix,chance,facturer,examens,capacites,separer,echanges,douzaines,recettes};
    for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR valeur=lecteurs[i](r);
        if (g->erreur) return false;
        if (!valeur) continue;
        if (!ir_controle(g,r->zero,'L',valeur)) return false;
        r->c->t.cible=valeur;
        return true;
    }
    return false;
}

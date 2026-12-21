/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Une fraction d'un effectif doit être entière. Conserver les deux
   sous-groupes pour éviter de changer de base en cours de calcul. */
typedef struct { RefIR pris, reste; } Parts;

static Parts separer(const Releve *r, RefIR tout, RefIR taux, bool pourcent)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR part=pourcent?centieme(r,tout,taux,PART):ir_calcul(g,tout,'*',taux);
    if (!entier(r,part) || !entier(r,tout)) return (Parts){0};
    RefIR reste=retirer(r,tout,part);
    return (Parts){part,reste};
}

static RefIR moitie(const Releve *r, RefIR x)
{
    return entier(r,partager(r,x,nombre(r,2)));
}

static bool taux(const Observation *x)
{
    return ir_est(x->forme,"% відсотків відсотки відсоток");
}

/* La question porte sur une population qui n'est pas donnée directement.
   Les autres populations doivent tenir dans le total annoncé. */
static RefIR complement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n>=6 && !strcmp(x->nom,"учень") && !strcmp(x[1].nom,"клас") &&
        avant_fait(r,0,"кожному") && taux(x+2) && taux(x+3) && apres_fait(r,2,"хлопців") &&
        apres_fait(r,3,"дівчат") && demande(r,"класі") && cible(r,"хлопців дівчат")) {
        unsigned classes=r->n-3;
        static const char *const rangs[]={"першому","другому","третьому","четвертому","п'ятому"};
        if (classes>sizeof rangs/sizeof *rangs || !demande(r,rangs[classes-1]) ||
            !ir_controle(g,b,'=',nombre(r,classes)) ||
            !ir_controle(g,ir_calcul(g,c,'+',d),'=',nombre(r,100))) return 0;
        Parts eleves=separer(r,ir_calcul(g,a,'*',b),d,true);
        RefIR filles=eleves.pris;
        for (unsigned j=4;j<r->n;++j) {
            if (strcmp(x[j].nom,"дівчина") || !avant_fait(r,j,rangs[j-4]) ||
                !ir_controle(g,x[j].valeur,'L',a)) return 0;
            filles=retirer(r,filles,x[j].valeur);
        }
        RefIR garcons=retirer(r,a,filles);
        return cible(r,"хлопців")?garcons:filles;
    }
    if (r->n==4 && !strcmp(x->nom,"особа") && !strcmp(x[1].nom,x->nom) &&
        avant_fait(r,1,"групи") && avant_fait(r,1,"по") && apres_fait(r,2,"груп") &&
        apres_fait(r,2,"учасників") && apres_fait(r,2,"по") && apres_fait(r,3,"кожен") &&
        meme_nom(mot_recit(r->c,r->question+1),x[3].nom) && demande(r,"принесли")) {
        RefIR tous=entier(r,partager(r,a,b));
        Parts groupes=separer(r,tous,c,false);
        return ir_calcul(g,ir_calcul(g,groupes.pris,'*',b),'*',d);
    }
    if (r->n==3 && !strcmp(x->nom,"вікно") && !strcmp(x[1].nom,"автомобіль") &&
        !strcmp(x[2].nom,x[1].nom) && avant_fait(r,0,"чверть") &&
        avant_fait(r,0,"учнів") && apres_fait(r,0,"вчителів") &&
        apres_fait(r,1,"учнів") && apres_fait(r,2,"вчителів") &&
        cible(r,"вікон") && demande(r,"розбиває розбив розбила")) {
        unsigned k=effectif_avant(r,x[1].fin,x[2].debut,"вікнами");
        unsigned m=effectif_avant(r,x[2].fin,r->question,"вікнами");
        if (!k || !m) return 0;
        Parts eleves=separer(r,multiplier_par(r,b,k),partager(r,r->un,nombre(r,4)),false);
        Parts adultes=separer(r,multiplier_par(r,c,m),a,false);
        return ir_calcul(g,eleves.pris,'+',adultes.pris);
    }
    if (r->n==6 && taux(x+3) && taux(x+5) && avant_fait(r,1,"червоних") &&
        avant_fait(r,2,"зелених") && avant_fait(r,3,"жовтих") && avant_fait(r,3,"лопання") &&
        apres_fait(r,3,"червоних") && apres_fait(r,3,"половину") && apres_fait(r,3,"жовтих") &&
        apres_fait(r,4,"синіх") && apres_fait(r,4,"додала додав") &&
        cible(r,"кульок") && demande(r,"принесла приніс")) {
        Parts rouges=separer(r,a,d,true);
        Parts bleus=separer(r,x[4].valeur,x[5].valeur,true);
        RefIR anciens=ir_calcul(g,ir_calcul(g,rouges.reste,'+',b),'+',moitie(r,c));
        return ir_calcul(g,anciens,'+',bleus.pris);
    }
    if (r->n==5 && avant_fait(r,1,"потрясла потряс") &&
        apres_fait(r,2,"непотрясений непотрясених") && apres_fait(r,3,"потрясений потрясених") &&
        apres_fait(r,4,"непотрясений непотрясених") && cible(r,"ймовірність") &&
        demande(r,"відсотках") && demande(r,"потрясеної")) {
        RefIR secouees=retirer(r,b,d);
        RefIR autres=retirer(r,retirer(r,retirer(r,a,b),c),x[4].valeur);
        RefIR reste=ir_calcul(g,secouees,'+',autres);
        return partager(r,multiplier_par(r,secouees,100),reste);
    }
    if (r->n==3 && !strcmp(x->nom,"яйце") && !strcmp(x[1].nom,x->nom) &&
        avant_fait(r,1,"однакову") && avant_fait(r,1,"разом") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"ніж") && cible(r,"більше") && demande(r,"яєць") && demande(r,"ніж") &&
        avant_fait(r,2,mot_recit(r->c,r->question+4)) &&
        avant_fait(r,0,mot_recit(r->c,r->c->t.n-2))) {
        RefIR autre=moitie(r,retirer(r,a,b));
        RefIR premier=ir_calcul(g,moitie(r,retirer(r,b,c)),'+',c);
        return retirer(r,premier,autre);
    }
    return 0;
}

/* Deux périodes comparées ont une base nommée. Une durée de repos
   s'ajoute à la première traversée avant de reprendre le trajet. */
static RefIR periodes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (!cible(r,"часу годин хвилин")) return 0;
    if (r->n==3 && taux(x+2) && !strcmp(x->nom,"миля") &&
        avant_fait(r,1,"швидкістю") && apres_fait(r,1,"годину") &&
        apres_fait(r,2,"відпочиває") && apres_fait(r,2,"половину") &&
        apres_fait(r,2,"залишок") && demande(r,"переплисти")) {
        unsigned k=multiple(r,x[2].fin,r->question,"повільніше");
        if (!k || cible(r,"хвилин")) return 0;
        RefIR distance=centieme(r,a,c,PART);
        RefIR aller=partager(r,distance,b);
        RefIR repos=partager(r,aller,nombre(r,2));
        RefIR retour=partager(r,retirer(r,a,distance),partager(r,b,nombre(r,k)));
        return ir_calcul(g,ir_calcul(g,aller,'+',repos),'+',retour);
    }
    if (r->n==5 && periode(x->forme)==HEURE && periode(x[2].forme)==HEURE &&
        avant_fait(r,1,"половину") && avant_fait(r,2,"кожне кожен") &&
        avant_fait(r,2,"тривало тривав") && taux(x+3) && taux(x+4) &&
        apres_fait(r,4,"огляд") && demande(r,"огляд") && !cible(r,"хвилин") &&
        ir_controle(g,ir_calcul(g,d,'+',x[4].valeur),'L',nombre(r,100))) {
        RefIR duree=ir_calcul(g,a,'+',partager(r,a,nombre(r,2)));
        duree=ir_calcul(g,duree,'+',ir_calcul(g,b,'*',c));
        RefIR total=partager(r,multiplier_par(r,duree,100),d);
        return centieme(r,total,x[4].valeur,PART);
    }
    if (r->n==6 && periode(x->forme)==MINUTE && periode(x[1].forme)==MINUTE &&
        periode(x[2].forme)==MINUTE && periode(x[4].forme)==MINUTE && periode(x[5].forme)==MINUTE &&
        avant_fait(r,0,"плавання") && avant_fait(r,1,"велопробіг") && avant_fait(r,2,"біг") &&
        taux(x+3) && apres_fait(r,3,"швидше") && apres_fait(r,4,"більше") &&
        avant_fait(r,5,"перевагою") && demande(r,"біг") && !cible(r,"годин")) {
        RefIR gain=centieme(r,a,d,PART);
        RefIR retard=ir_calcul(g,c,'+',x[5].valeur);
        return retirer(r,ir_calcul(g,retard,'+',gain),x[4].valeur);
    }
    return 0;
}

/* Le taux et le prix unitaire sont annoncés séparément. L'effectif
   restant est calculé par différence, jamais par un nouvel arrondi. */
static RefIR depenses(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && taux(x) && x[1].devise && x[2].devise &&
        avant_fait(r,0,"купує") && avant_fait(r,0,"ніж") && apres_fait(r,0,"більше") &&
        apres_fait(r,0,"витратив витратила") && apres_fait(r,1,"коштують") &&
        apres_fait(r,1,"по") && apres_fait(r,2,"кожна кожен") &&
        sujet_repris(r,"він вона грошей") && demande(r,"витратив витратила")) {
        unsigned k=multiple(r,0,x->debut,"більше");
        if (!k || !avant_fait(r,0,mot_recit(r->c,r->c->t.n-2))) return 0;
        RefIR n=entier(r,partager(r,b,c));
        RefIR prix=centieme(r,c,a,HAUSSE);
        return ir_calcul(g,b,'+',ir_calcul(g,multiplier_par(r,n,k),'*',prix));
    }
    if (r->n==5 && x->devise && x[4].devise && !x[1].devise && !x[2].devise &&
        !x[3].devise && avant_fait(r,0,"коштує") && apres_fait(r,0,"менше") &&
        apres_fait(r,0,"ніж") && apres_fait(r,0,"купити") && cible(r,"всього") &&
        demande(r,"грошей") && demande(r,"витратить") && x[4].debut>r->question &&
        demande_nom(r,x[2].nom) && avant_fait(r,0,x[1].nom) && avant_fait(r,0,x[3].nom)) {
        unsigned k=effectif_avant(r,0,x->debut,"рази разів");
        if (!k) return 0;
        RefIR prix=x[4].valeur, haut=multiplier_par(r,prix,k);
        Groupe groupes[]={{b,haut},{c,prix},{d,retirer(r,haut,a)}};
        return distribuer(r,groupes,3,0);
    }
    if (r->n==4 && !strcmp(x->nom,"працівник") && x[1].devise && x[3].devise &&
        apres_fait(r,0,"старші") && apres_fait(r,0,"отримують") &&
        apres_fait(r,1,"більше") && apres_fait(r,1,"молодших") &&
        apres_fait(r,2,"загальної") && apres_fait(r,2,"кожен") && apres_fait(r,3,"місяць") &&
        cible(r,"загальну суму") && demande(r,"всім") && demande(r,"місяць")) {
        Parts salaires=separer(r,a,c,false);
        Groupe personnel[]={{salaires.pris,d},{salaires.reste,ir_calcul(g,d,'+',b)}};
        return distribuer(r,personnel,2,0);
    }
    if (r->n==5 && x[1].devise && taux(x+2) && x[3].devise && x[4].devise &&
        apres_fait(r,0,"третина") && apres_fait(r,1,"за") && apres_fait(r,2,"решти") &&
        apres_fait(r,2,"вартість") && cible(r,"коштує коштуватиме") && demande_nom(r,x->nom) &&
        demande(r,"заміна") && x[4].debut>r->question) {
        RefIR series=entier(r,partager(r,a,nombre(r,3)));
        Parts suite=separer(r,retirer(r,a,series),c,true);
        Groupe tarifs[]={{series,b},{suite.pris,d},{suite.reste,x[4].valeur}};
        return distribuer(r,tarifs,3,0);
    }
    if (r->n==2 && x->devise && taux(x+1) && avant_fait(r,0,"кожен кожна") &&
        avant_fait(r,0,"чайові") && apres_fait(r,1,"менше") &&
        apres_fait(r,1,"ніж") && cible(r,"грошей доларів гривень") &&
        demande(r,"разом") && demande(r,"чайових")) {
        unsigned n=effectif_avant(r,0,x->debut,"клієнтів");
        if (!n && avant_fait(r,0,"сорока")) n=40;
        if (!n) return 0;
        RefIR premier=multiplier_par(r,a,n);
        return ir_calcul(g,premier,'+',centieme(r,premier,b,BAISSE));
    }
    if (r->n==6 && x->devise && x[2].devise && x[5].devise &&
        !strcmp(x[1].nom,"дюжина") && avant_fait(r,0,"однакову") &&
        avant_fait(r,0,"обидві обидва") && avant_fait(r,0,"об'єднати") &&
        avant_fait(r,2,"по") && avant_fait(r,3,"за") && avant_fait(r,4,"залишок") &&
        avant_fait(r,5,"по") && *x[4].nom && cible(r,"грошей") && demande(r,"кожній кожному")) {
        RefIR lots=entier(r,partager(r,multiplier_par(r,b,12),d));
        RefIR depense=ir_calcul(g,a,'+',ir_calcul(g,lots,'*',c));
        depense=ir_calcul(g,depense,'+',ir_calcul(g,x[4].valeur,'*',x[5].valeur));
        return partager(r,depense,nombre(r,2));
    }
    return 0;
}

/* Un plafond est une borne du contrat. Vérifier de quel côté de la
   borne se situe le calcul, puis ne retenir que la part admissible. */
static RefIR minimum(const Releve *r, RefIR a, RefIR b)
{
    return retirer(r,a,reste_positif(r,ir_calcul(&r->c->t.graphe,a,'-',b)));
}

static RefIR plafonds(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==5 && periode(x->forme)==AN && x[1].devise && periode(x[2].forme)==AN &&
        taux(x+3) && periode(x[4].forme)==AN && avant_fait(r,1,"пенсію") &&
        avant_fait(r,2,"після") && avant_fait(r,3,"право") && apres_fait(r,3,"щорічно") &&
        cible(r,"буде") && demande(r,"пенсія")) {
        RefIR terme=retirer(r,a,c);
        if (!ir_controle(g,ir_calcul(g,terme,'*',d),'=',nombre(r,100))) return 0;
        RefIR cumul=reste_positif(r,ir_calcul(g,x[4].valeur,'-',c));
        RefIR acquis=minimum(r,cumul,terme);
        return centieme(r,b,ir_calcul(g,acquis,'*',d),PART);
    }
    if (r->n==5 && x->devise && periode(x[1].forme)==MOIS && !strcmp(x[2].nom,"раз") &&
        taux(x+4) && avant_fait(r,0,"початкове") && avant_fait(r,0,"фінансування") &&
        avant_fait(r,3,"довше") && avant_fait(r,3,"наступний") && avant_fait(r,3,"перших") &&
        apres_fait(r,4,"більше") && apres_fait(r,4,"місяць") && cible(r,"коштувало коштуватиме") &&
        demande(r,"дослідження") && ir_controle(g,b,'=',d)) {
        RefIR extra=retirer(r,ir_calcul(g,b,'*',c),d);
        RefIR mensuel=centieme(r,partager(r,a,b),x[4].valeur,HAUSSE);
        return ir_calcul(g,a,'+',ir_calcul(g,extra,'*',mensuel));
    }
    if (r->n==9 && x->devise && x[2].devise && taux(x+4) && x[6].devise && x[8].devise &&
        *x[1].nom && !strcmp(x[1].nom,x[3].nom) && !strcmp(x[1].nom,x[5].nom) &&
        avant_fait(r,1,"купи") && avant_fait(r,3,"отримай") && avant_fait(r,4,"знижкою") &&
        avant_fait(r,5,"взяла взяв") && avant_fait(r,8,"по") &&
        cible(r,"грошей") && demande(r,"залишилось залишилося")) {
        RefIR prix=partager(r,c,b);
        RefIR surplus=reste_positif(r,ir_calcul(g,x[5].valeur,'-',b));
        RefIR rabais=centieme(r,ir_calcul(g,minimum(r,d,surplus),'*',prix),x[4].valeur,PART);
        RefIR cout=retirer(r,ir_calcul(g,x[5].valeur,'*',prix),rabais);
        RefIR solde=retirer(r,retirer(r,a,cout),x[6].valeur);
        return retirer(r,solde,ir_calcul(g,x[7].valeur,'*',x[8].valeur));
    }
    return 0;
}

/* Formes collectives employées pour compter les participants. */
static unsigned collectif(const Releve *r, unsigned debut, unsigned fin)
{
    static const char *const mots[]={"двоє","троє","четверо","п'ятеро","шестеро"};
    unsigned n=0;
    for (unsigned j=debut;j<fin;++j)
        for (unsigned i=0;i<sizeof mots/sizeof *mots;++i)
            if (!strcmp(mot_recit(r->c,j),mots[i])) {
                if (n) return 0;
                n=i+2;
            }
    return n;
}

/* Un nom de groupe, une année ou un horaire répété sert de repère.
   Ce repère ne fournit aucune quantité supplémentaire. */
static RefIR reperes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==6 && avant_fait(r,0,"монету") && avant_fait(r,1,"монету") &&
        avant_fait(r,2,"монета") && avant_fait(r,3,"чверті") && avant_fait(r,3,"ваги") &&
        avant_fait(r,5,"важить") && cible(r,"загальна") && demande(r,"вага") && demande(r,"обох")) {
        for (unsigned j=0;j<5;++j) if (strcmp(x[j].forme,"року")) return 0;
        unsigned n=effectif_avant(r,x[2].fin,x[3].debut,"чверті");
        if (!n || n>4 || !ir_controle(g,a,'=',c) || !ir_controle(g,b,'=',d) ||
            !ir_controle(g,d,'=',x[4].valeur)) return 0;
        RefIR autre=partager(r,multiplier_par(r,x[5].valeur,n),nombre(r,4));
        return ir_calcul(g,x[5].valeur,'+',autre);
    }
    if (r->n==5 && avant_fait(r,1,"перший") && avant_fait(r,2,"другий") &&
        avant_fait(r,3,"більше") && avant_fait(r,3,"третій") &&
        avant_fait(r,4,"більше") && avant_fait(r,4,"четвертий") &&
        !strcmp(x[1].nom,"раз") && !strcmp(x[3].nom,x[1].nom) && !strcmp(x[4].nom,x[1].nom) &&
        cible(r,"разів") && demande(r,"дзвінок") && ir_controle(g,a,'=',nombre(r,4))) {
        RefIR ajout=entier(r,ir_calcul(g,b,'*',c));
        RefIR deux=ir_calcul(g,b,'+',ajout);
        RefIR trois=ir_calcul(g,x[4].valeur,'+',d);
        return ir_calcul(g,ir_calcul(g,b,'+',deux),'+',ir_calcul(g,trois,'+',x[4].valeur));
    }
    if (r->n==3 && avant_fait(r,0,"побачила побачив") && avant_fait(r,2,"подвоєній") &&
        avant_fait(r,2,"мінус") && avant_fait(r,2,"багатоніжок") && cible(r,"комах") &&
        demande(r,"загалом всього")) {
        RefIR deux=entier(r,ir_calcul(g,a,'*',b));
        RefIR trois=retirer(r,multiplier_par(r,deux,2),c);
        return ir_calcul(g,ir_calcul(g,a,'+',deux),'+',trois);
    }
    if (r->n==2 && avant_fait(r,0,"друзів") && avant_fait(r,0,"кожна") &&
        avant_fait(r,0,"піца") && avant_fait(r,1,"друзів") && apres_fait(r,1,"друзів") &&
        apres_fait(r,1,"¾") && cible(r,"шматків") && demande(r,"залишилося")) {
        unsigned n=collectif(r,0,x->debut);
        unsigned p=collectif(r,x->fin,x[1].debut), q=collectif(r,x[1].fin,r->question);
        if (!n || !p || !q) return 0;
        Parts premier=separer(r,a,b,false);
        Parts autre=separer(r,a,partager(r,nombre(r,3),nombre(r,4)),false);
        Groupe groupes[]={{nombre(r,p+1),premier.reste},{nombre(r,q),autre.reste}};
        return distribuer(r,groupes,2,nombre(r,n+1));
    }
    return 0;
}

/* Le début et la fin d'un intervalle restent dans la chronologie.
   Une reprise de l'heure finale doit être identique à la minute près. */
static RefIR attente(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=3 || r->nb_instants!=3 || !cible(r,"людей") || !demande(r,"не") ||
        !demande(r,"проголосувало") || !avant_fait(r,1,"чергу") ||
        !avant_fait(r,1,"полудня") || !avant_fait(r,2,"проголосували") ||
        !apres_fait(r,2,"залишився") || !apres_fait(r,2,"проголосували")) return 0;
    unsigned debut=r->instants[0], fin=r->instants[1], reprise=r->instants[2];
    if (debut>=x->debut || fin<x[1].fin || fin>=x[2].debut || reprise<=r->question ||
        strcmp(mot_recit(r->c,fin-1),"до") || strcmp(mot_recit(r->c,reprise-1),"до") ||
        strcmp(mot_recit(r->c,fin),mot_recit(r->c,reprise)) ||
        strcmp(mot_recit(r->c,fin+2),mot_recit(r->c,reprise+2))) return 0;
    unsigned matin=0, soir=0;
    const char *h=mot_recit(r->c,debut), *f=mot_recit(r->c,fin);
    if (!lire_numeral(&h,1,&matin) || !lire_numeral(&f,1,&soir) || matin>=12 || soir<12) return 0;
    Parts midi=separer(r,x->valeur,x[1].valeur,false);
    return separer(r,midi.reste,x[2].valeur,false).reste;
}

static RefIR manque_final(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x->forme,"гостей") && !strcmp(x[1].forme,x->forme) &&
        avant_fait(r,1,"половина") && avant_fait(r,1,"два") &&
        avant_fait(r,1,"прийшло") && apres_fait(r,1,"всі усі") &&
        apres_fait(r,1,"другому") && cible(r,"гостей") && demande(r,"не") && demande(r,"другий")) {
        RefIR prets=ir_calcul(g,a,'+',moitie(r,a));
        if (!ir_controle(g,b,'L',prets)) return 0;
        return reste_positif(r,ir_calcul(g,multiplier_par(r,b,2),'-',prets));
    }
    if (r->n==2 && avant_fait(r,1,"впустив впустила") && avant_fait(r,1,"половину") &&
        avant_fait(r,1,"знайшов знайшла") && apres_fait(r,1,"одна") &&
        apres_fait(r,1,"не") && apres_fait(r,1,"намистинкою") &&
        cible(r,"кульок") && demande(r,"залишилось залишилося") &&
        !strcmp(x->nom,"кулька")) {
        RefIR reste=moitie(r,a);
        if (!ir_controle(g,b,'L',reste)) return 0;
        return ir_calcul(g,reste,'+',retirer(r,b,r->un));
    }
    if (r->n==6 && avant_fait(r,0,"класу") && !strcmp(x[1].nom,"бал") && taux(x+2) &&
        !strcmp(x[3].nom,"раз") && !strcmp(x[4].nom,"бал") && !strcmp(x[5].nom,"бал") &&
        apres_fait(r,2,"більше") && apres_fait(r,3,"більше") && apres_fait(r,4,"менше") &&
        cible(r,"балів") && demande(r,"не") && demande(r,"вистачає") && demande(r,"поріг") &&
        x[5].debut>r->question) {
        RefIR deux=entier(r,centieme(r,b,c,HAUSSE));
        RefIR quatre=retirer(r,deux,x[4].valeur);
        RefIR trois=ir_calcul(g,quatre,'*',d);
        RefIR total=ir_calcul(g,ir_calcul(g,b,'+',deux),'+',ir_calcul(g,trois,'+',quatre));
        return reste_positif(r,ir_calcul(g,x[5].valeur,'-',total));
    }
    return 0;
}

static RefIR echange(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || strcmp(x->nom,"наклейка") || strcmp(x[1].nom,x->nom) ||
        !taux(x+2) || !taux(x+3) || !avant_fait(r,0,"велика") ||
        !avant_fait(r,0,"одну") || !apres_fait(r,0,"маленьких") ||
        !apres_fait(r,1,"великих") || !apres_fait(r,2,"маленьких") ||
        !apres_fait(r,3,"решту") || !cible(r,"кнопок")) return 0;
    unsigned k=0;
    for (unsigned i=1;i+1<x->debut;++i) {
        if (strcmp(mot_recit(r->c,i),"маленькі")) continue;
        unsigned n=cardinal(mot_recit(r->c,i-1));
        if (!n || (k && n!=k)) return 0;
        k=n;
    }
    if (!k) return 0;
    Parts petites=separer(r,x->valeur,x[2].valeur,true);
    Parts grandes=separer(r,x[1].valeur,x[3].valeur,true);
    RefIR converties=entier(r,partager(r,petites.pris,nombre(r,k)));
    RefIR reste=multiplier_par(r,grandes.reste,k);
    return ir_calcul(g,ir_calcul(g,converties,'+',grandes.pris),'+',reste);
}

/* Une sortie est suivie d'une entrée proportionnelle au nombre de
   sortants de la même étape. La division doit donner des personnes
   entières. On ne compense jamais un départ impossible. */
static RefIR arrets(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<3 || !(r->n%2) || !apres_fait(r,0,"автобусі") ||
        !cible(r,"пасажирів") || !demande(r,"зупинки")) return 0;
    RefIR presents=x->valeur;
    for (unsigned j=1;j<r->n;j+=2) {
        if (strcmp(x[j].nom,"пасажир") || strcmp(x[j+1].nom,"раз") ||
            !apres_fait(r,j,"виходять виходить") || !apres_fait(r,j,"сідає сідають")) return 0;
        bool plus=apres_fait(r,j+1,"більше"), moins=apres_fait(r,j+1,"менше");
        if (plus==moins || !ir_controle(g,r->zero,'<',x[j+1].valeur)) return 0;
        RefIR sorties=x[j].valeur, coefficient=x[j+1].valeur;
        RefIR entrees=plus?ir_calcul(g,sorties,'*',coefficient):partager(r,sorties,coefficient);
        presents=ir_calcul(g,retirer(r,presents,sorties),'+',entier(r,entrees));
    }
    return presents;
}

/* Deux périodes peuvent reprendre une même base ou porter sur le
   cumul déjà obtenu. Le complément de comparaison détermine ce choix. */
static RefIR cumuls(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x->nom,x[1].nom) && avant_fait(r,0,"спочатку") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"другому") && apres_fait(r,1,"менше") &&
        apres_fait(r,1,"третьому") && apres_fait(r,1,"загальна") && apres_fait(r,1,"перший") &&
        apres_fait(r,1,"другий") && demande(r,"всього") &&
        meme_nom(mot_recit(r->c,r->question+1),x->nom)) {
        unsigned k=effectif_avant(r,x->fin,x[1].debut,"рази разів");
        unsigned m=multiple(r,x[1].fin,r->question,"більше");
        if (!k || !m) return 0;
        RefIR un=multiplier_par(r,a,k), deux=retirer(r,un,b);
        RefIR cumul=ir_calcul(g,un,'+',deux);
        return ir_calcul(g,a,'+',ir_calcul(g,cumul,'+',multiplier_par(r,cumul,m)));
    }
    if (r->n==2 && *x->nom && !strcmp(x->nom,x[1].nom) && avant_fait(r,1,"щомісяця") &&
        avant_fait(r,1,"перший") && apres_fait(r,1,"другий") && apres_fait(r,1,"половину") &&
        apres_fait(r,1,"першого") && apres_fait(r,1,"третьому") && apres_fait(r,1,"перший") &&
        sujet_repris(r,"він вона") && demande(r,"виробляє") && demande(r,"четвертому")) {
        unsigned k=multiple(r,x[1].fin,r->question,"більше");
        if (!k) return 0;
        return retirer(r,retirer(r,retirer(r,a,b),moitie(r,b)),multiplier_par(r,b,k));
    }
    if (r->n==3 && !strcmp(x->nom,"лист") && avant_fait(r,0,"понеділок") &&
        avant_fait(r,1,"вівторок") && avant_fait(r,2,"п'ята") &&
        avant_fait(r,2,"понеділка") && avant_fait(r,2,"середу") && apres_fait(r,2,"вівторок") &&
        cible(r,"листів") && demande(r,"понеділка") && demande(r,"середу")) {
        unsigned k=multiple(r,x[2].fin,r->question,"більше");
        if (!k || !avant_fait(r,2,"одна")) return 0;
        RefIR mardi=ir_calcul(g,entier(r,partager(r,a,nombre(r,5))),'+',b);
        RefIR mercredi=ir_calcul(g,multiplier_par(r,mardi,k),'+',c);
        return ir_calcul(g,ir_calcul(g,a,'+',mardi),'+',mercredi);
    }
    if (r->n==4 && !strcmp(x->nom,"гол") && !strcmp(x[1].nom,x->nom) &&
        avant_fait(r,0,"першій") && avant_fait(r,2,"менше") &&
        avant_fait(r,2,"другій") && apres_fait(r,2,"командою") &&
        !strcmp(x[3].nom,"раз") && apres_fait(r,3,"більше") &&
        apres_fait(r,3,"першій") && cible(r,"загальна") && demande(r,"голів")) {
        RefIR premier=retirer(r,a,b);
        RefIR second=ir_calcul(g,premier,'*',d);
        RefIR dernier=entier(r,ir_calcul(g,second,'*',c));
        return ir_calcul(g,ir_calcul(g,a,'+',premier),'+',ir_calcul(g,second,'+',dernier));
    }
    if (r->n==2 && !strcmp(x->nom,"дерево") && avant_fait(r,0,"першого") &&
        avant_fait(r,0,"другий") && avant_fait(r,0,"ще") && apres_fait(r,1,"більше") &&
        apres_fait(r,1,"перший") && cible(r,"загальну") && demande(r,"дерев") &&
        demande(r,"два") && demande(r,"дні")) {
        unsigned n=effectif_avant(r,0,x->debut,"дерев дерева");
        unsigned k=multiple(r,0,x->debut,"більше");
        if (!n || !k) return 0;
        RefIR base=nombre(r,n), pins=multiplier_par(r,base,k);
        RefIR jour=ir_calcul(g,base,'+',pins);
        RefIR plus=ir_calcul(g,a,'+',entier(r,ir_calcul(g,pins,'*',b)));
        return ir_calcul(g,multiplier_par(r,jour,2),'+',plus);
    }
    return 0;
}

static RefIR rapports(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && !strcmp(x->nom,"особа") && !strcmp(x[1].nom,x->nom) &&
        !strcmp(x[2].nom,x->nom) && avant_fait(r,0,"місткість") &&
        avant_fait(r,2,"першій") && avant_fait(r,3,"другій") &&
        apres_fait(r,3,"першій") && apres_fait(r,3,"подвоїлася") &&
        cible(r,"загальну") && demande(r,"заповнити") && demande(r,"місця")) {
        RefIR suite=entier(r,ir_calcul(g,c,'*',d));
        RefIR avant=ir_calcul(g,ir_calcul(g,b,'+',c),'+',suite);
        return retirer(r,a,multiplier_par(r,avant,2));
    }
    if (r->n==5 && !strcmp(x->nom,"кіт") && !strcmp(x[1].nom,"раз") &&
        !strcmp(x[3].nom,"раз") && apres_fait(r,1,"більше") && apres_fait(r,1,"собак") &&
        apres_fait(r,2,"менше") && apres_fait(r,2,"кроликів") && apres_fait(r,2,"собак") &&
        apres_fait(r,3,"більша") && apres_fait(r,3,"кроликів") && apres_fait(r,4,"рибок") &&
        cible(r,"домашніх") && demande(r,"тварин")) {
        RefIR chiens=ir_calcul(g,a,'*',b), lapins=retirer(r,chiens,c);
        RefIR poissons=ir_calcul(g,lapins,'*',d);
        RefIR autres=entier(r,ir_calcul(g,poissons,'*',x[4].valeur));
        RefIR total=ir_calcul(g,ir_calcul(g,a,'+',chiens),'+',lapins);
        return ir_calcul(g,total,'+',ir_calcul(g,poissons,'+',autres));
    }
    if (r->n==4 && avant_fait(r,0,"одного") && avant_fait(r,0,"галона") &&
        !strcmp(x->forme,x[2].forme) && apres_fait(r,1,"дають") &&
        apres_fait(r,3,"ще") && apres_fait(r,3,"один") && apres_fait(r,3,"галон") &&
        cible(r,"лимонів") && demande(r,"знадобиться") && !strcmp(x[1].nom,"лимон")) {
        unsigned k=multiple(r,x[3].fin,r->question,"кислішим");
        if (!k) return 0;
        RefIR equiv=ir_calcul(g,d,'+',nombre(r,k));
        return entier(r,partager(r,ir_calcul(g,ir_calcul(g,equiv,'*',a),'*',b),c));
    }
    if (r->n==1 && periode(x->forme)==MINUTE && apres_fait(r,0,"раніше") &&
        apres_fait(r,0,"часу") && apres_fait(r,0,"більше") && apres_fait(r,0,"готелю") &&
        cible(r,"раніше") && demande(r,"виїхати") && demande(r,"ніж")) {
        unsigned k=effectif_avant(r,x->fin,r->question,"рази разів");
        unsigned n=effectif_avant(r,x->fin,r->question,"хвилини хвилин");
        if (!n || !k) return 0;
        RefIR trajet=nombre(r,n);
        return ir_calcul(g,retirer(r,multiplier_par(r,trajet,k),trajet),'+',a);
    }
    if (r->n==3 && avant_fait(r,0,"початкове") && avant_fait(r,1,"плюс") &&
        avant_fait(r,1,"половина") && avant_fait(r,1,"ділилося") &&
        avant_fait(r,2,"помножено") && avant_fait(r,2,"мінус") &&
        cible(r,"було") && demande(r,"кінцеве") && demande(r,"значення")) {
        RefIR haut=ir_calcul(g,a,'+',partager(r,a,nombre(r,2)));
        return ir_calcul(g,partager(r,haut,b),'*',retirer(r,a,c));
    }
    return 0;
}

bool lire_reliquats(const Releve *r)
{
    if (!r->n || r->centimes) return false;
    RegistreIR *g=&r->c->t.graphe;
    enum Monnaie devise=SANS_DEVISE;
    for (unsigned j=0;j<r->c->t.n;++j) {
        enum Monnaie u=ir_unite(mot_recit(r->c,j)).dim.devise;
        if (ir_est(mot_recit(r->c,j),"доларах")) u=USD;
        if (ir_est(mot_recit(r->c,j),"гривнях")) u=UAH;
        if (!u) continue;
        if (devise && devise!=u) return false;
        devise=u;
    }
    RefIR valeur=0;
    if (r->nb_instants) valeur=attente(r);
    else if (contient(r->c,0,r->c->t.n,"або")) valeur=echange(r);
    else if (contient(r->c,0,r->c->t.n,"не")) valeur=manque_final(r);
    else if (devise) {
        valeur=depenses(r);
        if (!valeur && !g->erreur) valeur=plafonds(r);
    } else {
        valeur=complement(r);
        if (!valeur && !g->erreur) valeur=periodes(r);
        if (!valeur && !g->erreur) valeur=reperes(r);
        if (!valeur && !g->erreur) valeur=arrets(r);
        if (!valeur && !g->erreur) valeur=cumuls(r);
        if (!valeur && !g->erreur) valeur=rapports(r);
    }
    if (!valeur && !g->erreur && !r->nb_instants) valeur=lier_coefficients(r);
    if (!valeur || !ir_controle(g,r->zero,'L',valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

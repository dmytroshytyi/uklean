/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Conserver la lecture littérale en premier. La seconde représente
   une reformulation possible. Les deux utilisent les mêmes données. */
static const char *conditionnement(const Releve *r, RefIR *dix, RefIR *douze)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (!cible(r,"десятків десяток") || !demande_nom(r,"яйце") ||
        contient(r->c,0,r->c->t.n,"дюжина дюжини дюжин упаковок поштучно")) return NULL;
    if (r->n==2 && avant_fait(r,0,"щоранку щодня") && avant_fait(r,0,"готує з'їдає") &&
        meme_nom(x->forme,"яйце") && x->fin<r->question && x[1].debut>r->question &&
        demande(r,"з'їсть використає") && periode(x[1].forme)==SEMAINE &&
        !strcmp(mot_recit(r->c,x[1].debut-1),"за")) {
        RefIR jours=convertir(g,x[1].valeur,SEMAINE,JOUR);
        RefIR total=ir_calcul(g,x->valeur,'*',jours);
        *dix=partager(r,total,nombre(r,10));
        *douze=partager(r,total,nombre(r,12));
    } else if (r->n==4 && x[3].fin<r->question && meme_nom(x->forme,"яйце") &&
               meme_nom(x[1].forme,"половинка") && meme_nom(x[2].forme,"половинка") &&
               avant_fait(r,3,"запрошує запросила запросив") && demande(r,"потрібно треба") &&
               ir_controle(g,r->zero,'<',x->valeur) &&
               ir_controle(g,multiplier_par(r,x->valeur,2),'=',x[1].valeur) &&
               capacite_discrete(r)) {
        *dix=r->c->t.cible;
        RefIR portions=ir_calcul(g,x[2].valeur,'*',x[3].valeur);
        RefIR par_lot=multiplier_par(r,nombre(r,12),2);
        *douze=lots_necessaires(r,portions,par_lot);
    } else return NULL;
    return "Чи залишити десятки по десять яєць замість дюжин по дванадцять?";
}

/* Un projet de lecture ne prouve pas sa réalisation. On peut comparer
   le bilan observé et la projection à rapport constant. */
static const char *prolonger(const Releve *r, RefIR *observe, RefIR *projete)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=2 || x[1].fin>=r->question || !meme_nom(x->forme,"книга") ||
        !cible(r,"книг") || !demande(r,"вони") || !demande(r,"разом") ||
        !demande(r,"прочитали") || !avant_fait(r,0,"години") || !avant_fait(r,0,"однієї") ||
        (!r->explicite && (!avant_fait(r,1,"вирішив вирішила планує") || !avant_fait(r,1,"прочитати"))) ||
        (r->explicite && !avant_fait(r,1,"прочитав прочитала")) ||
        strcmp(mot_recit(r->c,x[1].debut-1),"ще") ||
        (strcmp(x[1].forme,".") && !meme_nom(x[1].forme,x->nom))) return NULL;
    unsigned k=multiple(r,0,x->debut,"більше");
    if (!k || x->debut<3) return NULL;
    const char *a=mot_recit(r->c,x->debut-2);
    if (!r->c->t.mots[x->debut-2].majuscule ||
        !ir_est(mot_recit(r->c,x->debut-1),"прочитав прочитала")) return NULL;
    unsigned j=0;
    while (j<x->debut && strcmp(mot_recit(r->c,j),"ніж")) ++j;
    int fin=(int)j-(!strcmp(mot_recit(r->c,(int)j-1),",")?1:0);
    if (j+3!=x->debut-2 || !r->c->t.mots[j+1].majuscule ||
        strcmp(mot_recit(r->c,j+2),".") || !strcmp(a,mot_recit(r->c,j+1)) ||
        strcmp(mot_recit(r->c,fin-5),a) ||
        !ir_est(mot_recit(r->c,fin-4),"прочитав прочитала") ||
        !meme_nom(mot_recit(r->c,fin-1),"книга")) return NULL;
    RefIR rapport=nombre(r,k);
    RefIR autre=entier(r,partager(r,x->valeur,rapport));
    RefIR suite=entier(r,partager(r,x[1].valeur,rapport));
    if (!autre || !suite) return NULL;
    *observe=ir_calcul(g,x->valeur,'+',autre);
    *projete=ir_calcul(g,*observe,'+',ir_calcul(g,x[1].valeur,'+',suite));
    return "Чи врахувати лише прочитане за першу годину, без продовження в тій самій пропорції?";
}

/* Le coefficient peut désigner la valeur finale ou l'accroissement.
   Dans le second modèle on ajoute une seule fois la base de comparaison. */
static const char *croissance(const Releve *r, RefIR *total, RefIR *hausse)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR base=0;
    if (r->n==2 && avant_fait(r,0,"набрала набрав") && avant_fait(r,1,"тепер") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"ніж") && demande(r,"раніше спочатку") &&
        cible(r,x->forme) && x->debut>=2 && demande(r,mot_recit(r->c,x->debut-2)) &&
        !strcmp(x[1].forme,".") && effectif_avant(r,x->fin,x[1].debut,"рази разів")>1) {
        base=x[1].valeur;
    } else if (r->n==3 && !strcmp(x[1].nom,"раз") &&
               avant_fait(r,2,"більшою більшим більше") &&
               avant_fait(r,2,"початкову початковий") && avant_fait(r,2,"ще") &&
               demande(r,"зараз тепер") && cible(r,x->forme) &&
               !strcmp(x->forme,x[2].forme) && ir_controle(g,r->un,'<',x[1].valeur)) {
        /* Le support demandé doit exister dans le récit. */
        for (unsigned i=r->question+1;i<r->c->t.n;++i)
            if (ir_est(mot_recit(r->c,i-1),"в у на") &&
                !contient(r->c,0,r->question,mot_recit(r->c,i))) return NULL;
        base=x->valeur;
    }
    if (!base || !comparer_releve(r)) return NULL;
    *total=r->c->t.cible;
    *hausse=ir_calcul(g,*total,'+',base);
    return "Чи множник визначає загальну кількість, а не сам приріст?";
}

const char *relire_portee(const Releve *r, RefIR *a, RefIR *b, Convention *profil)
{
    if (!r->n || r->faits[r->n-1].fin>=r->c->t.n || !demande(r,"?") ||
        contient(r->c,0,r->c->t.n,"менше лише тільки % мінус")) return NULL;
    for (unsigned i=0;i<r->n;++i)
        if (r->faits[i].devise || !entier(r,r->faits[i].valeur) ||
            !ir_controle(&r->c->t.graphe,r->zero,'<',r->faits[i].valeur)) return NULL;
    if (cible(r,"десятків десяток")) {
        *profil=(Convention){false,"Remplacer les dizaines par des douzaines de douze œufs."};
        return conditionnement(r,a,b);
    }
    if (demande(r,"прочитали")) {
        *profil=(Convention){false,"Supposer que les deux lecteurs poursuivent le projet dans la même proportion."};
        return prolonger(r,a,b);
    }
    if (r->faits[r->n-1].fin>=r->question) return NULL;
    if (r->n==1 && apres_fait(r,0,"половина") && apres_fait(r,0,"залишку") &&
        apres_fait(r,0,"порівну") && apres_fait(r,0,"продається") &&
        apres_fait(r,0,"післяобідній") && apres_fait(r,0,"ввечері") &&
        demande(r,"післяобідній ввечері") && cible(r,r->faits[0].forme) && partager_releve(r)) {
        *profil=(Convention){false,"Attribuer la moitié du reste à chaque période."};
        *a=r->c->t.cible;
        *b=multiplier_par(r,*a,2);
        return "Чи обидва періоди разом отримують половину залишку, а не по половині кожен?";
    }
    *profil=(Convention){false,"Appliquer le multiplicateur au seul accroissement."};
    return croissance(r,a,b);
}

/* Le texte mentionne une douzaine, la durée de jeu ou les deux
   résultats effectivement additionnés. Aucun choix n'est implicite. */
RefIR variation_explicite(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && cible(r,"дюжин дюжини") && demande_nom(r,"яйце") &&
        avant_fait(r,0,"щоранку щодня") && avant_fait(r,0,"готує з'їдає") &&
        meme_nom(x->forme,"яйце") && x->fin<r->question && x[1].debut>r->question &&
        demande(r,"з'їсть використає") && periode(x[1].forme)==SEMAINE &&
        !strcmp(mot_recit(r->c,x[1].debut-1),"за") && entier(r,a) && entier(r,b)) {
        RefIR total=ir_calcul(g,a,'*',convertir(g,b,SEMAINE,JOUR));
        return partager(r,total,nombre(r,12));
    }
    if (r->n==4 && cible(r,"дюжин дюжини") && demande_nom(r,"яйце") &&
        x[3].fin<r->question && meme_nom(x->forme,"яйце") &&
        meme_nom(x[1].forme,"половинка") && meme_nom(x[2].forme,"половинка") &&
        avant_fait(r,3,"запрошує запросила запросив") && apres_fait(r,3,"гостей") &&
        demande(r,"потрібно треба") && entier(r,a) && entier(r,b) && entier(r,c) &&
        entier(r,d) && ir_controle(g,multiplier_par(r,a,2),'=',b)) {
        RefIR portions=ir_calcul(g,c,'*',d);
        return lots_necessaires(r,portions,multiplier_par(r,nombre(r,12),2));
    }
    if (r->n==2 && avant_fait(r,1,"згодом") && avant_fait(r,1,"ще") &&
        apres_fait(r,1,"обидва") && apres_fait(r,1,"незмінними") &&
        apres_fait(r,1,"швидкостями") && !avant_fait(r,1,"вирішив вирішила планує")) {
        RefIR etat=0,suite=0;
        return prolonger(r,&etat,&suite)?suite:0;
    }
    if (r->n==4 && !strcmp(x->nom,"цент") && periode(x[1].forme)==MINUTE &&
        !strcmp(x[2].nom,"раз") && periode(x[3].forme)==HEURE &&
        avant_fait(r,0,"двоє") && avant_fait(r,0,"друзів") && avant_fait(r,0,"коштує") &&
        avant_fait(r,1,"одну") && avant_fait(r,1,"гру") && avant_fait(r,2,"перший") &&
        avant_fait(r,2,"вдвічі") && avant_fait(r,2,"менше") && avant_fait(r,2,"другий") &&
        avant_fait(r,3,"довше") && avant_fait(r,3,"перерви") && apres_fait(r,3,"кожен") &&
        cible(r,"доларів") && demande(r,"разом") && entier(r,a) && ir_controle(g,r->un,'<',c)) {
        RefIR temps=convertir(g,d,HEURE,MINUTE);
        RefIR premier=lots_necessaires(r,temps,b);
        RefIR lent=lots_necessaires(r,temps,partager(r,b,nombre(r,2)));
        RefIR rapide=lots_necessaires(r,temps,ir_calcul(g,b,'*',c));
        RefIR parties=ir_calcul(g,ir_calcul(g,premier,'+',lent),'+',rapide);
        RefIR cents=ir_calcul(g,parties,'*',a);
        return partager(r,cents,nombre(r,100));
    }
    if (r->n==3 && !strcmp(x->nom,"очко") && meme_nom(x[1].forme,x->nom) &&
        meme_nom(x[2].forme,x->nom) && avant_fait(r,0,"першій") && avant_fait(r,0,"грі") &&
        avant_fait(r,1,"набрала набрав") && avant_fait(r,2,"менше") &&
        avant_fait(r,2,"другій") && apres_fait(r,2,"менше") && apres_fait(r,2,"першій") &&
        demande(r,"загалом") && demande(r,"набрали") && demande(r,"першій") && demande(r,"другій") &&
        x[1].debut>=3 && x[2].debut>=3 && entier(r,a) && entier(r,b) && entier(r,c)) {
        const char *nom1=mot_recit(r->c,x[1].debut-3);
        const char *nom2=mot_recit(r->c,x[2].debut-3);
        unsigned i=r->question;
        while (i<r->c->t.n && strcmp(mot_recit(r->c,i),"набрали")) ++i;
        if (!strcmp(nom1,nom2) || strcmp(mot_recit(r->c,i+1),nom1) ||
            strcmp(mot_recit(r->c,i+6),nom2) || !apres_fait(r,2,nom1) ||
            !avant_fait(r,2,nom2)) return 0;
        RefIR score=retirer(r,a,b);
        return ir_calcul(g,score,'+',retirer(r,score,c));
    }
    if (r->n==3 && x->devise && x->devise==x[1].devise && !strcmp(x[2].nom,"раз") &&
        avant_fait(r,0,"першій") && avant_fait(r,0,"програв програла") &&
        avant_fait(r,1,"другій") && avant_fait(r,1,"виграв виграла") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"удвічі вдвічі") &&
        avant_fait(r,2,"третій") && avant_fait(r,2,"програв програла") &&
        apres_fait(r,2,"подвійну") && apres_fait(r,2,"першого") &&
        apres_fait(r,2,"програшу") && demande(r,"програв програла") &&
        demande(r,"середньому") && demande(r,"чистому чистий чистих")) {
        RefIR doublee=multiplier_par(r,a,2);
        RefIR gain=ir_calcul(g,doublee,'+',b);
        RefIR pertes=ir_calcul(g,a,'+',ir_calcul(g,doublee,'*',c));
        RefIR net=retirer(r,pertes,gain);
        return partager(r,net,nombre(r,3));
    }
    return 0;
}

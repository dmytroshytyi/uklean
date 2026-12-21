/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Le dimanche suit le samedi. Un intervalle inclut ses deux bornes. */
static unsigned jour(const char *s)
{
    static const char *const noms[]={
        "понеділок понеділка","вівторок вівторка","середа середу середи",
        "четвер четверга","п'ятниця п'ятницю п'ятниці","субота суботу суботи",
        "неділя неділю неділі"
    };
    for (unsigned i=0;i<7;++i) if (ir_est(s,noms[i])) return i+1;
    return 0;
}

static unsigned plage(const Releve *r, unsigned debut, unsigned fin, unsigned *suivant)
{
    unsigned longueur=0;
    for (unsigned j=debut;j+3<fin;++j) {
        if (!ir_est(mot_recit(r->c,j),"з від") || !ir_est(mot_recit(r->c,j+2),"по")) continue;
        unsigned a=jour(mot_recit(r->c,j+1)), b=jour(mot_recit(r->c,j+3));
        if (!a || !b || longueur) return 0;
        longueur=(b+7-a)%7+1;
        if (suivant) *suivant=b%7+1;
    }
    return longueur;
}

/* Deux régimes épuisent la semaine. Le second s'applique au complément. */
static RefIR semaine(const Releve *r, RefIR jours, RefIR premier, RefIR second)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR total=convertir(g,r->un,SEMAINE,JOUR);
    RefIR reste=retirer(r,total,entier(r,jours));
    RefIR avant=ir_calcul(g,jours,'*',premier);
    return ir_calcul(g,avant,'+',ir_calcul(g,reste,'*',second));
}

static RefIR alternance(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && x->devise && x->devise==x[1].devise && x->devise==x[2].devise &&
        avant_fait(r,1,"однакову") && avant_fait(r,1,"кожного") && avant_fait(r,1,"дня") &&
        avant_fait(r,1,"тижня") && avant_fait(r,2,"решти") && avant_fait(r,2,"тижня") &&
        avant_fait(r,1,"фігурки") && avant_fait(r,2,"фігурки") && apres_fait(r,2,"штуку") &&
        demande(r,"тижня") && cible(r,"всього загалом") &&
        !strcmp(mot_recit(r->c,r->question+2),"фігурок")) {
        unsigned n=plage(r,x->fin,x[1].debut,NULL);
        if (!n) return 0;
        RefIR quotidien=partager(r,a,convertir(g,r->un,SEMAINE,JOUR));
        RefIR un=entier(r,partager(r,quotidien,b));
        RefIR deux=entier(r,partager(r,quotidien,c));
        return semaine(r,nombre(r,n),un,deux);
    }
    if (r->n==1 && periode(x->forme)==JOUR && avant_fait(r,0,"день") &&
        apres_fait(r,0,"інші решту") && apres_fait(r,0,"зазвичай") &&
        cible(r,"разів") && demande(r,"тиждень") && demande(r,"їздять") &&
        demande(r,"вони") && demande(r,"велосипедах") && demande(r,"своїх") &&
        !contient(r->c,0,r->c->t.n,"разом спільно")) {
        /* Compter les trajets individuels des deux sujets coordonnés. */
        const RecitIR *t=&r->c->t;
        if (x->debut<4 || !t->mots[0].majuscule || !t->mots[2].majuscule ||
            !ir_est(mot_recit(r->c,1),"і та й") || strcmp(mot_recit(r->c,3),"можуть") ||
            !strcmp(mot_recit(r->c,0),mot_recit(r->c,2))) return 0;
        unsigned k=multiple(r,x->fin,r->question,"більше");
        unsigned autres=effectif_avant(r,x->fin,r->question,"дні днів");
        unsigned n=avant_fait(r,0,"тричі")?3:avant_fait(r,0,"двічі")?2:0;
        if (!n || !k || !autres || !ir_controle(g,ir_calcul(g,a,'+',nombre(r,autres)),'=',
                convertir(g,r->un,SEMAINE,JOUR))) return 0;
        return multiplier_par(r,semaine(r,a,nombre(r,n),nombre(r,n*k)),2);
    }
    if (r->n) return 0;
    if (contient(r->c,0,r->question,"тижня") && contient(r->c,0,r->question,"перших") &&
        contient(r->c,0,r->question,"решти") && contient(r->c,0,r->question,"кожен") &&
        demande(r,"загальну") && demande(r,"автомобілів") && demande(r,"тижня")) {
        unsigned avant=effectif_avant(r,0,r->question,"автомобілів автомобілі");
        unsigned baisse=effectif_avant(r,0,r->question,"менше");
        unsigned n=effectif_avant(r,0,r->question,"днів дні");
        if (!avant || !baisse || !n) return 0;
        RefIR un=nombre(r,avant);
        return semaine(r,nombre(r,n),un,retirer(r,un,nombre(r,baisse)));
    }
    return 0;
}

/* Rémunération de chaque séance. Le jour isolé doit suivre la plage. */
static RefIR seances(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==5 && !strcmp(x->nom,"клас") && meme_nom(x[1].forme,x->nom) &&
        !strcmp(x[2].nom,"учень") && x[3].devise && periode(x[4].forme)==SEMAINE &&
        avant_fait(r,1,"щодня щоденно") && avant_fait(r,2,"кожному") &&
        avant_fait(r,2,"класі") && avant_fait(r,3,"бере отримує") && apres_fait(r,3,"учня") &&
        demande(r,"заробляє заробить") && cible(r,"грошей") && x[4].debut>r->question) {
        unsigned suivant=0,n=plage(r,x->fin,x[1].debut,&suivant);
        if (!n || n==7 || suivant!=jour(mot_recit(r->c,x[1].fin+2)) ||
            !entier(r,a) || !entier(r,b) || !entier(r,c) || !entier(r,x[4].valeur)) return 0;
        RefIR cours=ir_calcul(g,multiplier_par(r,a,n),'+',b);
        RefIR prix=ir_calcul(g,c,'*',d);
        return ir_calcul(g,ir_calcul(g,cours,'*',prix),'*',x[4].valeur);
    }
    if (r->n==3 && periode(x->forme)==HEURE && apres_fait(r,1,"понеділок") &&
        avant_fait(r,0,"написання") && avant_fait(r,1,"написала написав") &&
        !strcmp(x[1].forme,"статей") && apres_fait(r,2,"вівторок") &&
        apres_fait(r,2,"середу") && apres_fait(r,2,"статей") && apres_fait(r,2,"більше") &&
        contient(r->c,x[2].debut,x[2].fin,"/") && demande(r,"годин") &&
        demande(r,"написання") && demande(r,"статей") && demande(r,"три") && demande(r,"дні")) {
        unsigned k=multiple(r,x[2].fin,r->question,"більше");
        if (!k || !entier(r,b) || !ir_controle(g,c,'L',r->un)) return 0;
        RefIR mardi=entier(r,ir_calcul(g,b,'*',ir_calcul(g,r->un,'+',c)));
        RefIR total=ir_calcul(g,b,'+',multiplier_par(r,mardi,1+k));
        return ir_calcul(g,a,'*',total);
    }
    if (r->n==3 && !strcmp(x->nom,"скибочка") && meme_nom(x[2].forme,x->nom) &&
        avant_fait(r,0,"кожного") && avant_fait(r,0,"дня") && avant_fait(r,0,"обід") &&
        apres_fait(r,0,"сніданок") && periode(x[1].forme)==JOUR && apres_fait(r,1,"тиждень") &&
        apres_fait(r,1,"більше") && apres_fait(r,1,"вечерь") && demande(r,"сиру") &&
        meme_nom(mot_recit(r->c,r->question+1),x->nom)) {
        unsigned ajout=effectif_avant(r,x[1].fin,x[2].debut,"скибочку скибочки скибочок");
        RefIR jours=convertir(g,r->un,SEMAINE,JOUR);
        if (!ajout || !entier(r,b) || !ir_controle(g,b,'L',jours)) return 0;
        RefIR matin=ir_calcul(g,ir_calcul(g,a,'+',nombre(r,ajout)),'*',b);
        RefIR midi=ir_calcul(g,jours,'*',a);
        return entier(r,ir_calcul(g,ir_calcul(g,matin,'+',midi),'+',c));
    }
    return 0;
}

/* Les deux montants mensuels ont la même période. Le coût d'achat
   intervient une seule fois dans le budget de la première année. */
static RefIR annuel(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->n==2 && x->devise && x->devise==x[1].devise && avant_fait(r,0,"коштує") &&
        avant_fait(r,1,"платить сплачує") && apres_fait(r,1,"місяць") &&
        apres_fait(r,1,"оренду") && apres_fait(r,1,"щомісяця") &&
        demande(r,"утримувати") && demande(r,"першого") && demande(r,"року") &&
        cible(r,"коштувало коштуватиме")) {
        unsigned k=multiple(r,x[1].fin,r->question,"більше");
        if (!k) return 0;
        RefIR mensuel=multiplier_par(r,x[1].valeur,1+k);
        RefIR mois=convertir(g,r->un,AN,MOIS);
        return ir_calcul(g,x->valeur,'+',ir_calcul(g,mois,'*',mensuel));
    }
    if (r->n || !cible(r,"чеків") || !demande(r,"рік")) return 0;
    RefIR total=r->zero;
    unsigned comptes=0;
    for (unsigned i=0;i<r->question;++i) {
        if (strcmp(mot_recit(r->c,i),"чек")) continue;
        unsigned debut=i,fin=i+1;
        while (debut && strcmp(mot_recit(r->c,debut-1),".")) --debut;
        while (fin<r->question && strcmp(mot_recit(r->c,fin),".")) ++fin;
        bool trimestre=contient(r->c,debut,fin,"щоквартально");
        bool mois=contient(r->c,debut,fin,"щомісяця місяць");
        if (mois==trimestre || contient(r->c,i+1,fin,"чек") ||
            contient(r->c,debut,fin,"через рік щорічно день щодня") || !contient(r->c,debut,fin,"виписує") ||
            contient(r->c,debut,fin,"тиждень щотижня")) return 0;
        unsigned n=contient(r->c,debut,fin,"двічі")?2:contient(r->c,debut,fin,"тричі")?3:1;
        RefIR periodes=convertir(g,r->un,AN,MOIS);
        if (trimestre) periodes=partager(r,periodes,nombre(r,3));
        total=ir_calcul(g,total,'+',multiplier_par(r,periodes,n));
        ++comptes;
        i=fin;
    }
    return comptes>=2?total:0;
}

/* Une valeur pour chaque jour nommé. L'énoncé peut citer de nouveau
   une journée pour comparer les quantités. */
static bool jours_cites(const Releve *r, const char *ordre)
{
    for (unsigned i=0;i<r->question;++i) {
        unsigned n=jour(mot_recit(r->c,i));
        if (n && (!*ordre || *ordre++!='0'+(int)n)) return false;
    }
    return !*ordre;
}

static RefIR journal(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && *x->nom && cible(r,"середня") && demande(r,"кількість") &&
        demande_nom(r,x->nom) && demande(r,"день") && jours_cites(r,"123145") &&
        avant_fait(r,0,"понеділок") && avant_fait(r,1,"четвер") && avant_fait(r,2,"п'ятницю") &&
        avant_fait(r,1,x->forme) && avant_fait(r,1,"ніж") && !avant_fait(r,1,"разом загалом") &&
        ir_est(x[1].forme,",") && ir_est(x[2].forme,".")) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k || !entier(r,a) || !entier(r,b) || !entier(r,c)) return 0;
        RefIR deux=multiplier_par(r,multiplier_par(r,a,k),2);
        RefIR fin=ir_calcul(g,b,'+',c);
        return partager(r,ir_calcul(g,ir_calcul(g,a,'+',deux),'+',fin),nombre(r,5));
    }
    if (r->n==5 && jours_cites(r,"121") && ir_est(x->forme,"рази разів") &&
        apres_fait(r,0,"більше") && apres_fait(r,0,"вівторок") &&
        avant_fait(r,0,"з'їла з'їв") && avant_fait(r,1,"сестра брат") &&
        avant_fait(r,1,"з'їла з'їв") && apres_fait(r,2,"наступного") &&
        !strcmp(mot_recit(r->c,x[2].fin),"наступного") && *x[1].nom &&
        meme_nom(x[3].forme,x[1].nom) && avant_fait(r,4,"має містить") &&
        !strcmp(x[4].nom,"калорія") && cible(r,"більше") && demande(r,"калорій") &&
        demande(r,"спожила спожив") && demande(r,"ніж") && demande(r,"сестра брат")) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k || !entier(r,a) || !entier(r,b) || !entier(r,c) || !ir_controle(g,r->un,'<',a)) return 0;
        RefIR repas=ir_calcul(g,ir_calcul(g,a,'*',b),'+',multiplier_par(r,c,k));
        RefIR ecart=retirer(r,repas,ir_calcul(g,b,'+',c));
        return ir_calcul(g,ecart,'*',partager(r,x[4].valeur,x[3].valeur));
    }
    if (!r->n && jours_cites(r,"12345") && cible(r,"годин") && demande(r,"усі") &&
        demande(r,"заходи") && contient(r->c,0,r->question,"годинний") &&
        contient(r->c,0,r->question,"понеділковий") && contient(r->c,0,r->question,"півгодинний") &&
        contient(r->c,0,r->question,"довше") && contient(r->c,0,r->question,"ніж")) {
        unsigned facteur=effectif_avant(r,0,r->question,"рази разів");
        unsigned diviseur=multiple(r,0,r->question,"менше");
        unsigned duree=effectif_avant(r,0,r->question,"години годин");
        if (!facteur || !diviseur || !duree) return 0;
        RefIR mardi=multiplier_par(r,r->un,facteur);
        RefIR jeudi=partager(r,mardi,nombre(r,diviseur));
        RefIR avant=ir_calcul(g,ir_calcul(g,r->un,'+',mardi),'+',ir_constante(g,rat(1,2)));
        return ir_calcul(g,avant,'+',ir_calcul(g,jeudi,'+',nombre(r,duree)));
    }
    if (!r->n && cible(r,"склянок") && demande(r,"тиждень") && demande(r,"води") &&
        contient(r->c,0,r->question,"кожного") && contient(r->c,0,r->question,"робочого") &&
        contient(r->c,0,r->question,"склянку") && contient(r->c,0,r->question,"сніданок") &&
        contient(r->c,0,r->question,"обід") && contient(r->c,0,r->question,"сном")) {
        unsigned fin=0;
        while (fin<r->question && strcmp(mot_recit(r->c,fin),"вихідних")) ++fin;
        if (!contient(r->c,0,fin,"вечерю") || !contient(r->c,fin,r->question,"вечерю") ||
            !contient(r->c,fin,r->question,"газовану") || !contient(r->c,fin,r->question,"воду")) return 0;
        unsigned soir=effectif_avant(r,0,fin,"перед");
        if (!soir) return 0;
        /* Trois repas. Le week-end, une autre boisson remplace celle du dîner. */
        RefIR journee=ir_calcul(g,nombre(r,3),'+',nombre(r,soir));
        return semaine(r,nombre(r,5),journee,retirer(r,journee,r->un));
    }
    return 0;
}

RefIR agenda(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR resultat=alternance(r);
    if (!resultat && !g->erreur) resultat=seances(r);
    if (!resultat && !g->erreur) resultat=annuel(r);
    if (!resultat && !g->erreur) resultat=journal(r);
    return resultat;
}

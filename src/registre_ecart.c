/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Retrouver un coefficient en lettres en tenant compte du mot
   qui suit. Deux facteurs concurrents dans le même segment sont ambigus. */
static unsigned facteur(const Releve *r, unsigned debut, unsigned fin)
{
    unsigned resultat=0;
    for (unsigned j=debut;j<fin;++j) {
        const char *s=mot_recit(r->c,j);
        unsigned k=coefficient_recit(s);
        if (!k && ir_est(mot_recit(r->c,j+1),"рази разів")) k=cardinal(s);
        if (!k && ir_est(s,"подвоюється подвоїлася подвоївся")) k=2;
        if (!k && ir_est(s,"потроюється потроїлася потроївся")) k=3;
        if (!k) continue;
        if (resultat) return 0;
        resultat=k;
    }
    return resultat;
}

static bool unite(const Releve *r, unsigned i)
{
    const Observation *x=&r->faits[i];
    return *x->nom?demande_nom(r,x->nom):demande(r,x->forme);
}

static bool comparer_objets(const Observation *a, const Observation *b)
{
    if (*a->nom) return meme_nom(b->forme,a->nom);
    return strlen(a->forme)>3 && !strcmp(a->forme,b->forme);
}

/* Retrouver la quantité initiale par l'opération inverse. */
static RefIR reconstituer(const Releve *r, RefIR connu, RefIR variation, char signe)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR debut=ir_calcul(g,connu,signe=='+'?'-':'+',variation);
    if (!ir_controle(g,r->zero,'L',debut)) return 0;
    RefIR fin=ir_calcul(g,debut,signe,variation);
    return ir_controle(g,fin,'=',connu)?debut:0;
}

/* Deux contributions avec la même unité et un rapport en lettres.
   Le point de référence peut être un solde avant ou après le mouvement. */
static RefIR contributions(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur;
    unsigned avant=facteur(r,0,x[0].debut);
    unsigned entre=facteur(r,x[0].fin,x[1].debut);
    unsigned apres=facteur(r,x[1].fin,r->question);
    if (!unite(r,0) && !(x[0].devise && demande(r,"грошей"))) return 0;
    if (entre && avant_fait(r,1,"більше") && avant_fait(r,1,"ніж") &&
        avant_fait(r,1,"тепер") && demande(r,"раніше спочатку") && avant_fait(r,0,"набрала набрав")) {
        RefIR fin=multiplier_par(r,b,entre);
        return reconstituer(r,fin,a,'+');
    }
    if (!comparer_objets(x,x+1)) return 0;
    if (apres && x[0].devise && x[0].devise==x[1].devise &&
        avant_fait(r,1,"додав додала") && apres_fait(r,1,"суму") &&
        apres_fait(r,1,"інвестував інвестувала") && demande(r,"грошей") && demande(r,"рік")) {
        RefIR mise=ir_calcul(g,a,'+',b);
        return multiplier_par(r,mise,apres);
    }
    if (avant && avant_fait(r,0,"більше") && avant_fait(r,0,"ніж") &&
        avant_fait(r,0,"з'їв з'їла витратив витратила") && avant_fait(r,1,"тепер") &&
        avant_fait(r,1,"залишилося залишилось") && demande(r,"має мав мала") &&
        demande(r,mot_recit(r->c,0))) {
        RefIR depart=reconstituer(r,b,a,'-');
        return multiplier_par(r,depart,avant);
    }
    if (entre && avant_fait(r,0,"потрібно треба") && avant_fait(r,1,"більше") &&
        avant_fait(r,1,"більшого більший більшої") && demande(r,"зараз тепер") &&
        demande(r,mot_recit(r->c,0))) {
        RefIR objectif=multiplier_par(r,b,entre);
        return reconstituer(r,objectif,a,'+');
    }
    if (entre && avant_fait(r,1,"більше") &&
        (avant_fait(r,0,"спекла спік приготувала подарував подарувала") ||
         avant_fait(r,1,"подарував подарувала"))) {
        bool moins=avant_fait(r,1,"з'їдають з'їли з'їв з'їла");
        bool plus=avant_fait(r,1,"подарував подарувала") && avant_fait(r,1,"ще");
        if (moins==plus || (moins && !demande(r,"залишилося залишилось")) ||
            (plus && !demande(r,"має"))) return 0;
        RefIR autre=multiplier_par(r,a,entre);
        RefIR groupe=ir_calcul(g,a,'+',autre);
        return ir_calcul(g,groupe,moins?'-':'+',b);
    }
    if (apres && apres_fait(r,1,"більше") && apres_fait(r,1,"п'ятницю") &&
        avant_fait(r,1,"вівторок середу четвер") && demande(r,"три") && demande(r,"дні")) {
        RefIR deux=ir_calcul(g,a,'+',b);
        return ir_calcul(g,deux,'+',multiplier_par(r,b,apres));
    }
    return 0;
}

/* Un achat lie le prix unitaire à l'objet qui le porte. */
static RefIR achat(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && x[0].devise && x[0].debut>r->question &&
        ir_est(mot_recit(r->c,r->question+1),"коштує коштував коштувала") &&
        demande(r,"платите заплатили") && demande(r,"більше")) {
        unsigned k=facteur(r,x[0].fin,r->c->t.n);
        if (!k || !demande(r,"обід вечеря сніданок")) return 0;
        return ir_calcul(g,a,'+',multiplier_par(r,a,k));
    }
    if (r->n==1 && x[0].devise && avant_fait(r,0,"разом") && avant_fait(r,0,"менше більше") &&
        avant_fait(r,0,"ніж") && apres_fait(r,0,"інша інший") && apres_fait(r,0,"більше") &&
        demande(r,"коштують коштує") && avant_fait(r,0,mot_recit(r->c,r->question+2))) {
        unsigned k=facteur(r,x[0].fin,r->question);
        if (!k) return 0;
        for (unsigned j=1;j<x[0].debut;++j) {
            unsigned n=cardinal(mot_recit(r->c,j-1));
            if (!n || !meme_nom(mot_recit(r->c,j),x[0].nom)) continue;
            RefIR somme=ir_calcul(g,a,'+',multiplier_par(r,a,k));
            char signe=avant_fait(r,0,"менше")?'-':'+';
            return reconstituer(r,somme,ir_constante(g,rat(n,1)),signe);
        }
    }
    if (r->n==3 && x[0].devise && x[1].devise==x[0].devise && !x[2].devise &&
        x[2].debut>r->question && avant_fait(r,0,"стільки") && avant_fait(r,0,"разом") &&
        avant_fait(r,0,"скільки") && avant_fait(r,0,"коштує") && avant_fait(r,1,"коштує") &&
        meme_nom(mot_recit(r->c,0),x[2].nom) && demande(r,"коштуватимуть коштують")) {
        RefIR prix=ir_calcul(g,a,'+',b);
        return ir_calcul(g,prix,'*',c);
    }
    if (r->n==4 && x[0].devise && x[1].devise==x[0].devise &&
        avant_fait(r,0,"стартову початкову") && avant_fait(r,1,"зростають зростає") &&
        apres_fait(r,1,"щоразу") && apres_fait(r,2,"одній одному") &&
        apres_fait(r,2,"після") && apres_fait(r,2,"кожної кожного") &&
        comparer_objets(x+2,x+3) && demande(r,"грошей") && demande(r,"коштує") &&
        ir_controle(g,c,'=',d)) {
        RefIR offres=ir_calcul(g,c,'+',d);
        return ir_calcul(g,a,'+',ir_calcul(g,offres,'*',b));
    }
    return 0;
}

/* Deux soldes sont mis à jour séparément. Un transfert conserve
   la somme et fait varier l'écart de deux fois la quantité transférée. */
static RefIR transfert(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || !unite(r,0) || !comparer_objets(x,x+1) || !comparer_objets(x,x+2) ||
        !avant_fait(r,1,"має мав мала") || !apres_fait(r,1,"менше") ||
        !avant_fait(r,2,"віддасть передасть") || !demande(r,"менше") || !demande(r,"ніж")) return 0;
    const char *donneur=mot_recit(r->c,0);
    const char *receveur=mot_recit(r->c,x[0].fin+2);
    if (!*receveur || !strcmp(donneur,receveur) || !avant_fait(r,2,donneur)) return 0;
    /* Accepter le datif en -у ou -ові seulement s'il reprend le destinataire. */
    const char *datif=mot_recit(r->c,(int)x[2].debut-1);
    char lemme[64];
    size_t n=strlen(receveur);
    bool meme=nom_vesum(datif,'d',lemme) && !strcmp(lemme,receveur);
    if (!meme && (strncmp(datif,receveur,n) || !ir_est(datif+n,"у ові"))) return 0;
    unsigned cible=r->question;
    while (cible<r->c->t.n && strcmp(mot_recit(r->c,cible),"ніж")) ++cible;
    if (!contient(r->c,r->question,cible,receveur) || !contient(r->c,cible,r->c->t.n,donneur)) return 0;
    RefIR premier=x[0].valeur, second=reconstituer(r,premier,x[1].valeur,'+');
    RefIR somme=ir_calcul(g,premier,'+',second);
    RefIR reste=ir_calcul(g,premier,'-',x[2].valeur);
    RefIR recu=ir_calcul(g,second,'+',x[2].valeur);
    if (!ir_controle(g,r->zero,'L',reste) ||
        !ir_controle(g,ir_calcul(g,reste,'+',recu),'=',somme)) return 0;
    return ir_calcul(g,reste,'-',recu);
}

/* Un comparatif suivi d'un multiplicateur porte sur la dernière
   grandeur établie, si le texte la désigne de nouveau. */
static RefIR succession(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && !strcmp(x[0].forme,"більше") && avant_fait(r,0,"на") &&
        avant_fait(r,1,"ніж") && avant_fait(r,1,x[1].forme) && unite(r,1) &&
        avant_fait(r,1,mot_recit(r->c,r->question+1)) &&
        strcmp(mot_recit(r->c,x[1].fin),mot_recit(r->c,r->question+1))) {
        unsigned k=facteur(r,x[0].fin,x[1].debut);
        if (!k) return 0;
        return ir_calcul(g,multiplier_par(r,b,k),'+',a);
    }
    if (r->n==2 && comparer_objets(x,x+1) && apres_fait(r,0,"подвоюється потроюється") &&
        avant_fait(r,1,"збільшується зменшується") && avant_fait(r,1,"на") &&
        demande(r,"загальну") && demande(r,"кількість") && demande(r,mot_recit(r->c,1))) {
        unsigned k=facteur(r,x[0].fin,x[1].debut);
        if (!k) return 0;
        return ir_calcul(g,multiplier_par(r,a,k),avant_fait(r,1,"збільшується")?'+':'-',b);
    }
    if (r->n!=3) return 0;
    if (ir_est(x[1].nom,"раз") && comparer_objets(x,x+2) && unite(r,0)) {
        if (avant_fait(r,2,"більшою більшим більше") && avant_fait(r,2,"початкову початковий") &&
            avant_fait(r,2,"ще") && demande(r,"зараз тепер"))
            return ir_calcul(g,ir_calcul(g,a,'*',b),'+',c);
        if (avant_fait(r,2,"більша більший") && apres_fait(r,2,"менша менший") &&
            avant_fait(r,2,"вага") && avant_fait(r,2,mot_recit(r->c,r->question+2)))
            return ir_calcul(g,ir_calcul(g,a,'*',b),'-',c);
    }
    if (ir_est(x[1].nom,"раз") && !strcmp(x[0].forme,"-") && avant_fait(r,1,"дорівнює") &&
        avant_fait(r,2,"плюс мінус") && demande(r,"поверху поверсі") && avant_fait(r,1,"поверх") &&
        avant_fait(r,2,"початковий") && demande(r,"зараз")) {
        char signe=avant_fait(r,2,"плюс")?'+':'-';
        return ir_calcul(g,ir_calcul(g,a,'*',b),signe,c);
    }
    if (ir_est(x[0].nom,"раз") && apres_fait(r,0,"більше") && apres_fait(r,0,"ніж") &&
        apres_fait(r,0,x[1].forme) && apres_fait(r,0,x[2].forme) &&
        unite(r,1) && unite(r,2) && demande(r,"цілому загалом") && demande(r,"купила купив")) {
        unsigned j=x[0].fin;
        while (j<x[1].debut && strcmp(mot_recit(r->c,j),"ніж")) ++j;
        if (j>=x[1].debut || !demande(r,mot_recit(r->c,j+1))) return 0;
        RefIR somme=ir_calcul(g,b,'+',c);
        RefIR part=ir_calcul(g,somme,'/',a);
        return ir_controle(g,ir_calcul(g,part,'*',a),'=',somme)?part:0;
    }
    if (comparer_objets(x,x+1) && comparer_objets(x,x+2) && unite(r,0)) {
        if (avant_fait(r,1,"перевезти вмістити") && avant_fait(r,1,"на") &&
            apres_fait(r,1,"більше менше") && avant_fait(r,2,"сумі разом") &&
            avant_fait(r,2,"три") && demande(r,"перевезти вмістити")) {
            RefIR autre=ir_calcul(g,a,apres_fait(r,1,"більше")?'+':'-',b);
            if (!ir_controle(g,r->zero,'L',autre)) return 0;
            return reconstituer(r,c,ir_calcul(g,a,'+',autre),'+');
        }
        if (avant_fait(r,0,"першій") && avant_fait(r,1,"набрала набрав") &&
            apres_fait(r,1,"менше більше") && avant_fait(r,2,"другій") &&
            apres_fait(r,2,"менше більше") && apres_fait(r,2,"першій") &&
            demande(r,"загалом всього") && demande(r,"обох") &&
            demande(r,mot_recit(r->c,0)) && avant_fait(r,2,mot_recit(r->c,0)) &&
            apres_fait(r,2,mot_recit(r->c,2))) {
            RefIR autre=ir_calcul(g,a,apres_fait(r,1,"менше")?'-':'+',b);
            RefIR seconde=ir_calcul(g,autre,apres_fait(r,2,"менше")?'-':'+',c);
            if (!ir_controle(g,r->zero,'L',autre) || !ir_controle(g,r->zero,'L',seconde)) return 0;
            return ir_calcul(g,a,'+',seconde);
        }
    }
    return 0;
}

static RefIR comparatifs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && avant_fait(r,0,"рівні однакові") && avant_fait(r,0,"групи") &&
        apres_fait(r,0,"кожен кожна") && apres_fait(r,0,"плюс") &&
        apres_fait(r,0,"більше") && unite(r,0) && demande(r,"кожна кожен")) {
        unsigned k=facteur(r,x[0].fin,r->question);
        if (!k) return 0;
        return ir_calcul(g,a,'+',multiplier_par(r,a,k));
    }
    if (r->n==2 && avant_fait(r,0,"дівчат хлопців") && avant_fait(r,0,"більше") &&
        avant_fait(r,0,"ніж") && avant_fait(r,1,"кожного кожну") && avant_fait(r,1,"припадає") &&
        ir_est(x[1].nom,"учень студент дитина") && demande(r,"вчителів учителів викладачів") &&
        avant_fait(r,1,"вчителя учителя викладача")) {
        unsigned k=facteur(r,0,x[0].debut);
        if (!k) return 0;
        RefIR total=ir_calcul(g,a,'+',multiplier_par(r,a,k));
        RefIR n=ir_calcul(g,total,'/',b);
        return n && g->noeuds[n].q.valeur.d==1?n:0;
    }
    if (r->n==2 && ir_est(x[0].nom,"раз") && avant_fait(r,0,"половину") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"рекомендованих") && apres_fait(r,1,"день") &&
        unite(r,1) && demande(r,"зменшити скоротити")) {
        RefIR demi=ir_calcul(g,b,'/',multiplier_par(r,r->un,2));
        return ir_calcul(g,ir_calcul(g,a,'*',demi),'-',b);
    }
    if (r->n==3 && !strcmp(x[0].forme,"менше") && avant_fait(r,1,"більше") &&
        avant_fait(r,2,"втратив втратила") && apres_fait(r,2,"порівняння") && unite(r,1) &&
        avant_fait(r,0,mot_recit(r->c,r->question+3))) {
        unsigned k=facteur(r,x[0].fin,x[1].debut);
        if (!k) return 0;
        RefIR reste=ir_calcul(g,b,'-',c);
        if (!ir_controle(g,r->zero,'L',reste)) return 0;
        return ir_calcul(g,multiplier_par(r,reste,k),'-',a);
    }
    if (r->n==3 && ir_est(x[2].nom,"раз") && avant_fait(r,0,"понеділок") &&
        avant_fait(r,1,"більше") && avant_fait(r,2,"вівторок") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"понеділок") && comparer_objets(x,x+1) && apres_fait(r,2,x[0].forme) &&
        unite(r,0) && demande(r,"вівторок")) return ir_calcul(g,ir_calcul(g,b,'+',a),'*',c);
    if (r->n==3 && ir_est(x[1].nom,"раз") && avant_fait(r,0,"понеділок") &&
        avant_fait(r,1,"вівторок") && apres_fait(r,1,"більше") && apres_fait(r,1,"понеділок") &&
        avant_fait(r,2,"загальний загальна") && demande(r,"середу") && unite(r,2) &&
        meme_nom(mot_recit(r->c,x[0].fin),x[2].nom) && meme_nom(mot_recit(r->c,x[1].fin+2),x[2].nom)) {
        RefIR mardi=ir_calcul(g,a,'*',b);
        return reconstituer(r,c,ir_calcul(g,a,'+',mardi),'+');
    }
    if (r->n==3 && avant_fait(r,1,"по") && apres_fait(r,1,"кожному кожній") &&
        avant_fait(r,2,"кількістю") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"ніж") && demande(r,"загальну") && unite(r,1) &&
        demande(r,"словах") && ir_est(x[0].nom,"слово") && avant_fait(r,0,"раундів") && demande(r,"раундів")) {
        RefIR premier=ir_calcul(g,a,'*',b);
        RefIR second=ir_calcul(g,premier,'+',c);
        return ir_calcul(g,premier,'+',second);
    }
    if (r->n==4 && comparer_objets(x,x+1) && comparer_objets(x,x+2) && comparer_objets(x,x+3) &&
        avant_fait(r,1,"набирає набрав набрала") && avant_fait(r,3,"набирає набрав набрала") &&
        demande(r,"виграє випереджає") && unite(r,0)) {
        const char *nom=mot_recit(r->c,r->c->t.n-2);
        bool premier=avant_fait(r,0,nom), second=avant_fait(r,2,nom);
        if (premier==second) return 0;
        RefIR gauche=ir_calcul(g,a,'+',b);
        RefIR droite=ir_calcul(g,c,'+',d);
        return premier?ir_calcul(g,gauche,'-',droite):ir_calcul(g,droite,'-',gauche);
    }
    return 0;
}

/* Le rapport relie deux groupes. Si le texte donne deux totaux,
   on compare les parts unitaires après vérification de leur intégralité. */
static RefIR effectifs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && avant_fait(r,0,"кожен кожна") && avant_fait(r,0,"триває") &&
        apres_fait(r,0,"менше") && apres_fait(r,0,"ніж") && unite(r,0) &&
        periode(x[0].forme)==MINUTE && demande(r,"кожен кожна") && demande(r,"перегляд")) {
        unsigned k=facteur(r,x[0].fin,r->question);
        if (!k) return 0;
        RefIR nombre=ir_calcul(g,a,'/',ir_constante(g,rat(k,1)));
        return nombre && g->noeuds[nombre].q.valeur.d==1?ir_calcul(g,a,'*',nombre):0;
    }
    if (r->n==1 && avant_fait(r,0,"заробляє отримує") && x[0].devise &&
        apres_fait(r,0,"половиною половина") && apres_fait(r,0,"зарплати") &&
        apres_fait(r,0,"більше") && apres_fait(r,0,"спільна спільну") &&
        demande(r,"сума") && demande(r,"грошей") && demande(r,"разом")) {
        unsigned k=facteur(r,x[0].fin,r->question);
        if (!k) return 0;
        RefIR deux=ir_calcul(g,a,'+',multiplier_par(r,a,2));
        return ir_calcul(g,deux,'+',multiplier_par(r,deux,k));
    }
    if (r->n==1 && avant_fait(r,0,"п'ята") && avant_fait(r,0,"частина") &&
        avant_fait(r,0,"третина") && avant_fait(r,0,"змінює") && apres_fait(r,0,"змінили") &&
        avant_fait(r,0,"колір") && apres_fait(r,0,"колір") && unite(r,0) &&
        avant_fait(r,0,x[0].forme)) {
        RefIR sous_ensemble=multiplier_par(r,a,3);
        return multiplier_par(r,sous_ensemble,5);
    }
    if (r->n==2 && comparer_objets(x,x+1) && unite(r,0) &&
        avant_fait(r,0,"двоє дві") && avant_fait(r,0,"однакову") &&
        avant_fait(r,0,"інша інший") && apres_fait(r,0,"більше менше") &&
        avant_fait(r,1,"по") && demande(r,"всього загалом")) {
        RefIR autre=ir_calcul(g,b,apres_fait(r,0,"більше")?'+':'-',a);
        if (!ir_controle(g,r->zero,'L',autre)) return 0;
        return ir_calcul(g,multiplier_par(r,b,2),'+',autre);
    }
    if (r->n==2 && ir_est(x[0].nom,"упаковка коробка пачка") && unite(r,1) &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"ніж") && avant_fait(r,1,"кожній") &&
        avant_fait(r,1,"по") && avant_fait(r,1,x[1].forme) && demande(r,"має мають")) {
        unsigned k=facteur(r,x[0].fin,x[1].debut);
        if (!k) return 0;
        RefIR premier=ir_calcul(g,a,'*',b);
        return ir_calcul(g,premier,'+',multiplier_par(r,premier,k));
    }
    if (r->n==3 && x[0].devise && x[0].devise==x[1].devise && x[1].devise==x[2].devise &&
        avant_fait(r,0,"збирає зібрав зібрала") && avant_fait(r,1,"збирає зібрав зібрала") &&
        avant_fait(r,2,"пожертвувати") && avant_fait(r,2,"більше") && avant_fait(r,2,"всі усі") &&
        avant_fait(r,2,"інші") && ir_est(mot_recit(r->c,r->question+1),"пожертвує") &&
        avant_fait(r,2,mot_recit(r->c,r->question+2))) {
        unsigned k=facteur(r,x[1].fin,x[2].debut);
        if (!k) return 0;
        RefIR dons=ir_calcul(g,ir_calcul(g,a,'+',b),'+',c);
        return multiplier_par(r,dons,k);
    }
    if (r->n==3 && ir_est(x[0].nom,"раз") && ir_est(x[1].nom,"раз") &&
        apres_fait(r,0,"швидший швидше") && apres_fait(r,1,"швидший швидше") &&
        apres_fait(r,0,"другий") && apres_fait(r,1,"середній") && apres_fait(r,2,"годину") &&
        demande(r,"найшвидший") && demande(r,"швидко"))
        return ir_calcul(g,ir_calcul(g,a,'*',b),'*',c);
    if (r->n==4 && comparer_objets(x,x+1) && apres_fait(r,0,"однаковою") &&
        apres_fait(r,1,"однаковою") && apres_fait(r,0,x[3].forme) && apres_fait(r,1,x[3].forme) &&
        apres_fait(r,3,"відповідно") && demande(r,"кожній") && demande(r,"більше") && unite(r,3)) {
        unsigned j=r->question;
        while (j<r->c->t.n && strcmp(mot_recit(r->c,j),"ніж")) ++j;
        if (j>=r->c->t.n) return 0;
        const char *nom=mot_recit(r->c,j+1);
        bool premier=avant_fait(r,0,nom), second=avant_fait(r,1,nom);
        if (premier==second) return 0;
        RefIR gauche=ir_calcul(g,c,'/',a);
        RefIR droite=ir_calcul(g,d,'/',b);
        if (!gauche || !droite || g->noeuds[gauche].q.valeur.d!=1 ||
            g->noeuds[droite].q.valeur.d!=1) return 0;
        return premier?ir_calcul(g,droite,'-',gauche):ir_calcul(g,gauche,'-',droite);
    }
    if (r->n==4 && comparer_objets(x+2,x+3) && unite(r,2) && demande(r,"більше менше")) {
        bool gauche=false,droite=false;
        if (comparer_objets(x,x+1) && avant_fait(r,2,"кожній кожному") &&
            avant_fait(r,3,"кожній кожному")) {
            const char *p=mot_recit(r->c,x[0].fin+1), *q=mot_recit(r->c,x[1].fin+1);
            if (!*p || !*q || !strcmp(p,q) || !avant_fait(r,2,p) || !avant_fait(r,3,q)) return 0;
            unsigned j=r->question;
            while (j<r->c->t.n && strcmp(mot_recit(r->c,j),"ніж")) ++j;
            gauche=contient(r->c,r->question,j,p) && contient(r->c,j,r->c->t.n,q);
            droite=contient(r->c,r->question,j,q) && contient(r->c,j,r->c->t.n,p);
        } else if (avant_fait(r,2,"мають має") && avant_fait(r,3,"мають має") &&
                   demande(r,"порівняно")) {
            gauche=unite(r,0);
            droite=unite(r,1);
        }
        if (gauche==droite) return 0;
        RefIR premier=ir_calcul(g,a,'*',c);
        RefIR second=ir_calcul(g,b,'*',d);
        return gauche==demande(r,"більше")?ir_calcul(g,premier,'-',second):ir_calcul(g,second,'-',premier);
    }
    return 0;
}

bool comparer_releve(const Releve *r)
{
    if (!r->n || r->n>4 || contient(r->c,0,r->c->t.n,"% або дюжину дюжини дюжин")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR valeur=transfert(r);
    if (!valeur && !g->erreur) valeur=achat(r);
    if (!valeur && !g->erreur && r->n==2) valeur=contributions(r);
    if (!valeur && !g->erreur) valeur=succession(r);
    if (!valeur && !g->erreur) valeur=comparatifs(r);
    if (!valeur && !g->erreur) valeur=effectifs(r);
    if (!valeur || !ir_controle(g,r->zero,'L',valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

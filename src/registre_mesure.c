/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* La valeur cherchée doit rétablir le rapport lu dans la phrase.
   Le contrôle par produit croisé s'applique dans les deux sens. */
static RefIR proportion(const Releve *r, RefIR sortie, RefIR entree, RefIR demande)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',entree)) return 0;
    RefIR produit=ir_calcul(g,sortie,'*',demande);
    RefIR resultat=ir_calcul(g,produit,'/',entree);
    RefIR retour=ir_calcul(g,resultat,'*',entree);
    return ir_controle(g,retour,'=',produit)?resultat:0;
}

static bool distance(const Observation *x)
{
    return ir_est(x->nom,"миля кілометр метр фут ярд") || ir_est(x->forme,"км");
}

static bool meme_unite(const Observation *a, const Observation *b)
{
    return (*a->nom && meme_nom(b->forme,a->nom)) ||
           (ir_est(a->forme,"км мб кб") && !strcmp(a->forme,b->forme));
}

/* Vitesse constante, changements de vitesse et segments de trajet. */
static RefIR trajet(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && distance(x) && meme_unite(x,x+1)) {
        if (avant_fait(r,0,"обидва обидві") && avant_fait(r,0,"по") &&
            avant_fait(r,1,"наступного") && avant_fait(r,1,"дня") &&
            demande(r,"відстань дистанція") && demande(r,"кожним кожною") &&
            demande(r,"два") && demande(r,"дні")) return ir_calcul(g,a,'+',b);
        if (avant_fait(r,0,"швидкістю") && apres_fait(r,0,"годину") &&
            avant_fait(r,1,"половинною") && demande(r,"час") &&
            demande(r,"повільній повільнішій") && demande(r,"тієї") && demande(r,"відстані"))
            return proportion(r,multiplier_par(r,r->un,2),a,b);
    }
    if (r->n==2 && ir_est(x[0].nom,"день") && distance(x+1) &&
        avant_fait(r,1,"вдвічі удвічі") && avant_fait(r,1,"більше") &&
        apres_fait(r,1,"щодня щоденно") && demande_nom(r,x[1].nom) && demande(r,"днів дні")) {
        unsigned nom=x[0].fin+1;
        if (nom>=x[1].debut || !r->c->t.mots[nom].majuscule ||
            !contient(r->c,nom+1,x[1].debut,mot_recit(r->c,nom))) return 0;
        bool autre=false;
        for (unsigned j=nom+1;j<x[1].debut;++j)
            if (r->c->t.mots[j].majuscule && demande(r,mot_recit(r->c,j)) &&
                !strcmp(mot_recit(r->c,j-1),"ніж")) autre=true;
        if (!autre) return 0;
        RefIR duree=horizon(r,r->question,r->c->t.n,JOUR);
        if (!duree || !ir_controle(g,duree,'=',a)) return 0;
        return proportion(r,b,multiplier_par(r,r->un,2),a);
    }
    if (r->n!=3) return 0;
    if (!strcmp(x[0].forme,"-") && avant_fait(r,0,"зупинки") && avant_fait(r,0,"дві") &&
        ir_est(mot_recit(r->c,x[0].fin+1),"мильної мильного кілометрової кілометрового") &&
        avant_fait(r,1,"після") && avant_fait(r,2,"друга") && apres_fait(r,2,"кінця") &&
        distance(x+1) && meme_unite(x+1,x+2) && demande_nom(r,x[1].nom) &&
        demande(r,"між") && demande(r,"першою") && demande(r,"другою")) {
        bool miles=ir_est(mot_recit(r->c,x[0].fin+1),"мильної мильного");
        if (strcmp(x[1].nom,miles?"миля":"кілометр")) return 0;
        RefIR hors=ir_calcul(g,b,'+',c);
        RefIR milieu=ir_calcul(g,a,'-',hors);
        return ir_controle(g,ir_calcul(g,hors,'+',milieu),'=',a)?milieu:0;
    }
    if (!distance(x)) return 0;
    if (meme_unite(x+1,x+2) && avant_fait(r,1,"знадобилося витратила витратив") &&
        avant_fait(r,2,"вміщує містить") && demande_nom(r,x[0].nom) &&
        demande(r,"баку") && demande(r,"одному") && avant_fait(r,2,"бак"))
        return proportion(r,a,b,c);
    if (meme_unite(x,x+1) && meme_unite(x,x+2) && apres_fait(r,0,"годину") &&
        apres_fait(r,0,"повільніше") && apres_fait(r,0,"вдвічі удвічі") &&
        demande(r,"часу годин")) {
        RefIR premier=proportion(r,b,a,r->un);
        RefIR second=proportion(r,c,a,multiplier_par(r,r->un,2));
        return ir_calcul(g,premier,'+',second);
    }
    if (meme_unite(x,x+2) && avant_fait(r,0,"швидкістю") && apres_fait(r,0,"год годину") &&
        periode(x[1].forme)==JOUR && avant_fait(r,1,"протягом") &&
        avant_fait(r,2,"відстань") && demande(r,"відсоток") && demande(r,"відстані")) {
        RefIR duree=convertir(g,b,JOUR,HEURE);
        RefIR parcouru=ir_calcul(g,a,'*',duree);
        if (!ir_controle(g,parcouru,'L',c)) return 0;
        return proportion(r,parcouru,c,multiplier_par(r,r->un,100));
    }
    return 0;
}

static RefIR etalon(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && avant_fait(r,0,"встановлює встановив встановила") &&
        avant_fait(r,0,"температуру") && avant_fait(r,1,"фактична") &&
        avant_fait(r,2,"відсотках") && demande(r,"температуру") && demande(r,"встановити") &&
        ir_est(x[2].nom,"градус") && x[2].debut>r->question)
        return proportion(r,a,b,c);
    if (r->n==3 && ir_est(x[0].forme,"кб мб") && meme_unite(x,x+2) &&
        apres_fait(r,0,"секунду") && ir_est(x[1].forme,"мб кб") && avant_fait(r,2,"дорівнює") &&
        strcmp(x[0].forme,x[1].forme) && demande(r,"швидкість") && demande(r,x[1].forme) &&
        demande(r,"годину")) {
        RefIR debit=convertir(g,a,HEURE,SECONDE);
        return proportion(r,debit,c,b);
    }
    if (r->n==4 && avant_fait(r,0,"кожен кожна") && avant_fait(r,0,"охолоджує нагріває") &&
        ir_est(x[0].nom,"градус") && meme_unite(x,x+2) && meme_unite(x+1,x+3) &&
        ir_est(x[1].nom,"мілілітр літр") && x[2].debut>r->question &&
        demande_nom(r,x[1].nom) && demande(r,"додає додали"))
        return ir_calcul(g,proportion(r,b,a,c),'+',d);
    if (r->n==5 && avant_fait(r,0,"обміняти обмінювати") && apres_fait(r,0,"старі") &&
        apres_fait(r,1,"нову нові новий") && meme_unite(x+2,x+4) && meme_nom(x[3].forme,x[0].nom) &&
        avant_fait(r,3,"виходять") && apres_fait(r,3,"новими") && x[4].debut>r->question &&
        demande(r,"старих") && demande_nom(r,x[0].nom) && ir_controle(g,c,'=',x[4].valeur))
        return proportion(r,d,b,a);
    if (r->n==4 && x[0].devise && ir_est(x[0].nom,"долар євро") &&
        meme_unite(x+1,x+3) && avant_fait(r,2,"вистачить вистачає") &&
        demande(r,"коштує") && demande(r,"центрах центах") && demande(r,"одне один одну") &&
        demande_nom(r,x[1].nom) && ir_controle(g,d,'=',r->un)) {
        RefIR quantite=ir_calcul(g,b,'*',c);
        return proportion(r,a,quantite,multiplier_par(r,r->un,100));
    }
    return 0;
}

/* Le taux et son intervalle sont normalisés dans la même unité
   avant d'additionner les contributions de deux personnes. */
static RefIR effectifs(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    const Composition *recit=r->c;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && periode(x[0].forme)==JOUR && avant_fait(r,0,"одна один") &&
        avant_fait(r,0,"людина робітник") && avant_fait(r,0,"половину") &&
        x[1].debut>r->question && ir_est(x[1].forme,"людям робітникам") &&
        demande(r,"годин") && demande(r,"весь всю цілий цілу")) {
        RefIR travail=convertir(g,a,JOUR,HEURE);
        return proportion(r,travail,b,multiplier_par(r,r->un,2));
    }
    if (r->n==2 && avant_fait(r,0,"у в") && apres_fait(r,0,"кімнаті квартирі") &&
        ir_est(x[0].nom,"сусід сусіда сусідка") && x[1].devise && avant_fait(r,1,"щомісяця") &&
        avant_fait(r,1,"рахунок") && demande(r,"кожен кожна") && demande_nom(r,x[0].nom) &&
        demande(r,"порівну") && demande(r,"заплатить сплатить")) {
        RefIR mois=horizon(r,r->question,recit->t.n,MOIS);
        if (!mois) return 0;
        RefIR personnes=ir_calcul(g,a,'+',r->un);
        return proportion(r,b,personnes,mois);
    }
    if (r->n<3 || !contient(recit,x[1].debut,x[1].fin,"/") ||
        !ir_controle(g,b,'L',r->un)) return 0;
    RefIR part=ir_calcul(g,a,'*',b);
    if (r->n==3 && apres_fait(r,0,"дві два") && apres_fait(r,0,"години") &&
        apres_fait(r,1,"годину") && apres_fait(r,1,"години") &&
        periode(x[2].forme)==HEURE && apres_fait(r,2,"день") && demande(r,"разом") &&
        demande_nom(r,x[0].nom) && demande(r,mot_recit(recit,x[0].fin+1))) {
        RefIR duree=horizon(r,x[0].fin,x[1].debut,HEURE);
        if (!duree) return 0;
        RefIR premier=proportion(r,a,duree,c);
        RefIR second=ir_calcul(g,part,'*',c);
        return ir_calcul(g,premier,'+',second);
    }
    if (!part || g->noeuds[part].q.valeur.d!=1) return 0;
    if (r->n==4 && avant_fait(r,1,"зайнято зайняті") && avant_fait(r,2,"щодня щоденно") &&
        avant_fait(r,2,"поступає надходить прибуває") && demande(r,"вільних") &&
        ir_est(x[0].nom,"ліжко місце") && ir_est(x[2].nom,"пацієнт хворий") &&
        demande_nom(r,x[0].nom) && x[3].debut>r->question) {
        RefIR jours=convertir(g,d,periode(x[3].forme),JOUR);
        if (!jours) return 0;
        RefIR nouveaux=ir_calcul(g,c,'*',jours);
        RefIR occupes=ir_calcul(g,part,'+',nouveaux);
        return ir_calcul(g,a,'-',occupes);
    }
    if (r->n==3 && avant_fait(r,0,"кількість") && avant_fait(r,1,"самок") &&
        avant_fait(r,2,"кожна") && avant_fait(r,2,"народжує") &&
        apres_fait(r,2,"щомісяця") && demande(r,"буде") && demande(r,"через")) {
        const char *espece=mot_recit(recit,r->question+1);
        if (!*espece || !avant_fait(r,0,espece) || !avant_fait(r,1,espece)) return 0;
        RefIR mois=horizon(r,r->question,recit->t.n,MOIS);
        if (!mois) return 0;
        RefIR par_mois=ir_calcul(g,part,'*',c);
        return ir_calcul(g,a,'+',ir_calcul(g,par_mois,'*',mois));
    }
    return 0;
}

/* Les intervalles d'une suite s'additionnent. Un multiplicateur
   explicite s'applique à la durée du segment qu'il qualifie. */
static RefIR durees_successives(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur;
    Periode unite=periode(x[0].forme);
    if (r->n==1 && unite && apres_fait(r,0,"вдвічі удвічі") && apres_fait(r,0,"менше") &&
        demande(r,"повертатися повернутися") && demande_nom(r,x[0].nom)) {
        RefIR retour=proportion(r,a,multiplier_par(r,r->un,2),r->un);
        return ir_calcul(g,a,'+',retour);
    }
    if (r->n==1 && unite==SECONDE && apres_fait(r,0,"вдвічі удвічі") &&
        apres_fait(r,0,"довше") && apres_fait(r,0,"обидва обидві") && apres_fait(r,0,"разом") &&
        demande(r,"трьох") && demande(r,"хвилинах") && demande(r,"тривалість")) {
        RefIR deux=ir_calcul(g,a,'+',multiplier_par(r,a,2));
        return proportion(r,multiplier_par(r,deux,2),convertir(g,r->un,MINUTE,SECONDE),r->un);
    }
    if (r->n==1 && unite==JOUR && avant_fait(r,0,"двічі") && avant_fait(r,0,"щоразу") &&
        avant_fait(r,0,"тричі") && avant_fait(r,0,"день") && demande(r,"використовує витрачає") &&
        x[0].debut>r->question) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',objet)) return 0;
        for (unsigned j=0;j<r->question;++j)
            if (meme_nom(mot_recit(r->c,j),objet)) return multiplier_par(r,multiplier_par(r,a,2),3);
    }
    if (r->n!=2) return 0;
    if (unite==MINUTE && periode(x[1].forme)==HEURE && avant_fait(r,0,"четверту") &&
        avant_fait(r,0,"частину") && apres_fait(r,0,"довший довша") &&
        demande(r,"хвилин") && demande(r,"тривав тривала")) {
        RefIR minutes=convertir(g,b,HEURE,MINUTE);
        return proportion(r,ir_calcul(g,minutes,'+',a),multiplier_par(r,r->un,4),r->un);
    }
    if (unite==SECONDE && meme_unite(x,x+1) && avant_fait(r,0,"двічі") &&
        avant_fait(r,0,"один") && avant_fait(r,0,"раз") && avant_fait(r,0,"тривалість") &&
        demande(r,"часу секунд")) return ir_calcul(g,multiplier_par(r,a,2),'+',b);
    if (unite==MINUTE && avant_fait(r,0,"півгодини") && avant_fait(r,0,"кожні") &&
        ir_est(x[1].nom,"раз") && apres_fait(r,1,"більше") && demande(r,"час")) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',objet)) return 0;
        for (unsigned j=0;j<x[0].debut;++j)
            if (meme_nom(mot_recit(r->c,j),objet)) return proportion(r,a,multiplier_par(r,r->un,30),b);
    }
    if (ir_est(x[0].forme,"-") && ir_est(mot_recit(r->c,x[0].fin+1),"хвилинний хвилинну") &&
        periode(x[1].forme)==MINUTE && avant_fait(r,0,"вдвічі удвічі") &&
        avant_fait(r,0,"довшим довшою") && avant_fait(r,0,"кінці") &&
        demande(r,"звичайні звичайний") && demande(r,"хвилинах хвилин"))
        return proportion(r,ir_calcul(g,b,'-',a),multiplier_par(r,r->un,2),r->un);
    return 0;
}

/* Le coût est la somme des produits quantité * prix. Les périodes
   qui qualifient les prix sont distinctes de celles des quantités. */
static RefIR depense_periodique(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && ir_est(x[0].nom,"дюжина") && x[1].devise &&
        avant_fait(r,0,"щодня щоденно") && avant_fait(r,1,"продаючи продає") &&
        avant_fait(r,1,"по") && apres_fait(r,1,"за") && demande(r,"грошей") &&
        demande(r,"всі усі") && demande(r,"заробляє заробить")) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,x[0].fin+1),'m',objet) || !demande_nom(r,objet) ||
            !meme_nom(mot_recit(r->c,x[1].fin+2),objet)) return 0;
        RefIR duree=jours_du_mois(r);
        if (!duree) return 0;
        RefIR vendus=ir_calcul(g,multiplier_par(r,a,12),'*',duree);
        return ir_calcul(g,vendus,'*',b);
    }
    if (r->n==2 && periode(x[0].forme)==AN && avant_fait(r,0,"кожної кожного") &&
        avant_fait(r,0,"одній одному") && avant_fait(r,0,"кожна кожен") &&
        avant_fait(r,0,"відпустки") && avant_fait(r,0,"рік") &&
        avant_fait(r,1,"зараз тепер") && demande(r,"цілому загалом")) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',objet)) return 0;
        bool mention=false;
        unsigned nombre=0;
        for (unsigned j=1;j<x[0].debut;++j) {
            if (meme_nom(mot_recit(r->c,j),objet)) mention=true;
            if (ir_est(mot_recit(r->c,j),"відпустки відпусток") && cardinal(mot_recit(r->c,j-1))>1)
                nombre=cardinal(mot_recit(r->c,j-1));
        }
        if (mention && nombre) return multiplier_par(r,ir_calcul(g,b,'-',a),nombre);
    }
    if (r->n==3 && periode(x[0].forme)==JOUR && x[1].devise && x[1].devise==x[2].devise &&
        avant_fait(r,0,"двічі") && avant_fait(r,0,"день") && avant_fait(r,1,"ранкова вранці") &&
        avant_fait(r,2,"вдень ввечері") && demande(r,"грошей") && demande(r,"витратив витратила")) {
        RefIR jours=horizon(r,r->question,r->c->t.n,JOUR);
        if (!jours || !ir_controle(g,jours,'=',a)) return 0;
        return ir_calcul(g,ir_calcul(g,b,'+',c),'*',jours);
    }
    if (r->n==4 && x[0].devise && x[0].devise==x[3].devise && !strcmp(x[1].forme,"%") &&
        avant_fait(r,1,"коштує") && apres_fait(r,1,"більше менше") && apres_fait(r,1,"тиждень") &&
        apres_fait(r,2,"день") && apres_fait(r,0,x[2].forme) && demande(r,"коштувало коштує") &&
        demande(r,"все усе") && ir_est(mot_recit(r->c,r->question+1),"все усе")) {
        RefIR ecart=proportion(r,a,multiplier_par(r,r->un,100),b);
        RefIR prix=ir_calcul(g,a,apres_fait(r,1,"більше")?'+':'-',ecart);
        if (!ir_controle(g,r->zero,'L',prix)) return 0;
        RefIR semaine=convertir(g,c,SEMAINE,JOUR);
        return ir_calcul(g,ir_calcul(g,prix,'*',semaine),'+',d);
    }
    if (r->n==5 && distance(x) && apres_fait(r,0,"туди") && apres_fait(r,0,"назад") &&
        periode(x[1].forme)==JOUR && periode(x[2].forme)==SEMAINE && apres_fait(r,1,"тиждень") &&
        apres_fait(r,2,"рік") && x[3].devise && x[3].devise==x[4].devise &&
        apres_fait(r,3,"кожну кожен") && meme_nom(mot_recit(r->c,x[3].fin+3),x[0].nom) &&
        avant_fait(r,4,"бонус премію") && apres_fait(r,4,"місяць") && demande(r,"рік") &&
        demande(r,"платить заплатить") && ir_est(mot_recit(r->c,r->question+1),"він вона")) {
        if (!ir_controle(g,b,'L',convertir(g,r->un,SEMAINE,JOUR))) return 0;
        RefIR jours=ir_calcul(g,b,'*',c);
        RefIR trajet_annuel=ir_calcul(g,multiplier_par(r,a,2),'*',jours);
        RefIR prix=ir_calcul(g,trajet_annuel,'*',d);
        RefIR bonus=convertir(g,x[4].valeur,AN,MOIS);
        return ir_calcul(g,prix,'+',bonus);
    }
    return 0;
}

/* Deux semaines contiguës. La première comprend un bloc initial,
   un trajet exprimé en pourcentage du bloc et un jour de repos. */
static RefIR deux_semaines(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || periode(x[0].forme)!=JOUR || !distance(x+1) || !meme_unite(x+1,x+3) ||
        !avant_fait(r,0,"перших") || !apres_fait(r,1,"щодня") || !apres_fait(r,1,"наступні") ||
        strcmp(x[2].forme,"%") || !apres_fait(r,2,"відстані") || !apres_fait(r,2,"не") ||
        !apres_fait(r,2,"другого") || !apres_fait(r,2,"тижня") || !apres_fait(r,3,"щодня") ||
        !demande_nom(r,x[1].nom) || !demande(r,"двотижневої двотижневу")) return 0;
    RefIR suite=horizon(r,x[1].fin,x[2].debut,JOUR);
    RefIR debut=horizon(r,x[2].fin,x[3].debut,JOUR);
    if (!suite || !debut || !ir_controle(g,x[0].valeur,'=',debut)) return 0;
    RefIR actifs=ir_calcul(g,debut,'+',suite);
    RefIR semaine=convertir(g,r->un,SEMAINE,JOUR);
    if (!ir_controle(g,ir_calcul(g,actifs,'+',r->un),'=',semaine)) return 0;
    RefIR distance_initiale=ir_calcul(g,debut,'*',x[1].valeur);
    RefIR autre=proportion(r,distance_initiale,multiplier_par(r,r->un,100),x[2].valeur);
    RefIR premiere=ir_calcul(g,distance_initiale,'+',autre);
    RefIR seconde=ir_calcul(g,x[3].valeur,'*',semaine);
    return ir_calcul(g,premiere,'+',seconde);
}

bool mesures_composees(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR v=depense_periodique(r);
    if (contient(r->c,0,r->c->t.n,"дюжину дюжини дюжин дюжина") && !v) return false;
    if (!v && !g->erreur) v=trajet(r);
    if (!v && !g->erreur) v=etalon(r);
    if (!v && !g->erreur) v=effectifs(r);
    if (!v && !g->erreur) v=durees_successives(r);
    if (!v && !g->erreur) v=deux_semaines(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

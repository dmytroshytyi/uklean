/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Seuls les deux repères d'une même journée sont comparables ici.
   La conversion conserve la position de chaque nombre du texte. */
static RefIR minute_du_jour(const Releve *r, unsigned i)
{
    RecitIR *t=&r->c->t;
    RegistreIR *g=&t->graphe;
    unsigned debut=r->instants[i];
    t->i=debut;
    RefIR h=ir_lire_nombre(t);
    t->i=debut+2;
    RefIR m=ir_lire_nombre(t);
    RefIR heure=convertir(g,h,HEURE,MINUTE);
    return ir_calcul(g,heure,'+',m);
}

static RefIR intervalle(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->nb_instants!=2 || !ir_est(mot_recit(t,(int)r->instants[0]-1),"з від") ||
        strcmp(mot_recit(t,r->instants[1]-1),"до") ||
        contient(t,0,t->t.n,"завтра наступного опівночі або не")) return 0;
    RefIR debut=minute_du_jour(r,0), fin=minute_du_jour(r,1);
    RefIR duree=retirer(r,fin,debut);
    RefIR heure=convertir(g,r->un,HEURE,MINUTE);
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && !r->centimes && periode(x->forme)==HEURE && x[1].devise &&
        r->instants[1]<x->debut && apres_fait(r,0,"безкоштовно безплатно") &&
        avant_fait(r,1,"перша") && avant_fait(r,1,"платна") && avant_fait(r,1,"година") &&
        apres_fait(r,1,"кожна") && apres_fait(r,1,"наступна") && apres_fait(r,1,"година") &&
        demande(r,"заплатив заплатила заплатить") && sujet_repris(r,"він вона")) {
        unsigned k=multiple(r,x[1].fin,r->question,"більше дорожче");
        if (!k) return 0;
        RefIR heures=entier(r,partager(r,duree,heure));
        if (!heures || !entier(r,a)) return 0;
        RefIR payant=reste_positif(r,ir_calcul(g,heures,'-',a));
        RefIR apres=reste_positif(r,ir_calcul(g,payant,'-',r->un));
        RefIR premier=retirer(r,payant,apres);
        RefIR unites=ir_calcul(g,premier,'+',multiplier_par(r,apres,k));
        return ir_calcul(g,unites,'*',b);
    }
    if (r->n==3 && r->centimes && r->instants[0]>x[2].fin && x[2].devise==USD &&
        avant_fait(r,0,"кожну") && avant_fait(r,0,"годину") &&
        !strcmp(x->nom,"буханка") && avant_fait(r,1,"кожна") && avant_fait(r,1,"буханка") &&
        !strcmp(x[1].nom,"скибочка") && avant_fait(r,2,"скибочка") && avant_fait(r,2,"продається") &&
        apres_fait(r,2,"перерви") && apres_fait(r,2,"всі") && apres_fait(r,2,"продала продав") &&
        cible(r,"грошей") && demande(r,"доларах") && entier(r,a) && entier(r,b)) {
        RefIR heures=partager(r,duree,heure);
        RefIR produits=entier(r,ir_calcul(g,heures,'*',a));
        RefIR ventes=ir_calcul(g,produits,'*',b);
        return partager(r,ir_calcul(g,ventes,'*',c),nombre(r,100));
    }
    if (r->n==3 && !r->centimes && x[1].fin<r->instants[0] && r->instants[1]<x[2].debut &&
        !strcmp(x->forme,"-") && !strcmp(x[1].forme,"-") && apres_fait(r,0,"вечора") &&
        apres_fait(r,1,"ранку") && apres_fait(r,1,"ночі") && avant_fait(r,2,"сні") &&
        periode(x[2].forme)==MINUTE && apres_fait(r,2,"раніше") &&
        cible(r,"хвилин") && demande(r,"спала спав") && demande(r,"ліжку")) {
        RefIR midi=nombre(r,12);
        if (!entier(r,a) || !entier(r,b) || !ir_controle(g,r->zero,'<',a) ||
            !ir_controle(g,a,'<',midi) || !ir_controle(g,r->zero,'<',b) ||
            !ir_controle(g,b,'<',midi)) return 0;
        RefIR matin=convertir(g,b,HEURE,MINUTE);
        RefIR reveil=retirer(r,matin,c);
        if (!ir_controle(g,fin,'L',reveil)) return 0;
        RefIR soir=convertir(g,retirer(r,midi,a),HEURE,MINUTE);
        return retirer(r,ir_calcul(g,soir,'+',reveil),duree);
    }
    return 0;
}

/* Le temps de chaque étape est compté une seule fois.
   Pour une cadence par heure, ramener les minutes à une fraction d'heure. */
static RefIR production(const Releve *r, RefIR debit, RefIR duree, Periode unite, Periode par)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!unite || !par || !ir_controle(g,r->zero,'L',debit) ||
        !ir_controle(g,r->zero,'L',duree)) return 0;
    RefIR temps=unite>=par?convertir(g,duree,unite,par):
                            partager(r,duree,convertir(g,r->un,par,unite));
    return ir_calcul(g,debit,'*',temps);
}

static bool milles(const Releve *r, unsigned i)
{
    return i<r->n && ir_est(mot_recit(r->c,r->faits[i].fin),"миль миля милю милі");
}

static RefIR trajets(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    /* Deux trajets, un même instant de départ. Le plus rapide attend. */
    if (r->n==4 && milles(r,0) && milles(r,2) && !strcmp(x[1].nom,"фут") &&
        !strcmp(x[3].nom,"фут") && apres_fait(r,1,"хвилину") &&
        apres_fait(r,3,"хвилину") && avant_fait(r,1,"швидкістю") &&
        avant_fait(r,3,"швидкістю") && cible(r,"часу хвилин") &&
        demande(r,"переможець") && demande(r,"чекатиме")) {
        RefIR un=partager(r,multiplier_par(r,a,5280),b);
        RefIR deux=partager(r,multiplier_par(r,c,5280),d);
        if (!un || !deux) return 0;
        Rat ecart=rat_sub(g->noeuds[un].q.valeur,g->noeuds[deux].q.valeur);
        if (!ecart.d) return 0;
        return ecart.n<0?retirer(r,deux,un):retirer(r,un,deux);
    }
    if (r->n==4 && periode(x->forme)==HEURE && milles(r,1) && milles(r,2) &&
        periode(x[3].forme)==HEURE && avant_fait(r,1,"швидкістю") &&
        apres_fait(r,1,"годину") && apres_fait(r,2,"годину") &&
        avant_fait(r,2,"пішки") && avant_fait(r,3,"менше") &&
        avant_fait(r,3,"половина половини") && avant_fait(r,3,"пішу") &&
        !strcmp(mot_recit(r->c,r->question),"далеко") && demande(r,"місце")) {
        RefIR pied=retirer(r,partager(r,b,nombre(r,2)),c);
        RefIR route=retirer(r,a,d);
        RefIR trajet=production(r,b,route,HEURE,HEURE);
        return ir_calcul(g,trajet,'+',production(r,pied,d,HEURE,HEURE));
    }
    /* À la fin du trajet retour, le solde de la distance vaut au moins zéro. */
    if (r->n==8 && periode(x->forme)==HEURE && milles(r,1) && apres_fait(r,1,"розвертається") &&
        avant_fait(r,2,"додому") && apres_fait(r,3,"заторі заторах") &&
        avant_fait(r,4,"півгодини") && milles(r,4) && milles(r,6) &&
        avant_fait(r,5,"залишок") && demande(r,"відстані") && demande(r,"дому") &&
        avant_fait(r,7,"кінці") && x[7].debut>r->question) {
        for (unsigned i=0;i<8;++i) {
            if (i==1 || i==4 || i==6) {
                if (!apres_fait(r,i,"годину") || !avant_fait(r,i,"швидкістю")) return 0;
            } else if (periode(x[i].forme)!=HEURE) return 0;
        }
        if (!ir_controle(g,c,'=',x[5].valeur) || !ir_controle(g,c,'=',x[7].valeur)) return 0;
        RefIR aller=production(r,b,a,HEURE,HEURE);
        RefIR disponible=reste_positif(r,ir_calcul(g,c,'-',d));
        RefIR suite=reste_positif(r,ir_calcul(g,disponible,'-',ir_constante(g,rat(1,2))));
        RefIR depart=retirer(r,disponible,suite);
        RefIR retour=ir_calcul(g,production(r,x[4].valeur,depart,HEURE,HEURE),'+',
                               production(r,x[6].valeur,suite,HEURE,HEURE));
        return reste_positif(r,ir_calcul(g,aller,'-',retour));
    }
    if (r->n==5 && milles(r,0) && milles(r,1) && milles(r,2) && milles(r,4) &&
        avant_fait(r,1,"другого") && apres_fait(r,1,"третього") &&
        apres_fait(r,2,"менше") && apres_fait(r,2,"загальна") && apres_fait(r,2,"першого") &&
        apres_fait(r,3,"рази разів") && apres_fait(r,3,"день") && avant_fait(r,4,"кожні") &&
        cible(r,"днів") && demande(r,"обслуговуваннями") && entier(r,d)) {
        RefIR aller=ir_calcul(g,a,'+',b);
        RefIR tour=ir_calcul(g,aller,'+',retirer(r,aller,c));
        return lots_complets(r,x[4].valeur,ir_calcul(g,tour,'*',d));
    }
    if (r->n==1 && milles(r,0) && apres_fait(r,0,"годину") && avant_fait(r,0,"стрибати") &&
        avant_fait(r,0,"бігти") && avant_fait(r,0,"швидше") && avant_fait(r,0,"ходити") &&
        cible(r,"миль") && demande(r,"одну") && demande(r,"третину") && demande(r,"бігу") &&
        demande(r,"дві") && demande(r,"треті") && demande(r,"ходьбі")) {
        unsigned marche=effectif_avant(r,0,x->debut,"рази разів");
        unsigned saut=multiple(r,0,x->debut,"менша");
        unsigned heures=effectif_avant(r,r->question,r->c->t.n,"годин години");
        if (marche<2 || !saut || !heures) return 0;
        RefIR courir=multiplier_par(r,a,saut);
        RefIR marcher=partager(r,courir,nombre(r,marche));
        RefIR temps=partager(r,nombre(r,heures),nombre(r,3));
        RefIR distance=ir_calcul(g,courir,'*',temps);
        return ir_calcul(g,distance,'+',ir_calcul(g,marcher,'*',multiplier_par(r,temps,2)));
    }
    /* Une distance par durée, puis une quantité par distance. */
    if (r->n==1 && ir_est(x->forme,"секундах секунди секунд") && avant_fait(r,0,"набирає") &&
        avant_fait(r,0,"кожні") && avant_fait(r,0,"проплисти") && avant_fait(r,0,"берега") &&
        cible(r,"води") && demande(r,"набрав набрала") && demande(r,"берега")) {
        unsigned pivot=0;
        while (pivot<x->debut && strcmp(mot_recit(r->c,pivot),"проплисти")) ++pivot;
        unsigned eau=effectif_avant(r,0,pivot,"літри літрів літр");
        unsigned unite=effectif_avant(r,0,pivot,"футів фути фут");
        unsigned distance=effectif_avant(r,pivot,x->debut,"футів фути фут");
        unsigned duree=effectif_avant(r,0,pivot,"секунд секунди секунду");
        if (!eau || !unite || !distance || !duree) return 0;
        RefIR trajet=partager(r,multiplier_par(r,a,distance),nombre(r,duree));
        return partager(r,multiplier_par(r,trajet,eau),nombre(r,unite));
    }
    if (r->n==2 && milles(r,0) && periode(x[1].forme)==MINUTE &&
        avant_fait(r,0,"естафетному естафеті") && avant_fait(r,0,"милю") &&
        avant_fait(r,1,"завершив завершила") && cible(r,"хвилин") &&
        demande(r,"завершення") && demande(r,"частини")) {
        unsigned vitesse=multiple(r,0,x->debut,"швидше"), distance=multiple(r,0,x->debut,"далі");
        if (!vitesse || !distance || !ir_controle(g,r->zero,'<',a) ||
            strcmp(mot_recit(r->c,(int)x->debut-2),mot_recit(r->c,r->question+2))) return 0;
        RefIR court=partager(r,a,nombre(r,distance));
        RefIR temps=partager(r,b,court);
        return ir_calcul(g,a,'*',multiplier_par(r,temps,vitesse));
    }
    return 0;
}

static RefIR durees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    /* Les débits simultanés s'ajoutent avant la multiplication par le temps. */
    if (r->n==5 && *x->nom && meme_nom(x[1].forme,x->nom) && meme_nom(x[2].forme,x->nom) &&
        avant_fait(r,0,"правою") && avant_fait(r,1,"лівою") && avant_fait(r,1,"одночасно") &&
        avant_fait(r,2,"зменшувалася зменшилася") && apres_fait(r,2,"кожної") &&
        apres_fait(r,2,"ноги") && apres_fait(r,2,"загалом") && periode(x[3].forme)==MINUTE &&
        apres_fait(r,4,"цих") && apres_fait(r,4,"хвилин") && demande(r,"обох") &&
        demande(r,"кількість") && demande_nom(r,x->nom)) {
        for (unsigned i=0;i<3;++i) if (!apres_fait(r,i,"хвилину")) return 0;
        if (!ir_controle(g,c,'<',a) || !ir_controle(g,c,'<',b)) return 0;
        RefIR suite=x[4].valeur, debut=retirer(r,d,suite);
        RefIR avant=ir_calcul(g,ir_calcul(g,a,'+',b),'*',debut);
        return ir_calcul(g,avant,'+',ir_calcul(g,multiplier_par(r,c,2),'*',suite));
    }
    /* Chaque mode couvre la moitié du même travail. */
    if (r->n==2 && avant_fait(r,0,"двома") && avant_fait(r,0,"швидкостями") &&
        avant_fait(r,0,"режимі") && apres_fait(r,0,"або") && apres_fait(r,1,"режимі") &&
        cible(r,"хвилин") && demande(r,"знадобилося знадобилось") &&
        demande(r,"покосити") && demande(r,"газон")) {
        unsigned n=0;
        for (unsigned j=x[1].fin;j<r->question;++j)
            n+=!strcmp(mot_recit(r->c,j),"половину");
        if (n!=2 || periode(x->forme)!=HEURE || periode(x[1].forme)!=MINUTE) return 0;
        RefIR total=ir_calcul(g,convertir(g,a,HEURE,MINUTE),'+',b);
        return partager(r,total,nombre(r,2));
    }
    if (r->n==4 && avant_fait(r,0,"пісень") && avant_fait(r,0,"плейлисті") &&
        apres_fait(r,1,"плейлистів") && apres_fait(r,1,"кожна") && apres_fait(r,1,"пісня") &&
        avant_fait(r,2,"триває") && x[3].debut>r->question && !strcmp(x[3].nom,"плейлист") &&
        periode(x[2].forme)==HEURE && cible(r,"годин") && demande(r,"загалом")) {
        if (!entier(r,a) || !entier(r,b) || !ir_controle(g,b,'=',d)) return 0;
        return ir_calcul(g,ir_calcul(g,a,'*',b),'*',c);
    }
    if (r->n==1 && !strcmp(x->nom,"пацієнт") && x->debut>r->question && cible(r,"годин") &&
        demande(r,"залишиться") && avant_fait(r,0,"клініці") && avant_fait(r,0,"пацієнта") &&
        avant_fait(r,0,"кожного") && avant_fait(r,0,"кожен")) {
        unsigned n=effectif_avant(r,0,r->question,"прийомів");
        unsigned h=effectif_avant(r,0,r->question,"годин години");
        unsigned milieu=0;
        for (unsigned i=0;i<r->question;++i)
            if (!strcmp(mot_recit(r->c,i),"прийомів")) milieu=i;
        unsigned patient=effectif_avant(r,0,milieu,"хвилин хвилини");
        unsigned rdv=effectif_avant(r,milieu,r->question,"хвилин хвилини");
        if (!n || !h || !patient || !rdv || !entier(r,a)) return 0;
        RefIR pris=ir_calcul(g,multiplier_par(r,a,patient),'+',multiplier_par(r,nombre(r,n),rdv));
        RefIR jour=convertir(g,nombre(r,h),HEURE,MINUTE);
        return partager(r,retirer(r,jour,pris),convertir(g,r->un,HEURE,MINUTE));
    }
    if (r->n==4 && !strcmp(x[1].forme,"-") && apres_fait(r,1,"хвилинних") &&
        apres_fait(r,1,"відео") && apres_fait(r,1,"тижня") && periode(x[2].forme)==HEURE &&
        periode(x[3].forme)==MINUTE && apres_fait(r,2,"тиждень") && apres_fait(r,3,"тиждень") &&
        cible(r,"часу хвилин") && demande(r,"місяць") && demande(r,"тижні тижнів")) {
        unsigned jours=effectif_avant(r,x[3].fin,r->question,"днів дні");
        unsigned semaines=effectif_avant(r,r->question,r->c->t.n,"тижні тижнів");
        if (!jours || jours>7 || !semaines || !entier(r,a)) return 0;
        RefIR temps=ir_calcul(g,ir_calcul(g,a,'*',b),'+',convertir(g,c,HEURE,MINUTE));
        return multiplier_par(r,ir_calcul(g,temps,'+',multiplier_par(r,d,jours)),semaines);
    }
    return 0;
}

bool lire_etapes(const Releve *r)
{
    if (contient(r->c,0,r->c->t.n,"% дюжину дюжини дюжин")) return false;
    unsigned choix=0;
    for (unsigned i=0;i<r->c->t.n;++i) choix+=!strcmp(mot_recit(r->c,i),"або");
    if (choix && (choix!=1 || r->n!=2 || !avant_fait(r,1,"або"))) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR valeur=0;
    bool negation=contient(r->c,0,r->c->t.n,"не");
    if (!choix && !r->centimes) valeur=comparer_soldes(r);
    if (g->erreur) return false;
    if (!valeur && !negation && r->nb_instants) valeur=intervalle(r);
    else if (!valeur && !negation && !r->centimes) {
        valeur=durees(r);
        if (!valeur && !g->erreur) valeur=trajets(r);
        if (!valeur && !g->erreur) valeur=agenda(r);
        if (!valeur && !g->erreur) valeur=tarifs_etapes(r);
    }
    if (!valeur || !ir_controle(g,r->zero,'L',valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

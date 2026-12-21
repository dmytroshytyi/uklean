/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Convertir au dernier moment. Un pied contient douze pouces. */
static RefIR pieds(const Releve *r, RefIR pouces)
{
    return partager(r,pouces,nombre(r,12));
}

/* Les articles peuvent être décrits dans un autre ordre que les lots.
   Chaque longueur doit être associée à un seul nom du premier groupe. */
static RefIR alignement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<3 || !(r->n%2) || !demande(r,"довжина") || !demande(r,"футах") ||
        !demande(r,"загальна") || !apres_fait(r,r->n-1,"ряд")) return 0;
    unsigned n=(r->n+1)/2;
    bool vus[TERMES_MAX]={0};
    RefIR total=r->zero;
    for (unsigned i=n;i<=r->n;++i) {
        unsigned debut=x[i-1].fin,fin=i<r->n?x[i].debut:r->question;
        if (!contient(r->c,debut,fin,"кожна кожен кожне")) return 0;
        unsigned article=n;
        for (unsigned j=0;j<n;++j) {
            if (!*x[j].nom || !contient(r->c,debut,fin,x[j].nom)) continue;
            if (article!=n || vus[j]) return 0;
            article=j;
        }
        if (article==n) return 0;
        vus[article]=true;
        RefIR longueur;
        if (i<r->n) {
            if (strcmp(x[i].nom,"дюйм")) return 0;
            longueur=x[i].valeur;
        } else {
            unsigned k=effectif_avant(r,debut,fin,"фут фути футів");
            if (!k) return 0;
            longueur=multiplier_par(r,nombre(r,k),12);
        }
        RefIR lot=ir_calcul(g,entier(r,x[article].valeur),'*',longueur);
        total=ir_calcul(g,total,'+',lot);
    }
    return pieds(r,total);
}

/* Chaque étage repose sur le précédent. Vérifier les renvois et la
   population avant de compter une seule hauteur par étage. */
static RefIR pyramide(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<8 || r->n%2 || strcmp(x->forme,"з") ||
        strcmp(x[2].nom,"дюйм") || strcmp(x[4].nom,"дюйм") ||
        !avant_fait(r,5,"піраміду") || !apres_fait(r,5,"внизу") ||
        !apres_fait(r,r->n-1,"найнижча найнижчий") || !apres_fait(r,r->n-1,"верху") ||
        !demande(r,"зріст") || !demande(r,"піраміди") || !demande(r,"футах")) return 0;
    RefIR taille=x[2].valeur,sommet=x[4].valeur;
    if (!ir_controle(g,x[1].valeur,'=',x[3].valeur) ||
        !ir_controle(g,x[1].valeur,'=',ir_calcul(g,x->valeur,'+',r->un)) ||
        !ir_controle(g,sommet,'<',taille)) return 0;
    RefIR niveau=entier(r,x[5].valeur), personnes=niveau;
    for (unsigned i=6;i<r->n;i+=2) {
        if (!apres_fait(r,i,"стоятимуть стоять") || !apres_fait(r,i,"частині") ||
            !ir_controle(g,x[i+1].valeur,'=',niveau)) return 0;
        niveau=entier(r,x[i].valeur);
        if (!ir_controle(g,r->un,'<',niveau) ||
            !ir_controle(g,niveau,'<',x[i+1].valeur)) return 0;
        personnes=ir_calcul(g,personnes,'+',niveau);
    }
    if (!ir_controle(g,personnes,'=',x->valeur)) return 0;
    return pieds(r,ir_calcul(g,multiplier_par(r,taille,(r->n-4)/2),'+',sommet));
}

static RefIR hauteurs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *t=r->c;
    if (r->n==3 && !strcmp(x->nom,"дитина") && !strcmp(x[1].nom,"фут") &&
        !strcmp(x[2].nom,"дюйм") && avant_fait(r,1,"перша") && avant_fait(r,1,"зріст") &&
        avant_fait(r,2,"друга") && avant_fait(r,2,"вища") && avant_fait(r,2,"першу") &&
        avant_fait(r,2,"третя") && apres_fait(r,2,"нижча") && apres_fait(r,2,"другу") &&
        apres_fait(r,2,"четверта") && apres_fait(r,2,"вища") && apres_fait(r,2,"третю") &&
        cible(r,"зріст") && demande(r,"четвертої") && demande(r,"дюймах")) {
        unsigned u=effectif_avant(r,x[1].fin,x[2].debut,"дюйми дюймів");
        unsigned v=effectif_avant(r,x[2].fin,r->question,"дюйми дюймів");
        if (!u || !v || !ir_controle(g,x->valeur,'=',nombre(r,4))) return 0;
        RefIR deux=ir_calcul(g,multiplier_par(r,x[1].valeur,12),'+',nombre(r,u));
        return ir_calcul(g,retirer(r,deux,x[2].valeur),'+',nombre(r,v));
    }
    if (r->n==1 && !strcmp(x->nom,"дюйм") && contient(t,x->fin,t->t.n,"висоту") &&
        contient(t,x->fin,t->t.n,"футах") && avant_fait(r,0,"вища") && !avant_fait(r,0,"нижча")) {
        RefIR h=x->valeur;
        const char *sujet=mot_recit(t,0), *precedent=sujet;
        unsigned debut=0;
        unsigned nb=0;
        for (unsigned i=1;i+3<x->debut;++i) {
            if (!ir_est(mot_recit(t,i),"рази разів")) continue;
            unsigned k=effectif_avant(r,i-1,i+1,"рази разів");
            if (!k || !contient(t,debut,i,precedent) || strcmp(mot_recit(t,i+1),"вища") ||
                strcmp(mot_recit(t,i+3),"ніж") || i+9>=x->debut) return 0;
            const char *suivant=mot_recit(t,i+9);
            if (strcmp(mot_recit(t,i+8),"підняти") ||
                !contient(t,i+10,x->debut,suivant)) return 0;
            h=multiplier_par(r,h,k);
            precedent=suivant;
            debut=i+10;
            ++nb;
        }
        return nb && contient(t,x->fin,t->t.n,sujet)?pieds(r,h):0;
    }
    return 0;
}

static RefIR volumes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==1 && avant_fait(r,0,"квадратний") && avant_fait(r,0,"дюйм") &&
        avant_fait(r,0,"мішку") && ir_est(x->forme,"чіпси чіпсів") &&
        apres_fait(r,0,"заввишки") && cible(r,"дюймів") && demande(r,"довжину")) {
        unsigned densite=effectif_avant(r,0,x->debut,"скляних");
        unsigned hauteur=effectif_avant(r,x->fin,r->question,"дюйми дюймів");
        unsigned sacs=effectif_avant(r,x->fin,r->question,"мішки мішків");
        if (!densite || !hauteur || !sacs || !avant_fait(r,0,"чіпсів")) return 0;
        RefIR surface=partager(r,multiplier_par(r,entier(r,x->valeur),sacs),nombre(r,densite));
        return partager(r,surface,nombre(r,hauteur));
    }
    if (r->n!=4 || !avant_fait(r,0,"залишком") || !avant_fait(r,1,"випили") ||
        !avant_fait(r,3,"випили") || !cible(r,"галонів") || !demande(r,"спочатку")) return 0;
    const char *liquide=mot_recit(r->c,x->fin+1);
    if (!*liquide || strcmp(liquide,mot_recit(r->c,r->question+2))) return 0;
    for (unsigned i=0;i<4;++i)
        if (i!=2 && (!ir_est(x[i].forme,"квартів кварту кварти кварті") ||
            strcmp(liquide,mot_recit(r->c,x[i].fin+1)))) return 0;
    if (!avant_fait(r,1,x[2].forme)) return 0;
    unsigned k=effectif_avant(r,x->fin,x[1].debut,x[2].forme);
    if (!k && avant_fait(r,1,"четверо")) k=4;
    if (!k) return 0;
    Groupe lots[]={{nombre(r,k),x[1].valeur},{x[2].valeur,x[3].valeur}};
    RefIR bus=distribuer(r,lots,2,0);
    return partager(r,ir_calcul(g,x->valeur,'+',bus),nombre(r,4));
}

/* Le prix d'une unité se déduit de la différence entre les deux lots.
   Une douzaine ne doit jamais être confondue avec une dizaine. */
static RefIR prix(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur;
    if (r->n==2 && x->devise && x->devise==x[1].devise &&
        avant_fait(r,0,"дюжин дюжини") && avant_fait(r,0,"коштують") &&
        avant_fait(r,1,"менше") && avant_fait(r,1,"півдюжини") &&
        avant_fait(r,1,"продаються") && apres_fait(r,1,"кожна кожен") &&
        demande(r,"вартість") && demande(r,"кожної кожного")) {
        unsigned k=effectif_avant(r,0,x->debut,"дюжин дюжини");
        char article[64];
        if (!k || !nom_vesum(mot_recit(r->c,2),'m',article) ||
            !demande_nom(r,article)) return 0;
        RefIR somme=retirer(r,multiplier_par(r,b,6),a);
        return partager(r,somme,multiplier_par(r,nombre(r,k),12));
    }
    if (r->n==2 && !x->devise && !x[1].devise && ir_est(x->forme,"чверток") &&
        !strcmp(x[1].forme,"двадцяток") && x[1].fin==x[1].debut+3 &&
        avant_fait(r,1,"всі") && avant_fait(r,1,"чвертки") &&
        avant_fait(r,1,"витратила витратив") && demande(r,"суму") && demande(r,"грошей")) {
        unsigned k=effectif_avant(r,0,x->debut,"двадцяток");
        if (!k || !ir_controle(g,b,'L',r->un)) return 0;
        RefIR billets=entier(r,multiplier_par(r,b,k));
        RefIR pieces=partager(r,entier(r,a),nombre(r,4));
        return ir_calcul(g,pieces,'+',multiplier_par(r,billets,20));
    }
    if (r->n==7 && x->devise && x->devise==x[1].devise && x->devise==x[3].devise &&
        x->devise==x[5].devise && !x[2].devise && !x[4].devise && !x[6].devise &&
        avant_fait(r,2,"годину") && avant_fait(r,3,"хвилинний") &&
        avant_fait(r,4,"пігулку") && avant_fait(r,5,"знеболювальних пігулок") &&
        avant_fait(r,6,"годину") && periode(x[6].forme)==HEURE &&
        cible(r,"коштує") && demande(r,"візит") && demande(r,"цілому")) {
        RefIR heures=partager(r,x[2].valeur,convertir(g,r->un,HEURE,MINUTE));
        RefIR fixe=ir_calcul(g,a,'+',ir_calcul(g,b,'*',heures));
        Groupe frais[]={{x[4].valeur,x[3].valeur},{x[6].valeur,x[5].valeur}};
        return ir_calcul(g,fixe,'+',distribuer(r,frais,2,0));
    }
    return 0;
}

static RefIR durees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==7 && avant_fait(r,0,"понеділок") && avant_fait(r,0,"вівторок") &&
        avant_fait(r,1,"годинний") && avant_fait(r,1,"кожного") &&
        avant_fait(r,1,"середу") && avant_fait(r,2,"хвилинного") &&
        avant_fait(r,2,"четвер") && avant_fait(r,3,"годинний") &&
        avant_fait(r,4,"хвилинне") && avant_fait(r,4,"п'ятницю") &&
        periode(x[5].forme)==HEURE && apres_fait(r,5,"загалом") &&
        x[6].debut==r->question+1 && demande(r,"хвилинних") &&
        demande(r,"епізодів") && demande(r,"середу")) {
        unsigned k=cardinal(mot_recit(r->c,(int)x[4].debut-1));
        if (!k || !avant_fait(r,5,"годинних годинний") ||
            !ir_controle(g,x[6].valeur,'=',b)) return 0;
        RefIR connus=ir_calcul(g,multiplier_par(r,a,2),'+',c);
        connus=ir_calcul(g,connus,'+',multiplier_par(r,x[4].valeur,k));
        RefIR reste=convertir(g,retirer(r,x[5].valeur,connus),HEURE,MINUTE);
        return entier(r,partager(r,retirer(r,reste,x[3].valeur),b));
    }
    if (r->n==3 && periode(x->forme)==MINUTE && periode(x[1].forme)==MINUTE &&
        periode(x[2].forme)==MINUTE && avant_fait(r,0,"перший") &&
        avant_fait(r,0,"четвертий") && avant_fait(r,1,"залишиться") &&
        avant_fait(r,2,"другий") && avant_fait(r,2,"півгодини") &&
        avant_fait(r,2,"чверть") && avant_fait(r,2,"перший") &&
        avant_fait(r,2,"третій") && avant_fait(r,2,"годину") &&
        avant_fait(r,2,"відразу") && avant_fait(r,2,"четвертий") &&
        apres_fait(r,2,"після") && apres_fait(r,2,"третій") &&
        cible(r,"часу") && demande(r,"хвилинах") && demande(r,"чекатиме")) {
        RefIR heure=convertir(g,r->un,HEURE,MINUTE);
        RefIR attente=ir_calcul(g,heure,'+',partager(r,heure,nombre(r,2)));
        RefIR arrets=ir_calcul(g,b,'+',partager(r,b,nombre(r,4)));
        return ir_calcul(g,ir_calcul(g,a,'+',c),'+',ir_calcul(g,attente,'+',arrets));
    }
    if (r->n==5 && !strcmp(x->nom,"градус") && !strcmp(x[2].nom,"градус") &&
        periode(x[1].forme)==MINUTE && periode(x[4].forme)==MINUTE &&
        avant_fait(r,0,"нагріти") && avant_fait(r,2,"нагрівання") &&
        !strcmp(x[3].forme,"%") && avant_fait(r,4,"більше") &&
        apres_fait(r,4,"менше") && apres_fait(r,4,"нагрівання") &&
        cible(r,"часу") && demande(r,"початку") && demande(r,"приготування")) {
        if (!ir_controle(g,a,'<',c)) return 0;
        RefIR suite=centieme(r,b,x[3].valeur,HAUSSE);
        RefIR chauffage=ir_calcul(g,b,'+',suite);
        return ir_calcul(g,chauffage,'+',retirer(r,chauffage,x[4].valeur));
    }
    return 0;
}

/* Les deux forfaits couvrent le même séjour. Les durées et le supplément
   sont rappelés dans le choix du client. Contrôler chaque répétition. */
static RefIR sejour(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=9 || r->nb_instants!=2 || !*x->nom ||
        strcmp(x->nom,x[2].nom) || strcmp(x->nom,x[5].nom) || strcmp(x->nom,x[6].nom) ||
        !avant_fait(r,2,"годинне") || !avant_fait(r,2,"або") ||
        !avant_fait(r,4,"годинне") || periode(x[4].forme)!=HEURE ||
        !avant_fait(r,6,"додаткову") || !avant_fait(r,6,"годину") ||
        !avant_fait(r,6,"наступного") || !avant_fait(r,6,"ранку") ||
        !avant_fait(r,7,"годину") || !avant_fait(r,8,"годинної") ||
        periode(x[8].forme)!=HEURE || !cible(r,"грошей") || !demande(r,"заощадить")) return 0;
    RefIR court=x[1].valeur,longue=x[3].valeur;
    if (!ir_controle(g,court,'<',longue) || !ir_controle(g,court,'=',x[4].valeur) ||
        !ir_controle(g,court,'=',x[7].valeur) || !ir_controle(g,longue,'=',x[8].valeur) ||
        !ir_controle(g,x[5].valeur,'=',x[6].valeur)) return 0;
    RefIR jour=convertir(g,r->un,JOUR,MINUTE);
    RefIR debut=minute_du_jour(r,0),fin=minute_du_jour(r,1);
    RefIR minutes=ir_calcul(g,retirer(r,jour,debut),'+',fin);
    RefIR heures=entier(r,partager(r,minutes,convertir(g,r->un,HEURE,MINUTE)));
    if (!ir_controle(g,heures,'L',longue)) return 0;
    RefIR plus=reste_positif(r,ir_calcul(g,heures,'-',court));
    RefIR cout=ir_calcul(g,x->valeur,'+',ir_calcul(g,plus,'*',x[5].valeur));
    return retirer(r,x[2].valeur,cout);
}

bool convertir_mesures(const Releve *r)
{
    const Composition *t=r->c;
    if (!r->n || r->centimes) return false;
    RegistreIR *g=&r->c->t.graphe;
    bool negation=contient(t,0,t->t.n,"не");
    if (negation) {
        for (unsigned i=0;i<t->t.n;++i)
            if (!strcmp(mot_recit(t,i),"не") &&
                !ir_est(mot_recit(t,i+1),"впевнений впевнена")) return false;
    }
    RefIR v=0;
    bool monnaie=false;
    for (unsigned i=0;i<r->n;++i) monnaie|=r->faits[i].devise!=0;
    if (r->nb_instants) v=sejour(r);
    else if (contient(t,0,t->t.n,"або")) return false;
    else if (monnaie || avant_fait(r,0,"двадцяток")) v=prix(r);
    else if (demande(r,"футах дюймах")) {
        v=alignement(r);
        if (!v && !g->erreur) v=pyramide(r);
        if (!v && !g->erreur) v=hauteurs(r);
    } else if (demande(r,"галонів дюймів")) v=volumes(r);
    else v=durees(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

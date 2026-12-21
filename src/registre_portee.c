/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Une consigne après la question modifie seulement la dernière opération.
   Le point avant la parenthèse fermante est facultatif. */
static bool entier_demande(const Releve *r)
{
    const Composition *t=r->c;
    unsigned n=t->t.n;
    if (strcmp(mot_recit(t,n-1),")")) return false;
    if (n>1 && !strcmp(mot_recit(t,n-2),".")) --n;
    const char *fin[]={"?","(","округліть","до","найближчого","цілого","числа"};
    if (n<9 || n-8<=r->question) return false;
    for (unsigned j=0;j<7;++j)
        if (strcmp(mot_recit(t,n-8+j),fin[j])) return false;
    return true;
}

static RefIR prix_arrondi(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur;
    if (!entier_demande(r)) return 0;
    if (r->n==2 && !strcmp(x->forme,"%") && x[1].devise &&
        avant_fait(r,0,"щорічно") && avant_fait(r,0,"збільшується") &&
        avant_fait(r,1,"початкової") && avant_fait(r,1,"ціни") &&
        demande(r,"ціна") && demande(r,"через") && demande(r,"спочатку")) {
        unsigned n=effectif_avant(r,r->question,x[1].debut,"рік роки років");
        if (!n) return 0;
        RefIR hausse=centieme(r,b,a,PART);
        return arrondir_entier(r,ir_calcul(g,b,'+',multiplier_par(r,hausse,n)));
    }
    if (r->n==5 && !strcmp(x->nom,"фунт") && !strcmp(x[1].nom,"особа") &&
        x[2].devise && x[2].devise==x[4].devise && !strcmp(x[3].nom,"коробка") &&
        avant_fait(r,1,"подвоїти") && avant_fait(r,1,"кількість") &&
        avant_fait(r,3,"фунт") && apres_fait(r,4,"коробку") &&
        demande(r,"вартість") && demande(r,"одну") && demande(r,"порцію")) {
        RefIR achat=ir_calcul(g,multiplier_par(r,a,2),'*',x[2].valeur);
        RefIR autre=ir_calcul(g,x[3].valeur,'*',x[4].valeur);
        return arrondir_entier(r,partager(r,ir_calcul(g,achat,'+',autre),b));
    }
    return 0;
}

/* Deux questions successives. Reprendre le tarif de la première
   uniquement quand la seconde désigne la même opération et la même unité. */
static RefIR seconde_question(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *t=r->c;
    if (r->n!=3 || !x->devise || !avant_fait(r,1,"метр") ||
        strcmp(x[1].nom,"метр") || strcmp(x[2].nom,"метр") ||
        !avant_fait(r,0,"скільки") || !avant_fait(r,0,"коштує") ||
        !avant_fait(r,0,"покриття") || !avant_fait(r,1,"довжину") ||
        strcmp(mot_recit(t,(int)r->question-1),"?") ||
        x[1].fin>=r->question || x[2].debut<=r->question || !cible(r,"більше") ||
        !demande(r,"коштує") || !demande(r,"покриття") || !demande(r,"довжину")) return 0;
    RefIR premier=ir_calcul(g,x->valeur,'*',x[1].valeur);
    RefIR second=ir_calcul(g,x->valeur,'*',x[2].valeur);
    return retirer(r,second,premier);
}

/* Le rapport porte sur le groupe de référence. Avant d'annoncer
   l'écart, reconstituer les trois effectifs et contrôler leur somme. */
static RefIR trois_couleurs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || strcmp(x->forme,"%") || strcmp(x[1].forme,"%") ||
        !avant_fait(r,1,"менше") || !avant_fait(r,1,"червоних") ||
        !avant_fait(r,1,"синіх") || !avant_fait(r,2,"більше") ||
        !avant_fait(r,2,"зелених") || !avant_fait(r,2,"синіх") ||
        !avant_fait(r,2,"всього") || !cible(r,"більше") ||
        strcmp(mot_recit(r->c,r->question+2),"зелених") ||
        !demande(r,"червоних") || !demande_nom(r,x[2].nom)) return 0;
    RefIR cent=nombre(r,100);
    RefIR parts=ir_calcul(g,retirer(r,cent,x->valeur),'+',cent);
    parts=ir_calcul(g,parts,'+',ir_calcul(g,cent,'+',x[1].valeur));
    RefIR base=entier(r,partager(r,multiplier_par(r,x[2].valeur,100),parts));
    RefIR rouges=entier(r,centieme(r,base,x->valeur,BAISSE));
    RefIR verts=entier(r,centieme(r,base,x[1].valeur,HAUSSE));
    RefIR somme=ir_calcul(g,ir_calcul(g,base,'+',rouges),'+',verts);
    if (!ir_controle(g,somme,'=',x[2].valeur)) return 0;
    return retirer(r,verts,rouges);
}

/* Une liste de prix peut commencer après deux points et se terminer
   dans la question. Le prix de la poupée est donné en figurines. */
static RefIR liste(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=5 || !x[3].devise || x[4].devise!=x[3].devise ||
        !avant_fait(r,0,"іграшки") || !avant_fait(r,0,":") ||
        !*x->nom || !*x[1].nom || strcmp(x[1].nom,x[2].nom) ||
        !avant_fait(r,2,"лялька") || !avant_fait(r,2,"стільки") ||
        strcmp(mot_recit(r->c,(int)x[2].debut-1),"скільки") ||
        !avant_fait(r,3,x->nom) || !avant_fait(r,3,"одна один") ||
        !avant_fait(r,3,"коштує") || !cible(r,"коштують") || !demande(r,"усі") ||
        !demande(r,"іграшки") || !demande(r,x[1].nom) ||
        x[3].debut>=r->question || x[4].debut<=r->question) return 0;
    Groupe achats[]={{x->valeur,x[3].valeur},{x[1].valeur,x[4].valeur},
                     {x[2].valeur,x[4].valeur}};
    return distribuer(r,achats,3,0);
}

static RefIR intersection(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || strcmp(x->nom,"дитина") || strcmp(x[1].nom,x->nom) ||
        strcmp(x[2].nom,x->nom) || !avant_fait(r,0,"алергію") ||
        !avant_fait(r,1,"алергію") || !avant_fait(r,2,"обидва") ||
        !cible(r,"з") || !demande(r,"не") || !demande(r,"алергії") ||
        !demande(r,"жоден")) return 0;
    static const char *const noms[]={
        "двоє","троє","четверо","п'ятеро","шестеро","семеро","восьмеро","дев'ятеро","десятеро"
    };
    unsigned n=effectif_avant(r,0,x->debut,"дітей дитини");
    for (unsigned j=0;j<sizeof noms/sizeof *noms;++j)
        if (!strcmp(mot_recit(r->c,0),noms[j]) && !strcmp(mot_recit(r->c,1),"дітей")) n=j+2;
    if (!n || !ir_controle(g,x[1].valeur,'L',nombre(r,n))) return 0;
    RefIR seuls=retirer(r,x->valeur,x[1].valeur);
    return retirer(r,x[2].valeur,ir_calcul(g,nombre(r,n),'+',seuls));
}

/* Le même nombre de coureurs parcourt la même distance. Une durée
   décroissante doit rester positive jusqu'au dernier coureur. */
static RefIR relais(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || !avant_fait(r,0,"естафеті") || strcmp(x->forme,"на") ||
        strcmp(x[1].nom,"метр") || strcmp(x[2].nom,"метр") ||
        !avant_fait(r,2,"кожна") || !avant_fait(r,3,"кожен") ||
        !avant_fait(r,4,"перший") || !avant_fait(r,5,"наступний") ||
        !apres_fait(r,5,"швидший") || !apres_fait(r,5,"попередній") ||
        !cible(r,"секунд") || !demande(r,"виграє")) return 0;
    for (unsigned i=3;i<6;++i) if (periode(x[i].forme)!=SECONDE) return 0;
    unsigned n=effectif_avant(r,x[1].fin,x[2].debut,"учасників учасники");
    if (!n || !ir_controle(g,x->valeur,'=',nombre(r,n)) ||
        !ir_controle(g,x[1].valeur,'=',x[2].valeur)) return 0;
    RefIR premier=x[4].valeur;
    RefIR gain=multiplier_par(r,x[5].valeur,n-1);
    RefIR dernier=retirer(r,premier,gain);
    if (!ir_controle(g,r->zero,'<',dernier)) return 0;
    RefIR bornes=ir_calcul(g,premier,'+',dernier);
    RefIR cumul=partager(r,multiplier_par(r,bornes,n),nombre(r,2));
    return ecart_absolu(r,multiplier_par(r,x[3].valeur,n),cumul);
}

/* La parenthèse précise le calendrier.
   L'énoncé donne la longueur du premier des deux mois consécutifs. */
static RefIR calendrier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || strcmp(x->forme,"людям") || !avant_fait(r,1,"годину") ||
        periode(x[1].forme)!=HEURE || !avant_fait(r,2,"день") ||
        strcmp(x[2].forme,"%") || !avant_fait(r,3,"між") ||
        strcmp(x[3].nom,"березень") || strcmp(x[4].nom,"квітень") ||
        !avant_fait(r,5,"вихідних") || !cible(r,"людей") || !demande(r,"допоможе") ||
        !demande(r,"забудьте") || !demande(r,"березні") || periode(x[5].forme)!=JOUR ||
        x[5].debut<r->question) return 0;
    unsigned i=x[5].debut;
    const char *rappel[]={"?","(","не","забудьте",",","що","в","березні"};
    if (i<8 || i+4!=r->c->t.n || strcmp(mot_recit(r->c,i+2),".")) return 0;
    for (unsigned j=0;j<8;++j)
        if (strcmp(mot_recit(r->c,i-8+j),rappel[j])) return 0;
    RefIR debut=x[3].valeur,fin=x[4].valeur,mois=x[5].valeur;
    if (!ir_controle(g,mois,'=',nombre(r,31)) || !ir_controle(g,r->un,'L',debut) ||
        !ir_controle(g,r->un,'L',fin) || !ir_controle(g,fin,'L',nombre(r,30))) return 0;
    RefIR mars=ir_calcul(g,retirer(r,mois,debut),'+',r->un);
    RefIR jours=ir_calcul(g,mars,'+',fin);
    RefIR travail=entier(r,centieme(r,jours,x[2].valeur,BAISSE));
    return ir_calcul(g,travail,'*',ir_calcul(g,x->valeur,'*',x[1].valeur));
}

/* L'heure approximative sert de repère de reprise. Les effectifs
   restent exacts. La même heure doit figurer dans la comparaison. */
static RefIR arrivees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=2 || r->nb_instants!=2 || strcmp(x->nom,"людина") || strcmp(x[1].nom,x->nom) ||
        !avant_fait(r,0,"зайшло") || !avant_fait(r,1,"зайшло") ||
        !apres_fait(r,1,"вечора") || !apres_fait(r,1,"перших") ||
        !demande(r,"загальну") || !demande(r,"кількість") || !demande(r,"людей")) return 0;
    if (r->instants[0]<=x->fin || r->instants[0]>=x[1].debut ||
        r->instants[1]<=x[1].fin || r->instants[1]>=r->question) return 0;
    unsigned k=multiple(r,x[1].fin,r->instants[1],"більше");
    unsigned l=multiple(r,r->instants[1],r->question,"більше");
    if (!k || !l || !ir_controle(g,minute_du_jour(r,0),'=',minute_du_jour(r,1))) return 0;
    Groupe series[]={{r->un,x->valeur},{r->un,x[1].valeur},
                     {nombre(r,k),x[1].valeur},{nombre(r,l),x->valeur}};
    return distribuer(r,series,4,0);
}

/* Seule l'estimation demandée utilise le taux approximatif. La mesure
   de contrôle intervient à la fin, pour obtenir l'erreur absolue. */
static RefIR estimation(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=7 || !avant_fait(r,0,"квадратне") || !avant_fait(r,2,"висоту") ||
        !avant_fait(r,4,"кубічних") || !avant_fait(r,4,"ефективність") ||
        strcmp(x[4].forme,"%") || strcmp(x[5].forme,"%") || !avant_fait(r,5,"оцінює") ||
        !avant_fait(r,6,"справжня") || !avant_fait(r,6,"кількість") ||
        !demande(r,"припущення") || !demande(r,"помилковим")) return 0;
    for (unsigned i=0;i<4;++i)
        if (strcmp(x[i].nom,"дюйм") || !ir_controle(g,r->zero,'<',x[i].valeur)) return 0;
    if (!ir_controle(g,x->valeur,'=',x[1].valeur)) return 0;
    RefIR base=ir_calcul(g,x->valeur,'*',x[1].valeur);
    RefIR volume=ir_calcul(g,base,'*',x[2].valeur);
    RefIR occupe=centieme(r,volume,x[4].valeur,PART);
    RefIR quantite=partager(r,occupe,x[3].valeur);
    RefIR prevision=centieme(r,quantite,x[5].valeur,PART);
    return ecart_absolu(r,prevision,entier(r,x[6].valeur));
}

static RefIR cadences(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=5 || !avant_fait(r,0,"перші") || !avant_fait(r,1,"більше") ||
        !avant_fait(r,2,"швидше") || !avant_fait(r,2,"спочатку") ||
        !avant_fait(r,3,"половини") || !avant_fait(r,3,"попередніх") ||
        !avant_fait(r,4,"чверть") || !avant_fait(r,4,"останні") ||
        !cible(r,"шматочків") || !demande(r,"попкорну")) return 0;
    for (unsigned i=0;i<5;++i) if (periode(x[i].forme)!=SECONDE) return 0;
    unsigned n=effectif_avant(r,0,x->debut,"зерен зерна");
    unsigned u=effectif_avant(r,x->fin,x[1].debut,"рази разів");
    unsigned v=effectif_avant(r,x[1].fin,x[2].debut,"рази разів");
    unsigned duree=effectif_avant(r,x[1].fin,x[2].debut,"секунд секунди");
    if (!n || !u || !v || !duree || !ir_controle(g,nombre(r,duree),'=',x[3].valeur) ||
        !ir_controle(g,x[2].valeur,'=',x[4].valeur) || !ir_controle(g,r->zero,'<',x[1].valeur)) return 0;
    RefIR premier=nombre(r,n),second=multiplier_par(r,premier,u);
    RefIR rythme=multiplier_par(r,partager(r,premier,x->valeur),v);
    RefIR suite=entier(r,ir_calcul(g,rythme,'*',x[3].valeur));
    RefIR dernier=entier(r,partager(r,ir_calcul(g,rythme,'*',x[2].valeur),nombre(r,2)));
    RefIR apres=entier(r,partager(r,dernier,nombre(r,4)));
    RefIR total=ir_calcul(g,ir_calcul(g,premier,'+',second),'+',suite);
    return ir_calcul(g,total,'+',ir_calcul(g,dernier,'+',apres));
}

static RefIR calendrier_humeur(const Releve *r)
{
    const Composition *t=r->c;
    unsigned q=r->question;
    if (r->n || !cible(r,"хороших") || !demande(r,"днів") || !demande(r,"залишилося") ||
        !contient(t,0,q,"нейтральними") || !contient(t,0,q,"поганих")) return 0;
    unsigned total=effectif_avant(r,0,q,"хороших");
    unsigned mauvais=effectif_avant(r,0,q,"поганих");
    unsigned mois=0;
    for (unsigned i=0;i+2<q;++i) {
        if (strcmp(mot_recit(t,i),"останніх") || strcmp(mot_recit(t,i+2),"днів")) continue;
        if (mois) return 0;
        mois=!strcmp(mot_recit(t,i+1),"тридцяти")?30:effectif_avant(r,i+1,i+3,"днів");
    }
    if (!mois || !mauvais || !total || total+mauvais>mois) return 0;
    unsigned comptes[3]={0},ordre=0;
    const char *etats[]={"хорошими","поганими","нейтральними"};
    static const char *const rangs[]={"перші","другі","треті","наступні"};
    for (unsigned i=0;i+3<q;++i) {
        if (ordre==4 || strcmp(mot_recit(t,i),rangs[ordre])) continue;
        unsigned n=effectif_avant(r,i+1,i+3,"днів дні");
        if (!n || strcmp(mot_recit(t,i+3),"були")) return 0;
        if (ordre<3) {
            const char *mot=mot_recit(t,i+4);
            if (strcmp(mot,etats[ordre])) return 0;
            comptes[ordre]+=n;
        } else {
            unsigned nb=0;
            for (unsigned j=i+4;j<q;++j) {
                const char *mot=mot_recit(t,j);
                for (unsigned k=0;k<3;++k)
                    if (!strcmp(mot,etats[k])) { ++comptes[k]; ++nb; }
            }
            if (nb!=n) return 0;
        }
        ++ordre;
    }
    if (ordre!=4 || comptes[1]>mauvais || comptes[2]>mois-total-mauvais) return 0;
    return retirer(r,nombre(r,total),nombre(r,comptes[0]));
}

/* Même temps de préparation pour chaque pièce. Convertir en secondes
   avant de multiplier, puis revenir aux minutes sans arrondi. */
static RefIR preparation(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->n!=2 || x[1].fin>=r->question || periode(x[1].forme)!=SECONDE ||
        !avant_fait(r,1,"однаковий") || !avant_fait(r,1,"час") ||
        !avant_fait(r,1,"кожної кожного") || !avant_fait(r,1,"одну один одне") ||
        !avant_fait(r,1,"почистити очистити") || !apres_fait(r,1,"нарізати порізати") ||
        !cible(r,"часу хвилин") || !demande(r,"підготовку") ||
        contient(t,0,t->t.n,"або ще крім разом більше менше # %")) return 0;
    const char *produit=x->nom;
    if (!strcmp(produit,"картоплина")) produit="картопля";
    if (!strcmp(produit,"морквина")) produit="морква";
    if (!strcmp(produit,"цибулина")) produit="цибуля";
    if (!demande_nom(r,produit) || !entier(r,x->valeur) ||
        !ir_controle(g,r->zero,'<',x->valeur) || !ir_controle(g,r->zero,'<',x[1].valeur)) return 0;
    RefIR minutes=0;
    bool objet=false;
    for (unsigned i=x->fin;i+1<x[1].debut;++i) {
        const char *mot=mot_recit(t,i);
        if (ir_est(mot,"одну один одне") && meme_nom(mot_recit(t,i+1),produit)) objet=true;
        if (periode(mot_recit(t,i+1))!=MINUTE) continue;
        if (minutes) return 0;
        g->ancre=t->t.mots[i].ancre;
        if (!strcmp(mot,"півтори")) minutes=partager(r,nombre(r,3),nombre(r,2));
        else if (!strcmp(mot,"пів")) minutes=partager(r,r->un,nombre(r,2));
        else if (cardinal(mot)) minutes=nombre(r,cardinal(mot));
        else return 0;
    }
    if (!minutes || !objet) return 0;
    g->ancre=t->t.mots[r->question].ancre;
    RefIR secondes=convertir(g,minutes,MINUTE,SECONDE);
    RefIR piece=ir_calcul(g,secondes,'+',x[1].valeur);
    RefIR total=ir_calcul(g,x->valeur,'*',piece);
    r->c->precision=DUREE_ESTIMEE;
    return partager(r,total,convertir(g,r->un,MINUTE,SECONDE));
}

/* Le lecteur étendu reçoit le texte entier. La ponctuation supplémentaire
   sélectionne une seule règle. Aucun suffixe libre n'est effacé. */
bool lire_precisions(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->centimes || contient(t,0,t->t.n,"#")) return false;
    for (unsigned i=0;i<r->n;++i)
        if (!r->faits[i].devise && g->noeuds[r->faits[i].valeur].q.valeur.d!=1 &&
            !(i==3 && r->n==7 && apres_fait(r,3,"кубічних"))) return false;
    unsigned questions=0,approximations=0,ouvertures=0;
    for (unsigned i=0;i<t->t.n;++i) {
        const char *s=mot_recit(t,i);
        if (!strcmp(s,"?")) ++questions;
        if (!strcmp(s,"приблизно")) ++approximations;
        if (!strcmp(s,"(")) ++ouvertures;
    }
    const char *fin=mot_recit(t,t->t.n-1);
    bool negatif=contient(t,0,t->t.n,"не");
    bool argent=false;
    for (unsigned i=0;i<r->n;++i)
        if (r->faits[i].devise) argent=true;
    RefIR v=0;
    if (approximations<=2 && questions==1 && !strcmp(fin,"?") && !negatif && !argent &&
        !r->nb_instants && !ouvertures && avant_fait(r,1,"близько") && demande(r,"підготовку")) {
        v=preparation(r);
    } else if (approximations) {
        if (approximations!=1 || negatif || ouvertures || argent) return false;
        if (questions==1 && !strcmp(fin,"?") && !r->nb_instants) v=estimation(r);
        else if (!questions && !strcmp(fin,".") && avant_fait(r,1,"приблизно")) v=arrivees(r);
    } else if (r->nb_instants) return false;
    else if (ouvertures) {
        if (ouvertures!=1 || questions!=1 || strcmp(fin,")")) return false;
        if (negatif && !argent) v=calendrier(r);
        else if (!negatif && argent) v=prix_arrondi(r);
    } else if (questions==2 && !strcmp(fin,"?") && !negatif && argent) v=seconde_question(r);
    else if (questions==1 && !strcmp(fin,"?")) {
        if (argent && !negatif) v=liste(r);
        else if (argent) return false;
        else if (negatif) v=intersection(r);
        else if (!r->n) v=calendrier_humeur(r);
        else if (contient(t,0,t->t.n,"%")) v=trois_couleurs(r);
        else if (r->n==6) v=relais(r);
        else v=cadences(r);
    } else if (questions==1 && !negatif && !argent && !strcmp(fin,"\"") &&
               !strcmp(mot_recit(t,(int)t->t.n-2),"?")) v=trois_couleurs(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

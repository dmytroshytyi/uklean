/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Chaque branche lit les données communes une fois. Le texte de la
   question vient de la grammaire, jamais de la saisie. */
static const char *transport(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || x[1].fin>=r->question || x[2].debut<=r->question ||
        !avant_fait(r,0,"кожен") || !avant_fait(r,0,"важить") ||
        !avant_fait(r,1,r->explicite?"вантажівка":"вантажівки") || !avant_fait(r,1,"перевезти") ||
        (!r->explicite && !avant_fait(r,1,"вагу")) || !ir_est(x->nom,"фунт кілограм грам") ||
        strcmp(x->nom,x[1].nom) || !cible(r,"вантажівок") ||
        !demande(r,"перевезти") || !demande(r,"рейс") ||
        !demande(r,"один") || demande(r,r->explicite?"цілих":"цілих розділити поділити") ||
        !entier(r,x[2].valeur)) return NULL;
    const char *objet=mot_recit(r->c,(int)x->debut-2);
    if (!meme_nom(x[2].forme,objet) &&
        (strcmp(objet,"плитняк") || strcmp(x[2].forme,"плитняків"))) return NULL;
    RefIR masse=ir_calcul(g,x->valeur,'*',x[2].valeur);
    RefIR capacite=lots_complets(r,x[1].valeur,x->valeur);
    *non=lots_necessaires(r,masse,x[1].valeur);
    *oui=lots_necessaires(r,x[2].valeur,capacite);
    return "Чи потрібно перевозити кожен предмет цілим, без поділу між вантажівками?";
}

static const char *trajet(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || x[2].fin>=r->question || !avant_fait(r,0,"відстань") ||
        !avant_fait(r,1,"проїхала проїхав") || !avant_fait(r,2,"протягом") ||
        !ir_est(x->nom,"кілометр миля") || strcmp(x->nom,x[1].nom) ||
        periode(x[2].forme)!=JOUR || !demande_nom(r,x->nom) ||
        !demande(r,"ще") || !demande(r,"проїхати") ||
        contient(r->c,0,r->question,r->explicite?"разом всього загалом":"щодня щоденно кожного разом всього загалом") ||
        !entier(r,x[2].valeur)) return NULL;
    *non=retirer(r,x->valeur,ir_calcul(g,x[1].valeur,'*',x[2].valeur));
    *oui=retirer(r,x->valeur,x[1].valeur);
    return "Чи вказано сумарну пройдену відстань за весь період, а не за один день?";
}

static const char *acheteurs(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || x[2].fin>=r->question || strcmp(x->nom,"покупець") ||
        strcmp(x->nom,x[1].nom) || !avant_fait(r,1,"наступного") ||
        !avant_fait(r,1,"дня") || !avant_fait(r,2,"більше") ||
        !avant_fait(r,2,"перший") || !avant_fait(r,2,"загальна") ||
        !avant_fait(r,2,"кількість") || !avant_fait(r,2,"покупців") ||
        !avant_fait(r,2,r->explicite?"три":"третій") || !cible(r,"покупців") ||
        !demande(r,"третій") || !demande(r,"день") ||
        !entier(r,x->valeur) || !entier(r,x[1].valeur) || !entier(r,x[2].valeur)) return NULL;
    RefIR deux=ir_calcul(g,x->valeur,'+',x[1].valeur);
    *non=retirer(r,x[2].valeur,ir_calcul(g,x->valeur,'+',deux));
    *oui=x[2].valeur;
    return "Чи загальна кількість покупців стосується лише третього дня, а не всіх трьох днів?";
}

static const char *pages(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=2 || x->fin>=r->question || x[1].debut<=r->question ||
        strcmp(x->nom,r->explicite?"аркуш":"сторінка") || strcmp(mot_recit(r->c,x->fin+1),"на") ||
        !ir_est(x[1].nom,"дюйм сантиметр") ||
        !meme_nom(mot_recit(r->c,x->fin+2),x[1].nom) ||
        !avant_fait(r,1,"аркуш") || !avant_fait(r,1,"обох") ||
        !avant_fait(r,1,"сторін") || !avant_fait(r,1,"одній") ||
        !avant_fait(r,1,"сторінці") || !cible(r,"сторінок") ||
        !demande(r,"товщина") || !demande(r,"книзі")) return NULL;
    *oui=entier(r,ir_calcul(g,x->valeur,'*',x[1].valeur));
    *non=multiplier_par(r,*oui,2);
    return "Чи вказано кількість сторінок на одиницю товщини, а не кількість двосторонніх аркушів?";
}

static const char *flacons(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || x[2].fin>=r->question || !avant_fait(r,0,"наносить") ||
        !avant_fait(r,0,r->explicite?"щогодини":"щоразу") || !avant_fait(r,0,"пляшках") ||
        !avant_fait(r,0,"об'ємом") || strcmp(x->nom,"унція") ||
        periode(x[1].forme)!=HEURE || !avant_fait(r,2,"день") ||
        !avant_fait(r,2,"протягом") || periode(x[2].forme)!=JOUR ||
        !cible(r,"пляшок") || !demande(r,"крему") || !demande(r,"взяти") ||
        contient(r->c,0,r->question,r->explicite?"щодня":"щогодини щодня") ||
        !entier(r,x[1].valeur) || !entier(r,x[2].valeur) ||
        !ir_controle(g,x[1].valeur,'L',nombre(r,24))) return NULL;
    unsigned dose=effectif_avant(r,0,x->debut,"унцію унції унцій");
    if (!dose) return NULL;
    RefIR volume=multiplier_par(r,x[2].valeur,dose);
    *oui=lots_necessaires(r,ir_calcul(g,volume,'*',x[1].valeur),x->valeur);
    *non=lots_necessaires(r,volume,x->valeur);
    return "Для розрахунку кількості пляшок рахувати одне нанесення на годину замість одного на день?";
}

/* À taux constant, le texte peut omettre la base du pourcentage.
   Le graphe conserve chaque déduction annuelle. */
static const char *depreciation(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[2].fin>=r->question || x[3].debut<=r->question ||
        !x->devise || !avant_fait(r,0,"купив купила") ||
        !avant_fait(r,0,"автомобіль") || strcmp(x[1].forme,"році") ||
        !avant_fait(r,2,"ціна") || !avant_fait(r,2,"знижується") ||
        !avant_fait(r,2,r->explicite?"щороку":"постійною") || strcmp(x[2].forme,"%") ||
        !contient(r->c,x[2].fin,r->question,r->explicite?"початкової":"рік") || strcmp(x[3].forme,"році") ||
        !cible(r,"ціну") || !demande(r,"автомобіля") ||
        contient(r->c,0,r->question,r->explicite?"залишкової":"початкової залишкової лінійно") ||
        !entier(r,x[1].valeur) || !entier(r,x[3].valeur)) return NULL;
    RefIR ans=retirer(r,x[3].valeur,x[1].valeur);
    if (!ans || !ir_controle(g,ans,'L',nombre(r,10))) return NULL;
    RefIR taux=ir_calcul(g,ans,'*',x[2].valeur);
    *non=centieme(r,x->valeur,taux,BAISSE);
    *oui=x->valeur;
    for (int64_t i=0;i<g->noeuds[ans].q.valeur.n && !g->erreur;++i)
        *oui=centieme(r,*oui,x[2].valeur,BAISSE);
    return "Щороку віднімати відсоток від ціни попереднього року, а не від ціни купівлі?";
}

static const char *soins(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[3].fin>=r->question || !x->devise ||
        x->devise!=x[1].devise || x->devise!=x[3].devise ||
        !avant_fait(r,0,"манікюр") || !avant_fait(r,1,"педикюр") ||
        !avant_fait(r,2,"знижку") || strcmp(x[2].forme,"%") ||
        !avant_fait(r,3,"обидва") || !avant_fait(r,3,"додати") ||
        !avant_fait(r,3,"малюнок") || !avant_fait(r,3,"кожному") ||
        !apres_fait(r,3,"ніготь") || !demande(r,"заплатить") ||
        !demande(r,"цілому") || contient(r->c,0,r->question,r->explicite?"ніг ногах":"рук ніг руках ногах")) return NULL;
    RefIR prix=centieme(r,ir_calcul(g,x->valeur,'+',x[1].valeur),x[2].valeur,BAISSE);
    *non=ir_calcul(g,prix,'+',multiplier_par(r,x[3].valeur,10));
    *oui=ir_calcul(g,prix,'+',multiplier_par(r,x[3].valeur,20));
    return "Знижка діє лише на процедури. Чи рахувати малюнок на руках і ногах (20 нігтів замість 10)?";
}

static const char *courses(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=(r->explicite?3u:2u) || x[1].fin>=r->question || !x->devise || x->devise!=x[1].devise ||
        !avant_fait(r,0,"раз") || !avant_fait(r,0,"тиждень") ||
        !avant_fait(r,0,"коштує") || !avant_fait(r,1,"коробку") ||
        !avant_fait(r,1,"витрачає") || !apres_fait(r,1,"чеддер") ||
        !apres_fait(r,1,"вдвічі удвічі") || !apres_fait(r,1,"більше") ||
        !apres_fait(r,1,"сир") || !cible(r,"грошей") || !demande(r,"витрачає") ||
        !demande(r,"приготування") || (!r->explicite &&
        effectif_avant(r,r->question,r->c->t.n,"рік роки років")!=1)) return NULL;
    RefIR fromages=ir_calcul(g,x[1].valeur,'+',multiplier_par(r,x[1].valeur,2));
    RefIR cout=ir_calcul(g,x->valeur,'+',fromages);
    if (r->explicite) {
        *oui=ir_calcul(g,cout,'*',x[2].valeur);
        return "Durée donnée en semaines.";
    }
    *oui=multiplier_par(r,cout,52);
    *non=multiplier_par(r,cout,53);
    return "Беремо одну коробку й обидва сири щоразу. Чи врахувати 52 приготування за рік замість 53?";
}

static const char *traversee(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    if (r->n!=1 || x->fin>=r->question || periode(x->forme)!=HEURE ||
        !avant_fait(r,0,"однаковою") || !avant_fait(r,0,"швидкістю") ||
        !apres_fait(r,0,"перетнути") || !apres_fait(r,0,"шосе") ||
        !cible(r,"часу") || !demande(r,"швидкістю") || !demande(r,"меншою") ||
        !demande(r,"вдвічі удвічі") || !demande(r,"кенгуру") ||
        contient(r->c,0,r->c->t.n,r->explicite?"одночасно":"одночасно послідовно разом черзі")) return NULL;
    unsigned avant=effectif_avant(r,0,x->debut,"кенгуру");
    unsigned apres=effectif_avant(r,r->question,r->c->t.n,"черепахам");
    if (!avant || !apres) return NULL;
    *non=multiplier_par(r,x->valeur,2);
    *oui=multiplier_par(r,partager(r,*non,nombre(r,avant)),apres);
    return "В обох групах тварини переходять шосе по черзі, а не одночасно?";
}

const char *hypotheses(const Releve *r, RefIR *oui, RefIR *non, Convention *profil)
{
    const Composition *t=r->c;
    if (!r->n || r->centimes || r->nb_instants ||
        contient(t,0,t->t.n,"або без # приблизні можливо") ||
        contient(t,0,t->t.n-1,"?") || !ir_est(mot_recit(t,t->t.n-1),"? .")) return NULL;
    for (unsigned i=0;i<t->t.n;++i)
        if (!strcmp(mot_recit(t,i),"не") &&
            !(demande(r,"дерево") && !strcmp(mot_recit(t,i+1),"дає") &&
              !strcmp(mot_recit(t,i+2),"жодного"))) return NULL;
    if (demande(r,"проїхати")) {
        *profil=(Convention){false,"Compter la distance indiquée chaque jour."};
        return trajet(r,oui,non);
    }
    if (contient(t,0,t->t.n,"приблизно")) return NULL;
    if (cible(r,"вантажівок")) {
        *profil=(Convention){false,"Répartir la masse entre les camions, même si un objet doit être divisé."};
        return transport(r,oui,non);
    }
    if (cible(r,"покупців")) {
        *profil=(Convention){false,"Cumuler les trois jours dans le total annoncé."};
        return acheteurs(r,oui,non);
    }
    if (cible(r,"сторінок")) {
        *profil=(Convention){false,"Interpréter la densité comme un nombre de feuilles recto verso."};
        return pages(r,oui,non);
    }
    if (cible(r,"пляшок")) {
        *profil=(Convention){true,"Pour cet exercice, compter une application par heure."};
        return flacons(r,oui,non);
    }
    if (cible(r,"ціну")) {
        *profil=(Convention){false,"Déduire chaque année une part du prix initial."};
        return depreciation(r,oui,non);
    }
    if (demande(r,"заплатить")) {
        *profil=(Convention){false,"Limiter les dessins aux dix ongles des mains."};
        return soins(r,oui,non);
    }
    if (cible(r,"грошей")) {
        *profil=(Convention){true,"Compter 52 préparations par an."};
        return courses(r,oui,non);
    }
    if (cible(r,"часу")) {
        *profil=(Convention){true,"Faire traverser les animaux un par un."};
        return traversee(r,oui,non);
    }
    return conventions(r,oui,non,profil);
}

/* Choisir une relation uniquement sur un indice positif du récit.
   Chaque lecteur conserve les contrôles de dimensions et de partage. */
RefIR choix_explicite(const Releve *r)
{
    const Observation *x=r->faits;
    RefIR a=0,b=0;
    if (cible(r,"вантажівок") && avant_fait(r,1,"кожна") &&
        demande(r,"можна") && demande(r,"розділити поділити") && demande(r,"частини"))
        return transport(r,&a,&b)?b:0;
    if (demande(r,"проїхати") && avant_fait(r,2,"щодня щоденно"))
        return trajet(r,&a,&b)?b:0;
    if (cible(r,"покупців") && avant_fait(r,2,"всі усі") && avant_fait(r,2,"дні"))
        return acheteurs(r,&a,&b)?b:0;
    if (cible(r,"сторінок") && !strcmp(x->nom,"аркуш"))
        return pages(r,&a,&b)?b:0;
    if (cible(r,"пляшок") && avant_fait(r,0,"щогодини"))
        return flacons(r,&a,&b)?a:0;
    if (cible(r,"ціну") && avant_fait(r,2,"щороку") && apres_fait(r,2,"початкової"))
        return depreciation(r,&a,&b)?b:0;
    if (demande(r,"заплатить") && avant_fait(r,3,"рук руках") && avant_fait(r,3,"десяти"))
        return soins(r,&a,&b)?b:0;
    if (cible(r,"часу") && demande(r,"черзі") && demande(r,"групі"))
        return traversee(r,&a,&b)?a:0;
    if (r->n==3 && x[2].debut>r->question && periode(x[2].forme)==SEMAINE &&
        avant_fait(r,0,"одну") && avant_fait(r,0,"коробку") && entier(r,x[2].valeur))
        return courses(r,&a,&b)?a:0;
    return 0;
}

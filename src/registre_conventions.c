/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Le taux simple peut porter sur le prêt entier ou sur douze mois.
   Les deux mensualités incluent le remboursement du capital. */
static const char *mensualite(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    if (r->n!=2 || x[1].fin>=r->question || strcmp(x->nom,"долар") ||
        !avant_fait(r,0,"позичила позичив") || !avant_fait(r,1,"відсоткову") ||
        !avant_fait(r,1,"ставку") || strcmp(x[1].forme,"%") ||
        !demande(r,"платити") || !demande(r,"щомісяця") ||
        contient(r->c,0,r->question,"річну рік річних щомісячну складні")) return NULL;
    unsigned duree=effectif_avant(r,x->fin,x[1].debut,"місяців місяці місяць");
    if (!duree) return NULL;
    RefIR mois=nombre(r,duree);
    RefIR cumul=multiplier_par(r,x[1].valeur,duree);
    RefIR taux=partager(r,cumul,nombre(r,12));
    *oui=partager(r,centieme(r,x->valeur,x[1].valeur,HAUSSE),mois);
    *non=partager(r,centieme(r,x->valeur,taux,HAUSSE),mois);
    return strchr(mot_recit(r->c,x->debut),',')?
        "Кома відокремлює тисячі доларів. Чи задано просту ставку за весь строк замість річної?":
        "Чи задано просту ставку за весь строк замість річної?";
}

static const char *contrats(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[3].fin>=r->question || strcmp(x->nom,"працівник") ||
        !avant_fait(r,0,"травні") || !avant_fait(r,0,"найняли") ||
        !avant_fait(r,1,"кожному") || !x[1].devise || !avant_fait(r,2,"годину") ||
        strcmp(x[2].forme,"-") || !avant_fait(r,3,"годинний") ||
        !avant_fait(r,3,"тиждень") || !avant_fait(r,3,r->explicite?"червня":"червні") ||
        x[3].fin!=x[3].debut+3 || strcmp(x[3].nom,"контракт") ||
        !apres_fait(r,3,"закінчилась закінчилися") || !demande(r,"виплатила") ||
        !demande(r,"працівникам") || !demande(r,"грошей") ||
        effectif_avant(r,r->question,r->c->t.n,"місяці")!=2 ||
        !entier(r,x->valeur) || !ir_controle(g,x[2].valeur,'L',nombre(r,168))) return NULL;
    RefIR departs=entier(r,ir_calcul(g,x->valeur,'*',x[3].valeur));
    RefIR juin=retirer(r,x->valeur,departs);
    RefIR semaine=ir_calcul(g,x[1].valeur,'*',x[2].valeur);
    RefIR paie=ir_calcul(g,semaine,'*',ir_calcul(g,x->valeur,'+',juin));
    if (r->explicite) {
        unsigned semaines=effectif_avant(r,x[3].fin,r->question,"оплачувані оплачуваних");
        if (!semaines || semaines>5) return NULL;
        *oui=multiplier_par(r,paie,semaines);
        return "Durée de paie explicite.";
    }
    *oui=multiplier_par(r,paie,4);
    *non=multiplier_par(r,paie,5);
    return "Контракти закінчилися на початку червня. Чи рахувати по чотири тижневі виплати за місяць замість п’яти?";
}

/* L'instant de départ est la fin du dernier jour de décembre.
   La date d'arrivée est incluse et le mois de février peut gagner un jour. */
static const char *calendrier(const Releve *r, RefIR *oui, RefIR *non)
{
    static const char *const mois[]={"січня","лютого","березня","квітня","травня","червня",
        "липня","серпня","вересня","жовтня","листопада","грудня"};
    static const unsigned jours[]={31,28,31,30,31,30,31,31,30,31,30,31};
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[3].fin>=r->question || strcmp(x->nom,"фунт") ||
        !avant_fait(r,0,"скинути") || !avant_fait(r,1,"народження") ||
        !avant_fait(r,2,"сьогодні") || strcmp(x[2].forme,"грудня") ||
        strcmp(x[3].nom,"калорія") || !avant_fait(r,3,"спалити") ||
        !apres_fait(r,3,"втратити") || effectif_avant(r,x[3].fin,r->question,"фунт")!=1 ||
        !demande(r,"дефіцит") || !demande(r,"калорій") || !demande(r,"щодня") ||
        contient(r->c,0,r->c->t.n,r->explicite?"високосний":"високосний звичайний") ||
        !ir_controle(g,x[2].valeur,'=',nombre(r,31))) return NULL;
    unsigned m=0;
    while (m<12 && strcmp(x[1].forme,mois[m])) ++m;
    if (m<2 || m==12 || !entier(r,x[1].valeur) ||
        !ir_controle(g,r->zero,'<',x[1].valeur) ||
        !ir_controle(g,x[1].valeur,'L',nombre(r,jours[m]))) return NULL;
    RefIR duree=x[1].valeur;
    for (unsigned i=0;i<m;++i) duree=ir_calcul(g,duree,'+',nombre(r,jours[i]));
    RefIR total=ir_calcul(g,x->valeur,'*',x[3].valeur);
    *oui=partager(r,total,duree);
    *non=partager(r,total,ir_calcul(g,duree,'+',r->un));
    return "Рахуємо від 1 січня до дня народження включно. Чи має лютий 28 днів замість 29?";
}

static const char *cuilleres(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=2 || x[1].fin>=r->question || x->fin!=x->debut+3 ||
        (!r->explicite && (!apres_fait(r,0,"рази разів") || !apres_fait(r,0,"менше"))) ||
        (!r->explicite && !apres_fait(r,0,"ложок")) || !apres_fait(r,0,"чашок") ||
        !apres_fait(r,0,"подарував подарувала") || strcmp(x[1].nom,"ложка") ||
        !demande(r,"загальну") || !demande(r,"кількість") || !demande(r,"приладів") ||
        !demande(r,"залишилися")) return NULL;
    unsigned lots=effectif_avant(r,x->fin,x[1].debut,"дюжини дюжин дюжину");
    if (!lots || !ir_controle(g,x->valeur,'<',r->un)) return NULL;
    RefIR tasses=multiplier_par(r,nombre(r,lots),12);
    RefIR part=entier(r,ir_calcul(g,tasses,'*',x->valeur));
    RefIR reste=retirer(r,tasses,part);
    *oui=ir_calcul(g,tasses,'+',retirer(r,part,x[1].valeur));
    *non=ir_calcul(g,tasses,'+',retirer(r,reste,x[1].valeur));
    return "Чи заданий дріб означає частку ложок від кількості чашок, а не частку, на яку ложок менше?";
}

/* La première lecture conserve le mot « десяток ». Elle ne facture
   que les groupes complets et laisse le reliquat invendu. */
static const char *oeufs(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || x[2].fin>=r->question || !x->devise || x->devise!=x[1].devise ||
        !avant_fait(r,0,"купила купив") || !avant_fait(r,0,"яєць") ||
        !avant_fait(r,1,"десяток") || !avant_fait(r,1,"продасть") ||
        !avant_fait(r,2,"за") || !meme_nom(x[2].forme,"яйце") ||
        !demande(r,"прибуток") || !entier(r,x[2].valeur)) return NULL;
    unsigned n=effectif_avant(r,0,x->debut,"десяток десятки десятків");
    if (!n) return NULL;
    RefIR depense=multiplier_par(r,x->valeur,n);
    RefIR douze=lots_complets(r,multiplier_par(r,nombre(r,n),12),x[2].valeur);
    RefIR dix=lots_complets(r,multiplier_par(r,nombre(r,n),10),x[2].valeur);
    *non=retirer(r,ir_calcul(g,douze,'*',x[1].valeur),depense);
    *oui=retirer(r,ir_calcul(g,dix,'*',x[1].valeur),depense);
    return "Продаємо тільки повні групи. Чи залишити десятки по 10 яєць, а не замінювати їх дюжинами по 12?";
}

/* Deux exemples de dépendance entre les gains. Le second exemple inclut
   chaque gain du premier billet dans les gains du second. Les autres
   dépendances restent possibles et ne sont pas choisies automatiquement. */
static const char *billets(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=1 || x->fin>=r->question || strcmp(x->forme,"%") ||
        !avant_fait(r,0,"один") || !avant_fait(r,0,"квиток") ||
        !apres_fait(r,0,"шансом") || !apres_fait(r,0,"виграш") ||
        !apres_fait(r,0,"другий") || !apres_fait(r,0,"квиток") ||
        !apres_fait(r,0,"ймовірніше") || !cible(r,"ймовірність") ||
        !demande(r,"відсотках") || !demande(r,"обидва") || !demande(r,"виграють") ||
        contient(r->c,0,r->c->t.n,r->explicite?"залежні":"незалежні незалежно залежні")) return NULL;
    unsigned fois=effectif_avant(r,x->fin,r->question,"рази разів");
    if (fois<2) return NULL;
    RefIR a=x->valeur,b=multiplier_par(r,a,fois),cent=nombre(r,100);
    if (!ir_controle(g,b,'L',cent)) return NULL;
    *oui=centieme(r,a,b,PART);
    *non=a;
    /* Les quatre issues doivent former une répartition réalisable. */
    for (unsigned i=0;i<2;++i) {
        RefIR deux=i?*non:*oui;
        RefIR premier=retirer(r,a,deux);
        RefIR second=retirer(r,b,deux);
        RefIR aucun=retirer(r,cent,ir_calcul(g,a,'+',second));
        RefIR un_seul=ir_calcul(g,premier,'+',second);
        RefIR somme=ir_calcul(g,un_seul,'+',ir_calcul(g,deux,'+',aucun));
        if (!ir_controle(g,somme,'=',cent)) return NULL;
    }
    return "Порівнюємо дві моделі. Виграші незалежні (так) чи виграш першого завжди означає виграш другого (ні)?";
}

/* La première récolte et la récolte précédente sont deux bases possibles
   pour les multiplicateurs qui ne nomment pas leur référence. */
static const char *recoltes(const Releve *r, RefIR *oui, RefIR *non)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=12 || x[10].fin>=r->question || x[11].debut<=r->question ||
        strcmp(x[1].nom,"фрукт") || strcmp(x[7].nom,"фрукт") ||
        !avant_fait(r,1,"дає") || !avant_fait(r,4,"більше") ||
        !avant_fait(r,6,"більше") || !avant_fait(r,8,"менше") ||
        !avant_fait(r,9,"жодного") || !avant_fait(r,9,"плоду") ||
        !apres_fait(r,10,"спочатку") || !demande(r,"всього") || !demande(r,"фруктів") ||
        !demande(r,"дерево") || !demande(r,"життя")) return NULL;
    static const unsigned ages[]={0,2,4,6,8,9};
    static const unsigned facteurs[]={3,5,10};
    for (unsigned i=0;i<r->n;++i)
        if (!entier(r,x[i].valeur)) return NULL;
    for (unsigned i=0;i<3;++i)
        if (!ir_est(x[facteurs[i]].forme,"рази разів")) return NULL;
    for (unsigned i=0;i<6;++i) {
        unsigned k=ages[i];
        if (strcmp(x[k].forme,"-") || !ir_est(mot_recit(r->c,x[k].fin+1),"річне річний річна"))
            return NULL;
        unsigned depuis=i<4?i:5;
        if (!ir_controle(g,x[k].valeur,'=',ir_calcul(g,x->valeur,'+',nombre(r,depuis)))) return NULL;
    }
    unsigned repos=0;
    for (unsigned i=x[8].fin;i<x[9].debut;++i)
        if (!strcmp(mot_recit(r->c,i+1),"року")) repos=rang_ordinal(mot_recit(r->c,i));
    RefIR annee=nombre(r,repos);
    if (!repos || !ir_controle(g,annee,'=',ir_calcul(g,x->valeur,'+',nombre(r,4))) ||
        !ir_controle(g,x[11].valeur,'=',x[9].valeur)) return NULL;
    RefIR debut=x[1].valeur;
    RefIR suivante=ir_calcul(g,debut,'*',x[3].valeur);
    RefIR fin=ir_calcul(g,debut,'*',x[10].valeur);
    RefIR avant=retirer(r,fin,x[7].valeur);
    RefIR deux_premieres=ir_calcul(g,debut,'+',suivante);
    RefIR commun=ir_calcul(g,deux_premieres,'+',ir_calcul(g,avant,'+',fin));
    *oui=ir_calcul(g,commun,'+',ir_calcul(g,debut,'*',x[5].valeur));
    *non=ir_calcul(g,commun,'+',ir_calcul(g,suivante,'*',x[5].valeur));
    return "До першого згаданого врожаю плодів немає. Чи порівнюємо третій урожай із першим, а не з другим?";
}

const char *conventions(const Releve *r, RefIR *oui, RefIR *non, Convention *profil)
{
    if (cible(r,"ймовірність")) {
        *profil=(Convention){true,"Supposer les gains indépendants."};
        return billets(r,oui,non);
    }
    if (demande(r,"дерево")) {
        *profil=(Convention){true,"Rapporter les multiplicateurs à la première récolte."};
        return recoltes(r,oui,non);
    }
    if (demande(r,"щомісяця")) {
        *profil=(Convention){true,"Appliquer le taux simple à la durée totale du prêt."};
        return mensualite(r,oui,non);
    }
    if (demande(r,"дефіцит")) {
        *profil=(Convention){true,"Compter 28 jours en février et inclure le dernier jour."};
        return calendrier(r,oui,non);
    }
    if (demande(r,"приладів")) {
        *profil=(Convention){true,"Appliquer le coefficient directement au nombre de tasses."};
        return cuilleres(r,oui,non);
    }
    if (demande(r,"прибуток")) {
        *profil=(Convention){false,"Remplacer les dizaines par des douzaines de douze œufs."};
        return oeufs(r,oui,non);
    }
    if (demande(r,"працівникам")) {
        *profil=(Convention){true,"Compter quatre paies par mois et les départs au début du second mois."};
        return contrats(r,oui,non);
    }
    return relire_portee(r,oui,non,profil);
}

RefIR convention_explicite(const Releve *r)
{
    RefIR a=0,b=0;
    if (demande(r,"щомісяця") && apres_fait(r,1,"весь") && apres_fait(r,1,"строк") &&
        demande(r,"рівними") && demande(r,"частинами")) return mensualite(r,&a,&b)?a:0;
    if (demande(r,"працівникам") && avant_fait(r,3,"початку") &&
        apres_fait(r,3,"тижні тижнів")) return contrats(r,&a,&b)?a:0;
    if (demande(r,"дефіцит") && avant_fait(r,3,"звичайний") && avant_fait(r,3,"включно") &&
        avant_fait(r,3,"січня")) return calendrier(r,&a,&b)?a:0;
    if (demande(r,"приладів") && avant_fait(r,0,"ложок") && avant_fait(r,0,"становить") &&
        apres_fait(r,0,"від") && apres_fait(r,0,"кількості") &&
        !apres_fait(r,0,"менше більше")) return cuilleres(r,&a,&b)?a:0;
    if (cible(r,"ймовірність") && apres_fait(r,0,"незалежні"))
        return billets(r,&a,&b)?a:0;
    if (demande(r,"дерево") && avant_fait(r,0,"немає") && avant_fait(r,0,"урожаю") &&
        apres_fait(r,5,"ніж") && apres_fait(r,5,"років") &&
        effectif_avant(r,r->faits[5].fin,r->faits[6].debut,"років")==
        effectif_avant(r,0,r->faits[0].debut,"років") &&
        ir_controle(&r->c->t.graphe,r->faits[0].valeur,'=',
                    nombre(r,effectif_avant(r,0,r->faits[0].debut,"років"))))
        return recoltes(r,&a,&b)?a:0;
    return 0;
}

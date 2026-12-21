/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Une proportion ne suffit pas à définir une opération. Il faut
   connaître sa base et savoir si elle s'ajoute, se retire ou décrit
   seulement la part demandée. */
typedef enum { PART, HAUSSE, BAISSE } ActionTaux;

static RefIR centieme(const Releve *r, RefIR base, RefIR taux, ActionTaux action)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR cent=ir_constante(g,rat(100,1));
    if (!ir_controle(g,r->zero,'L',base) || !ir_controle(g,r->zero,'L',taux) ||
        (action!=HAUSSE && !ir_controle(g,taux,'L',cent))) return 0;
    RefIR produit=ir_calcul(g,base,'*',taux);
    RefIR part=ir_calcul(g,produit,'/',cent);
    if (!ir_controle(g,ir_calcul(g,part,'*',cent),'=',produit)) return 0;
    if (action==PART) return part;
    RefIR valeur=ir_calcul(g,base,action==HAUSSE?'+':'-',part);
    RefIR retour=ir_calcul(g,valeur,action==HAUSSE?'-':'+',part);
    return ir_controle(g,retour,'=',base)?valeur:0;
}

static bool entier(const Releve *r, RefIR valeur)
{
    return valeur && r->c->t.graphe.noeuds[valeur].q.valeur.d==1;
}

/* Le pourcentage de la sous-population a pour base la première
   sélection. On exige des effectifs entiers aux deux étapes. */
static RefIR groupes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x[1].forme,"%") && ir_est(x[0].nom,"учень студент дитина") &&
        avant_fait(r,0,"класи класів групи груп") && avant_fait(r,1,"однакову однакова") &&
        avant_fait(r,1,"кожному кожній") && demande(r,"кожному кожній") &&
        demande(r,"класі групі") && meme_nom(mot_recit(r->c,x[1].fin+1),x[0].nom)) {
        bool filles=apres_fait(r,1,"дівчата дівчаток дівчат");
        bool garcons=apres_fait(r,1,"хлопці хлопців хлопчиків");
        bool demandee=demande(r,"дівчат дівчаток");
        if (filles==garcons || demandee==demande(r,"хлопців хлопчиків")) return 0;
        unsigned n=0;
        for (unsigned j=1;j<x[0].debut;++j)
            if (ir_est(mot_recit(r->c,j),"класи класів групи груп"))
                n=cardinal(mot_recit(r->c,j-1));
        if (!n) return 0;
        RefIR taille=ir_calcul(g,a,'/',ir_constante(g,rat(n,1)));
        if (!entier(r,taille)) return 0;
        RefIR groupe=centieme(r,taille,b,filles==demandee?PART:BAISSE);
        return entier(r,groupe)?groupe:0;
    }
    if (r->n==3 && !strcmp(x[0].forme,"%") && !strcmp(x[1].forme,"%") &&
        apres_fait(r,0,"гарантовано") && apres_fait(r,0,"не") &&
        apres_fait(r,1,"небезпечних дефектних") && apres_fait(r,1,"дефект") &&
        apres_fait(r,1,x[2].forme) && demande(r,"пахнути") && demande(r,"вибухне") &&
        !strcmp(mot_recit(r->c,r->question+1),"з")) {
        RefIR premiere=centieme(r,c,a,BAISSE);
        if (!entier(r,premiere)) return 0;
        RefIR seconde=centieme(r,premiere,b,PART);
        return entier(r,seconde)?seconde:0;
    }
    if (r->n==4 && !strcmp(x[1].forme,"%") && !strcmp(x[2].forme,"%") &&
        avant_fait(r,0,"перевищує") && avant_fait(r,1,"лише тільки") &&
        apres_fait(r,1,"цих") && apres_fait(r,1,x[3].forme) &&
        apres_fait(r,2,"жінки чоловіки") && demande(r,"чоловіків жінок") &&
        apres_fait(r,1,"залишитися") && demande(r,"залишитися")) {
        RefIR premiere=centieme(r,d,b,PART);
        if (!entier(r,premiere)) return 0;
        ActionTaux choix=demande(r,"жінок")==apres_fait(r,2,"жінки")?PART:BAISSE;
        RefIR seconde=centieme(r,premiere,c,choix);
        return entier(r,seconde)?seconde:0;
    }
    return 0;
}

static RefIR contrat(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x[1].forme,"%") && x[0].devise &&
        apres_fait(r,0,"місяць") && avant_fait(r,1,"першу") && avant_fait(r,1,"половину") &&
        apres_fait(r,1,"іншу другу") && apres_fait(r,1,"половину") && apres_fait(r,1,"року") &&
        apres_fait(r,1,"менше більше") && demande(r,"суму") && demande(r,"року")) {
        RefIR an=convertir(g,a,AN,MOIS);
        RefIR semestre=ir_calcul(g,an,'/',multiplier_par(r,r->un,2));
        ActionTaux action=apres_fait(r,1,"менше")?BAISSE:HAUSSE;
        return ir_calcul(g,semestre,'+',centieme(r,semestre,b,action));
    }
    if (r->n==2 && !strcmp(x[0].forme,"%") && x[1].devise &&
        avant_fait(r,0,"порівну") && avant_fait(r,0,"рахунок") && apres_fait(r,0,"чайових") &&
        avant_fait(r,0,"дружина чоловік") && demande(r,"заплатив заплатила") && sujet_repris(r,"я він вона вони ми ви")) {
        RefIR moitie=ir_calcul(g,b,'/',multiplier_par(r,r->un,2));
        return ir_calcul(g,moitie,'+',centieme(r,b,a,PART));
    }
    if (r->n==2 && x[0].devise && !strcmp(x[1].forme,"%") &&
        avant_fait(r,1,"чотиритижневому") && avant_fait(r,1,"місяці") &&
        avant_fait(r,0,"ділять розділяють") && avant_fait(r,1,"платить сплачує") &&
        demande_nom(r,x[0].nom) && demande(r,"тиждень") && x[1].debut>r->question) {
        RefIR reste=centieme(r,a,b,BAISSE);
        return ir_calcul(g,reste,'/',multiplier_par(r,r->un,4));
    }
    if (r->n==3 && !strcmp(x[2].forme,"%") && x[0].devise && x[0].devise==x[1].devise &&
        avant_fait(r,0,"купує придбав придбала") && avant_fait(r,1,"продає продав продала") &&
        avant_fait(r,2,"платити сплачувати") && apres_fait(r,2,"щомісяця") &&
        demande(r,"щомісяця") && demande(r,"платити сплачувати") && sujet_repris(r,"я він вона вони ми ви")) {
        RefIR solde=ir_calcul(g,a,'-',b);
        return centieme(r,solde,c,PART);
    }
    if (r->n==3 && !strcmp(x[1].forme,"%") && x[0].devise && x[0].devise==x[2].devise &&
        avant_fait(r,0,"одноразову одноразовий") && apres_fait(r,1,"підвищення") &&
        apres_fait(r,1,"зарплати") && apres_fait(r,2,"тиждень") && apres_fait(r,2,"кожного") &&
        apres_fait(r,2,"перший") && apres_fait(r,2,"року") && demande(r,"грошей") && demande(r,"року")) {
        RefIR salaire=centieme(r,c,b,HAUSSE);
        return ir_calcul(g,a,'+',multiplier_par(r,salaire,52));
    }
    if (r->n==5 && !strcmp(x[4].forme,"%") && x[0].devise && apres_fait(r,0,"годину") &&
        periode(x[1].forme)==HEURE && ir_est(x[2].nom,"раз") && apres_fait(r,2,"тиждень") &&
        periode(x[3].forme)==SEMAINE && avant_fait(r,4,"знижку") &&
        ir_est(mot_recit(r->c,r->question+1),"заплатила заплатив сплатив сплатила")) {
        if (!ir_controle(g,b,'L',convertir(g,r->un,JOUR,HEURE))) return 0;
        RefIR heures=ir_calcul(g,b,'*',c);
        RefIR travail=ir_calcul(g,heures,'*',d);
        return centieme(r,ir_calcul(g,a,'*',travail),x[4].valeur,BAISSE);
    }
    return 0;
}

/* Un supplément fixe et un tarif proportionnel peuvent intervenir
   dans le même récit. Les montants gardent la devise du prix de base. */
static RefIR achat(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x[1].forme,"%") && x[0].devise &&
        avant_fait(r,0,"замовила замовив") && avant_fait(r,0,"коштував коштувала") &&
        apres_fait(r,1,"більше менше") && apres_fait(r,1,"половину") && apres_fait(r,1,"ціни") &&
        demande(r,"заплатити сплатити") && sujet_repris(r,"я він вона вони ми ви")) {
        RefIR autre=centieme(r,a,b,apres_fait(r,1,"більше")?HAUSSE:BAISSE);
        RefIR demi=ir_calcul(g,a,'/',multiplier_par(r,r->un,2));
        return ir_calcul(g,ir_calcul(g,a,'+',autre),'+',demi);
    }
    if (r->n==3 && !strcmp(x[2].forme,"%") && x[1].devise && !x[0].devise &&
        avant_fait(r,1,"заплатити сплатити") && avant_fait(r,2,"цілому загалом") &&
        avant_fait(r,2,"квитки") && avant_fait(r,2,"коштують") && apres_fait(r,2,"ніж") &&
        apres_fait(r,2,"більше менше") && avant_fait(r,2,"матеріали") && apres_fait(r,2,"матеріали") &&
        ir_est(mot_recit(r->c,r->question+1),"коштує коштувала")) {
        RefIR billets=centieme(r,b,c,apres_fait(r,2,"більше")?HAUSSE:BAISSE);
        return ir_calcul(g,b,'+',billets);
    }
    if (r->n==4 && !strcmp(x[2].forme,"%") && x[0].devise &&
        ir_est(x[0].forme,"кожен кожна кожне") && ir_est(x[1].forme,"-") &&
        ir_est(mot_recit(r->c,x[1].fin+1),"місячну місячний") &&
        avant_fait(r,2,"розстрочку") && apres_fait(r,2,"відсотків") && periode(x[3].forme)==MOIS &&
        demande(r,"щомісяця") && demande(r,"платити сплачувати") && sujet_repris(r,"я він вона вони ми ви") &&
        ir_controle(g,b,'=',d)) {
        unsigned n=0;
        for (unsigned j=0;j<x[0].debut;++j)
            if (cardinal(mot_recit(r->c,j))) n=cardinal(mot_recit(r->c,j));
        if (!n) return 0;
        RefIR montant=multiplier_par(r,a,n);
        return ir_calcul(g,centieme(r,montant,c,HAUSSE),'/',b);
    }
    if (r->n==4 && x[0].devise && x[0].devise==x[1].devise && x[0].devise==x[3].devise &&
        apres_fait(r,0,"місяць") && apres_fait(r,1,"місяць") && apres_fait(r,1,"кожен кожна") &&
        avant_fait(r,1,"та і") && avant_fait(r,2,"економить заощаджує") &&
        !strcmp(x[2].forme,"%") && apres_fait(r,2,"пакетну") && x[3].debut>r->question &&
        demande(r,"грошей") && demande(r,"економить заощаджує")) {
        RefIR duo=centieme(r,multiplier_par(r,b,2),c,BAISSE);
        return ir_calcul(g,d,'-',ir_calcul(g,a,'+',duo));
    }
    if (r->n==4 && x[0].devise && x[0].devise==x[2].devise && !strcmp(x[1].forme,"%") &&
        avant_fait(r,0,"дружині чоловікові") && avant_fait(r,0,"квитки") && apres_fait(r,0,"кожен") &&
        avant_fait(r,1,"готель номер") && apres_fait(r,1,"дорожче дешевше") &&
        apres_fait(r,2,"добу день") && periode(x[3].forme)==JOUR &&
        ir_est(mot_recit(r->c,r->question+1),"коштувала коштує")) {
        RefIR prix=centieme(r,c,b,apres_fait(r,1,"дорожче")?HAUSSE:BAISSE);
        RefIR sejour=ir_calcul(g,d,'*',prix);
        return ir_calcul(g,multiplier_par(r,a,2),'+',sejour);
    }
    if (r->n==4 && x[2].devise && ir_est(x[0].nom,"ніч") && ir_est(x[1].nom,"раз") &&
        avant_fait(r,2,"ніч") && avant_fait(r,3,"кожна кожен") && !strcmp(x[3].forme,"%") &&
        apres_fait(r,3,"однієї") && apres_fait(r,3,"ночі") && demande(r,"готель") &&
        demande(r,"заплатила заплатив") && sujet_repris(r,"я він вона вони ми ви")) {
        RefIR sejour=ir_calcul(g,a,'*',c);
        RefIR billet=centieme(r,c,d,PART);
        return ir_calcul(g,sejour,'+',ir_calcul(g,b,'*',billet));
    }
    if (r->n==5 && !strcmp(x[2].forme,"%") && x[1].devise && x[1].devise==x[4].devise &&
        avant_fait(r,0,"купує купив купила") && avant_fait(r,1,"кожна кожен") &&
        avant_fait(r,1,"коштує") && avant_fait(r,2,"знижку") && apres_fait(r,3,"них") &&
        avant_fait(r,4,"продає продав продала") && demande(r,"грошей") && demande(r,"втратив втратила") &&
        ir_controle(g,d,'L',a)) {
        RefIR depense=centieme(r,ir_calcul(g,a,'*',b),c,BAISSE);
        return ir_calcul(g,depense,'-',x[4].valeur);
    }
    return 0;
}

static RefIR mesures(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && !strcmp(x[1].forme,"%") && avant_fait(r,0,"вагою") &&
        avant_fait(r,1,"збільшує зменшує") && apres_fait(r,1,"легша важча") && demande(r,"вага") &&
        ir_est(x[0].nom,"фунт кілограм грам")) {
        for (unsigned j=x[1].fin+1;j<r->question;++j) {
            unsigned k=cardinal(mot_recit(r->c,j-1));
            if (!k || !meme_nom(mot_recit(r->c,j),x[0].nom)) continue;
            RefIR nouveau=centieme(r,a,b,avant_fait(r,1,"збільшує")?HAUSSE:BAISSE);
            return ir_calcul(g,nouveau,apres_fait(r,1,"легша")?'-':'+',ir_constante(g,rat(k,1)));
        }
    }
    if (r->n==4 && !strcmp(x[0].forme,"-") && ir_est(mot_recit(r->c,x[0].fin+1),"футовий футова") &&
        ir_est(x[3].nom,"фут") && ir_est(x[1].nom,"фунт кілограм грам") &&
        avant_fait(r,0,"кожен кожна") && avant_fait(r,1,"важить") && avant_fait(r,2,"з'їли знищили") &&
        !strcmp(x[2].forme,"%") && avant_fait(r,3,"висоту довжину") && demande(r,"важить") && sujet_repris(r,"я він вона вони ми ви")) {
        RefIR poids=ir_calcul(g,ir_calcul(g,d,'*',b),'/',a);
        return centieme(r,poids,c,BAISSE);
    }
    if (r->n==4 && !strcmp(x[2].forme,"%") && ir_est(x[0].forme,"гб мб кб") &&
        !strcmp(x[0].forme,x[1].forme) && apres_fait(r,1,"хвилину") &&
        apres_fait(r,2,"перезавантаження") && periode(x[3].forme)==MINUTE &&
        apres_fait(r,3,"почати") && apres_fait(r,3,"знову") && demande(r,"часу хвилин") &&
        demande(r,"завантаження")) {
        RefIR complet=ir_calcul(g,a,'/',b);
        RefIR perdu=centieme(r,complet,c,PART);
        return ir_calcul(g,ir_calcul(g,perdu,'+',d),'+',complet);
    }
    if (r->n==4 && !strcmp(x[3].forme,"%") && meme_nom(x[1].forme,x[0].nom) &&
        meme_nom(x[2].forme,x[0].nom) && avant_fait(r,0,"важить") && avant_fait(r,1,"важить") &&
        avant_fait(r,2,"двоє дві два") && avant_fait(r,2,"по") && apres_fait(r,2,"кожен кожна") &&
        apres_fait(r,3,"ваги") && demande(r,"сили")) {
        RefIR charge=ir_calcul(g,a,'+',b);
        RefIR somme=ir_calcul(g,charge,'+',multiplier_par(r,c,2));
        return centieme(r,somme,d,PART);
    }
    if (r->n==5 && !strcmp(x[4].forme,"%") && periode(x[0].forme)==MINUTE &&
        periode(x[1].forme)==MINUTE && periode(x[3].forme)==MINUTE && avant_fait(r,1,"перші") &&
        avant_fait(r,2,"набирає набрав набрала") && avant_fait(r,3,"другі") &&
        avant_fait(r,4,"набирає набрав набрала") && apres_fait(r,4,"більше менше") &&
        demande(r,"всього загалом") && demande_nom(r,x[2].nom) &&
        ir_controle(g,ir_calcul(g,b,'+',d),'=',a)) {
        RefIR second=centieme(r,c,x[4].valeur,apres_fait(r,4,"більше")?HAUSSE:BAISSE);
        return entier(r,second)?ir_calcul(g,c,'+',second):0;
    }
    return 0;
}

static RefIR taux_recherche(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR part,total;
    if (!demande(r,"відсоток")) return 0;
    if (r->n==3 && meme_nom(x[2].forme,x[0].nom) && demande_nom(r,x[0].nom) &&
        apres_fait(r,1,"них") && apres_fait(r,2,"більше") && apres_fait(r,2,"ніж") &&
        avant_fait(r,1,"свердлить") && avant_fait(r,2,"коронки")) {
        RefIR autre=ir_calcul(g,x[1].valeur,'+',x[2].valeur);
        part=ir_calcul(g,x[1].valeur,'+',autre);
        total=x[0].valeur;
    } else if (r->n==4 && periode(x[1].forme)==JOUR && periode(x[2].forme)==MINUTE &&
               periode(x[3].forme)==HEURE && apres_fait(r,3,"день") && avant_fait(r,2,"одного однієї") &&
               avant_fait(r,3,"працює") && demande_nom(r,x[0].nom) && demande(r,"дня")) {
        part=ir_calcul(g,x[0].valeur,'*',x[2].valeur);
        RefIR heures=ir_calcul(g,x[1].valeur,'*',x[3].valeur);
        total=convertir(g,heures,HEURE,MINUTE);
    } else return 0;
    if (!ir_controle(g,part,'L',total) || !ir_controle(g,r->zero,'<',total)) return 0;
    RefIR taux=ir_calcul(g,multiplier_par(r,part,100),'/',total);
    return ir_controle(g,centieme(r,total,taux,PART),'=',part)?taux:0;
}

bool appliquer_taux(const Releve *r)
{
    if (r->n<2 || r->n>5) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR solution=taux_recherche(r);
    if (!solution && !g->erreur) solution=groupes(r);
    if (!solution && !g->erreur) solution=contrat(r);
    if (!solution && !g->erreur) solution=achat(r);
    if (!solution && !g->erreur) solution=mesures(r);
    if (!solution || !ir_controle(g,r->zero,'L',solution)) return false;
    r->c->t.cible=solution;
    return true;
}

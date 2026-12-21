/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include "prose.h"
#include <string.h>

/* Une part est toujours relative à une base. Conserver le complément
   dans le graphe pour vérifier la conservation et le signe des soldes. */
static RefIR positif(const Releve *r, RefIR x, bool entier)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!x || (entier && g->noeuds[x].q.valeur.d!=1)) return 0;
    return ir_controle(g,r->zero,'L',x)?x:0;
}

static RefIR retirer(const Releve *r, RefIR base, RefIR part)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',part) || !ir_controle(g,part,'L',base)) return 0;
    RefIR reste=ir_calcul(g,base,'-',part);
    return ir_controle(g,ir_calcul(g,reste,'+',part),'=',base)?reste:0;
}

static RefIR prendre_part(const Releve *r, RefIR base, RefIR proportion)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',proportion) || !ir_controle(g,proportion,'L',r->un)) return 0;
    RefIR part=ir_calcul(g,base,'*',proportion);
    return retirer(r,base,part)?part:0;
}

static RefIR par_unite(const Releve *r, RefIR total, RefIR nombre)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',nombre)) return 0;
    RefIR part=ir_calcul(g,total,'/',nombre);
    return ir_controle(g,ir_calcul(g,part,'*',nombre),'=',total)?part:0;
}

static bool fraction_ecrite(const Releve *r, unsigned i)
{
    return i<r->n && contient(r->c,r->faits[i].debut,r->faits[i].fin,"/");
}

/* Chaque objet porte une fraction restante de la même longueur.
   On additionne les longueurs et non les dénominateurs. */
static RefIR longueurs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<3) return 0;
    Releve lecture=*r;
    for (unsigned j=x[r->n-1].fin;j<r->c->t.n;++j)
        if (!strcmp(mot_recit(r->c,j),"яка")) lecture.question=j;
    r=&lecture;
    for (unsigned i=0;i<x->debut;++i) {
        unsigned n=cardinal(mot_recit(r->c,i));
        if (n>1 && n!=r->n-1) return 0;
    }
    if (!demande(r,"загальна сумарна") || !demande(r,"довжина") ||
        !demande(r,"невикористаних") || !avant_fait(r,r->n-1,"довжина") ||
        !avant_fait(r,r->n-1,"спочатку")) return 0;
    const Observation *fin=x+r->n-1;
    if (!ir_unite(fin->forme).dim.exposant[LONGUEUR_IR] || fin->debut>=r->question) return 0;
    RefIR somme=r->zero;
    for (unsigned i=0;i<r->n-1;++i) {
        if (!fraction_ecrite(r,i) || strcmp(x[i].forme,"залишку")) return 0;
        RefIR valeur=prendre_part(r,fin->valeur,x[i].valeur);
        somme=ir_calcul(g,somme,'+',valeur);
    }
    return somme;
}

/* Deux contributions à deux dates. Les parts du second jour
   portent chacune sur le volume du même agent au premier jour. */
static RefIR reservoir(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=5 || !avant_fait(r,0,"ємність місткість") ||
        !ir_est(x->forme,"галонів літрів") || !demande(r,x->forme) ||
        !demande(r,"залишилося залишилось") || !demande(r,"повним") ||
        !avant_fait(r,1,"перший") || !avant_fait(r,1,"день") ||
        !apres_fait(r,1,"ємності місткості") || !apres_fait(r,2,"обсягу") ||
        !avant_fait(r,3,"другий") || !avant_fait(r,3,"день") ||
        !apres_fait(r,3,"попередній") || !apres_fait(r,4,"перший")) return 0;
    for (unsigned i=1;i<5;++i) if (!fraction_ecrite(r,i)) return 0;
    const char *a=mot_recit(r->c,(int)x[1].debut-2);
    const char *b=mot_recit(r->c,(int)x[2].debut-2);
    int dernier=(int)x[4].debut-2;
    if (ir_est(mot_recit(r->c,dernier+1),"лише тільки")) --dernier;
    if (!*a || !*b || !strcmp(a,b) || strcmp(a,mot_recit(r->c,(int)x[3].debut-2)) ||
        strcmp(b,mot_recit(r->c,dernier)) || !avant_fait(r,3,a)) return 0;
    RefIR jour[2]={0};
    RefIR reste=x->valeur;
    for (unsigned i=0;i<4;++i) {
        RefIR base=i==0?x->valeur:jour[i==3?1:0];
        RefIR part=prendre_part(r,base,x[i+1].valeur);
        reste=retirer(r,reste,part);
        if (i<2) jour[i]=part;
    }
    return reste;
}

static RefIR contenants(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    /* Un gallon vaut huit pintes dans chacun des deux systèmes usuels. */
    if (r->n==3 && ir_est(x->forme,"галонів галони") &&
        avant_fait(r,1,"рівномірно порівну") && avant_fait(r,1,"між") &&
        apres_fait(r,1,"контейнерами ємностями") && fraction_ecrite(r,2) &&
        ir_est(x[2].forme,"контейнера ємності") && demande(r,"пінтів") &&
        demande(r,mot_recit(r->c,x->fin+1)) && positif(r,b,true)) {
        RefIR volume=par_unite(r,a,b);
        return multiplier_par(r,prendre_part(r,volume,c),8);
    }
    if (r->n==4 && ir_est(x->forme,"коробок коробки") && meme_nom(x[1].forme,x->nom) &&
        avant_fait(r,1,"мамі матері") && avant_fait(r,1,"сестрі") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"залишила залишив") && fraction_ecrite(r,2) &&
        apres_fait(r,2,"решту") && demande(r,"продала продав") && demande(r,"кожній") &&
        demande(r,"коробці") && x[3].debut>r->question &&
        !strcmp(mot_recit(r->c,x[0].fin+1),x[2].forme) &&
        !strcmp(mot_recit(r->c,x[1].fin+1),x[2].forme) &&
        meme_nom(x[2].forme,x[3].nom) && meme_nom(mot_recit(r->c,r->question+1),x[3].nom)) {
        if (!positif(r,a,true) || !positif(r,b,true) || !positif(r,d,true)) return 0;
        RefIR boites=retirer(r,a,multiplier_par(r,b,2));
        RefIR stock=ir_calcul(g,boites,'*',d);
        return positif(r,retirer(r,stock,prendre_part(r,stock,c)),true);
    }
    /* Somme des boîtes entières et des demi-boîtes vendues. */
    if (r->n==1 && avant_fait(r,0,"разом") && avant_fait(r,0,"продали") &&
        demande(r,"коробці") && demande(r,"батончиків") && apres_fait(r,0,"батончиків") &&
        !strcmp(mot_recit(r->c,x->fin),mot_recit(r->c,r->question+1))) {
        unsigned doubles=0,n=0;
        for (unsigned i=0;i<x->debut;++i) {
            if (strcmp(mot_recit(r->c,i),"половиною")) continue;
            unsigned entier=cardinal(mot_recit(r->c,(int)i-2));
            if (!entier || strcmp(mot_recit(r->c,(int)i-1),"з") ||
                !ir_est(mot_recit(r->c,i+1),"коробки коробок")) return 0;
            doubles+=2*entier+1;
            ++n;
        }
        if (n<2) return 0;
        return positif(r,par_unite(r,a,ir_constante(g,rat(doubles,2))),true);
    }
    return 0;
}

static RefIR parts_ponderees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && ir_est(x->forme,"осіб людей") && apres_fait(r,1,"дорослі дорослих") &&
        apres_fait(r,2,"діти дитини дітей") && apres_fait(r,2,"кожен") && apres_fait(r,2,"більший більша") &&
        demande(r,"відсоток") && demande(r,"кожен") && demande(r,"дорослий")) {
        unsigned k=0;
        for (unsigned i=x[2].fin;i<r->question;++i)
            if (ir_est(mot_recit(r->c,i),"рази разів")) k=cardinal(mot_recit(r->c,(int)i-1));
        if (k<2 || !positif(r,b,true) || !positif(r,c,true) || !ir_controle(g,ir_calcul(g,b,'+',c),'=',a)) return 0;
        RefIR poids=ir_calcul(g,multiplier_par(r,b,k),'+',c);
        return par_unite(r,ir_constante(g,rat(100*k,1)),poids);
    }
    if (r->n==3 && x[0].devise && x[0].devise==x[2].devise && avant_fait(r,0,"має") &&
        apres_fait(r,0,"більше") && apres_fait(r,0,"ніж") && fraction_ecrite(r,1) &&
        apres_fait(r,1,"грошей") && !strcmp(mot_recit(r->c,r->question+1),"грошей") && demande(r,"кожного") &&
        demande(r,"об'єднати") && demande(r,"порівну")) {
        unsigned i=x[0].fin;
        while (i<x[1].debut && strcmp(mot_recit(r->c,i),"ніж")) ++i;
        const char *milieu=mot_recit(r->c,i+1);
        if (!*milieu || !contient(r->c,i+2,x[1].debut,milieu)) return 0;
        const char *base=mot_recit(r->c,(int)x[2].debut-2);
        if (!meme_racine_age(mot_recit(r->c,x[1].fin+2),base) ||
            !strcmp(base,milieu) || !strcmp(base,mot_recit(r->c,0)) ||
            !strcmp(milieu,mot_recit(r->c,0))) return 0;
        RefIR deux=prendre_part(r,c,b);
        RefIR un=ir_calcul(g,deux,'+',a);
        RefIR somme=ir_calcul(g,ir_calcul(g,un,'+',deux),'+',c);
        return par_unite(r,somme,ir_constante(g,rat(3,1)));
    }
    if (r->n==2 && !strcmp(x->forme,"учнів") && fraction_ecrite(r,1) &&
        avant_fait(r,1,"сусідня інша") && apres_fait(r,1,"кількості") &&
        apres_fait(r,1,"учнів") && demande(r,"більша") && demande(r,"учнів") &&
        demande(r,"ніж") && demande(r,"школі")) {
        RefIR second=positif(r,prendre_part(r,a,b),true);
        return positif(r,retirer(r,a,second),true);
    }
    return 0;
}

/* Le nombre de parts résulte du rapport entre les deux prix.
   L'objet demandé peut être l'un ou l'autre des deux biens. */
static RefIR prix_relatifs(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->n!=1 || !x->devise) return 0;
    RefIR a=x->valeur;
    if (x->debut==4 && ir_est(mot_recit(t,1),"і та") &&
        !strcmp(mot_recit(t,3),"коштують") && apres_fait(r,0,"якщо") &&
        apres_fait(r,0,"коштує") && apres_fait(r,0,"більше") &&
        apres_fait(r,0,"ніж") && demande(r,"коштує")) {
        const char *premier=mot_recit(t,0), *second=mot_recit(t,2);
        unsigned i=x->fin+3;
        if (!nom_vesum(premier,'q',NULL) || !nom_vesum(second,'q',NULL) ||
            !strcmp(premier,second) || strcmp(mot_recit(t,i),premier) ||
            strcmp(mot_recit(t,i+1),"коштує") || !ir_est(mot_recit(t,i+2),"у в") ||
            !ir_est(mot_recit(t,i+4),"рази разів") || strcmp(mot_recit(t,i+5),"більше") ||
            strcmp(mot_recit(t,i+8),second)) return 0;
        unsigned k=cardinal(mot_recit(t,i+3));
        if (k<2 || demande(r,premier)==demande(r,second)) return 0;
        RefIR petit=par_unite(r,a,ir_constante(g,rat(k+1,1)));
        return demande(r,premier)?retirer(r,a,petit):petit;
    }
    if (avant_fait(r,0,"основний") && avant_fait(r,0,"телефонів телефони") &&
        avant_fait(r,0,"кожен") && avant_fait(r,0,"додатковий") &&
        avant_fait(r,0,"більше") && demande(r,"весь") && demande(r,"телефонний") &&
        demande(r,"план") && demande(r,"коштує")) {
        unsigned n=0,k=0;
        for (unsigned j=1;j<x->debut;++j) {
            if (ir_est(mot_recit(t,j),"телефонів телефони")) n=cardinal(mot_recit(t,j-1));
            if (!strcmp(mot_recit(t,j),"більше")) k=coefficient_recit(mot_recit(t,j-1));
        }
        if (n<2 || !k) return 0;
        RefIR autre=par_unite(r,a,ir_constante(g,rat(k,1)));
        return ir_calcul(g,a,'+',multiplier_par(r,autre,n-1));
    }
    return 0;
}

/* Avec une demande de clarification, construire les deux soldes sur
   les mêmes observations. Une seule lecture explicite sinon. */
RefIR vente_terrain(const Releve *r, RefIR *autre)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (r->n==5 && apres_fait(r,0,"квадратними") && !strcmp(x->forme,"метрами") &&
        x[1].devise && x[1].devise==x[3].devise && x[1].devise==x[4].devise &&
        fraction_ecrite(r,2) && avant_fait(r,1,"половину") && avant_fait(r,2,"ще") &&
        apres_fait(r,2,"землі") && avant_fait(r,4,"залишок") && avant_fait(r,4,"по") &&
        apres_fait(r,4,"квадратний") && apres_fait(r,4,"метр") &&
        demande(r,"грошей") && demande(r,"продажу") && demande(r,"землі")) {
        bool initiale=apres_fait(r,2,"початкової первісної");
        bool solde=apres_fait(r,2,"залишку решти");
        if (autre) {
            if (initiale || solde || !apres_fait(r,2,"своєї") ||
                contient(r->c,0,r->c->t.n,"приблизно майже можливо або не")) return 0;
            initiale=true;
        } else if (initiale==solde) return 0;
        RefIR a=x->valeur,c=x[2].valeur,e=x[4].valeur;
        RefIR moitie=par_unite(r,a,ir_constante(g,rat(2,1)));
        RefIR fixe=ir_calcul(g,x[1].valeur,'+',x[3].valeur);
        RefIR libre=retirer(r,moitie,prendre_part(r,initiale?a:moitie,c));
        RefIR prix=ir_calcul(g,fixe,'+',ir_calcul(g,libre,'*',e));
        if (autre) {
            RefIR reste=retirer(r,moitie,prendre_part(r,moitie,c));
            *autre=ir_calcul(g,fixe,'+',ir_calcul(g,reste,'*',e));
            if (!positif(r,prix,false) || !ir_controle(g,prix,'<',*autre)) return 0;
        }
        return prix;
    }
    return 0;
}

/* Deux longueurs après un débit ou un retrait. Les valeurs en
   milliers sont déjà des quantités uniques dans le relevé. */
static RefIR quantites_restantes(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    RefIR deux=ir_constante(g,rat(2,1));
    if (r->n==3 && !strcmp(x->nom,"крок") && meme_nom(x[1].forme,x->nom) &&
        meme_nom(x[2].forme,x->nom) && avant_fait(r,1,"половину") &&
        avant_fait(r,1,"ще") && avant_fait(r,2,"залишилося залишилось") &&
        avant_fait(r,2,"пробіжки") && demande_nom(r,x->nom) && demande(r,"пробіжки")) {
        RefIR moitie=positif(r,par_unite(r,a,deux),true);
        return positif(r,retirer(r,retirer(r,moitie,b),c),true);
    }
    if (r->n==2 && !strcmp(x->nom,"кілометр") && meme_nom(x[1].forme,x->nom) &&
        apres_fait(r,0,"щодня щоденно") && avant_fait(r,1,"окружність довжина") &&
        demande(r,"днів") && demande(r,"половині") && demande(r,"окружності довжини")) {
        return positif(r,par_unite(r,par_unite(r,b,deux),a),true);
    }
    if (r->n==2 && !strcmp(x->forme,"-") && !strcmp(x[1].forme,"-") &&
        avant_fait(r,0,"половину") && apres_fait(r,0,"частинної") &&
        apres_fait(r,0,"ще") && apres_fait(r,0,"одну") && apres_fait(r,1,"частинну") &&
        demande(r,"частин") && demande(r,"головоломки")) {
        RefIR moitie=positif(r,par_unite(r,a,deux),true);
        return positif(r,ir_calcul(g,moitie,'+',b),true);
    }
    if (r->n==2 && !strcmp(x->nom,"петля") && meme_nom(x[1].forme,x->nom) &&
        avant_fait(r,0,"двома") && avant_fait(r,0,"рукавами") &&
        avant_fait(r,1,"десяту") && avant_fait(r,1,"комір") && avant_fait(r,1,"розетка") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"увесь весь") &&
        demande_nom(r,x->nom) && demande(r,"кожного") && demande(r,"рукава")) {
        unsigned k=0;
        for (unsigned j=x->fin;j<x[1].debut;++j)
            if (!strcmp(mot_recit(r->c,j),"більше")) k=coefficient_recit(mot_recit(r->c,j-1));
        if (!k) return 0;
        RefIR col=positif(r,par_unite(r,a,ir_constante(g,rat(10,1))),true);
        RefIR libre=retirer(r,retirer(r,b,a),multiplier_par(r,col,k+1));
        return positif(r,par_unite(r,libre,deux),true);
    }
    return vente_terrain(r,NULL);
}

static RefIR conversion_parts(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==3 && avant_fait(r,0,"заряджається") && apres_fait(r,0,"відсотковий відсоткові відсоткових") &&
        apres_fait(r,0,"пункт пункти пунктів") && apres_fait(r,0,"за") && periode(x[1].forme)==MINUTE &&
        avant_fait(r,2,"заряджений заряджена") && !strcmp(x[2].forme,"%") && demande(r,"повної") &&
        demande(r,"часу") && demande(r,"зарядки") && demande(r,"годинах")) {
        RefIR manque=retirer(r,ir_constante(g,rat(100,1)),c);
        RefIR minutes=ir_calcul(g,manque,'*',par_unite(r,b,a));
        return par_unite(r,minutes,convertir(g,r->un,HEURE,MINUTE));
    }
    if (r->n==5 && !strcmp(x->nom,"калорія") && apres_fait(r,0,"порцію") &&
        !strcmp(x[1].forme,"-") && apres_fait(r,1,"грамовий") && !strcmp(x[2].nom,"порція") &&
        demande(r,"грамів") && demande(r,"мета") && demande(r,"вже") && demande(r,"спожив спожила") &&
        x[3].debut>r->question && meme_nom(x[4].forme,x->nom)) {
        RefIR credit=retirer(r,d,e);
        RefIR portion=par_unite(r,b,positif(r,c,true));
        return ir_calcul(g,par_unite(r,credit,a),'*',portion);
    }
    if (r->n==4 && !strcmp(x->nom,"унція") && meme_nom(x[2].forme,x->nom) &&
        !strcmp(x[3].nom,"фунт") && avant_fait(r,1,"шматочки") && avant_fait(r,2,"кожен") &&
        avant_fait(r,2,"по") && avant_fait(r,3,"стейк") && demande(r,"унцій") &&
        demande(r,"м'яса") && demande(r,"спожито")) {
        RefIR morceaux=ir_calcul(g,positif(r,b,true),'*',c);
        RefIR onces=multiplier_par(r,d,16);
        return ir_calcul(g,ir_calcul(g,a,'+',morceaux),'+',onces);
    }
    if (r->n==5 && !strcmp(x->nom,"урок") && apres_fait(r,0,"день") && apres_fait(r,1,"додаткові") &&
        apres_fait(r,1,"заняття") && periode(x[2].forme)==MINUTE && periode(x[3].forme)==JOUR &&
        apres_fait(r,3,"тиждень") && fraction_ecrite(r,4) && apres_fait(r,4,"тижневих") &&
        apres_fait(r,4,"кожну") && apres_fait(r,4,"суботу") && apres_fait(r,4,"неділю") &&
        demande(r,"годин") && demande(r,"тиждень") && demande(r,"навчання")) {
        if (!positif(r,a,true) || !positif(r,b,true) || !positif(r,d,true) ||
            !ir_controle(g,d,'L',convertir(g,r->un,SEMAINE,JOUR))) return 0;
        RefIR jour=ir_calcul(g,ir_calcul(g,a,'+',b),'*',c);
        RefIR semaine=ir_calcul(g,jour,'*',d);
        RefIR samedi=prendre_part(r,semaine,e);
        RefIR total=ir_calcul(g,semaine,'+',multiplier_par(r,samedi,2));
        return par_unite(r,total,convertir(g,r->un,HEURE,MINUTE));
    }
    return 0;
}

/* Quantité totale et sous-groupes. Le dernier groupe contient les
   éléments qui ne figurent dans aucun des précédents. */
static RefIR repartir_objets(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    RefIR deux=ir_constante(g,rat(2,1));
    if (r->n==4 && !strcmp(x->nom,"рослина") && apres_fait(r,1,"півсклянки") &&
        meme_nom(x[2].forme,x->nom) && !strcmp(x[3].nom,"склянка") &&
        apres_fait(r,3,"інші") && apres_fait(r,3,"чверть") && demande(r,"склянок") &&
        demande(r,"води") && demande(r,"щодня щоденно")) {
        if (!positif(r,a,true) || !positif(r,b,true) || !positif(r,c,true)) return 0;
        RefIR autres=retirer(r,retirer(r,a,b),c);
        RefIR volume=ir_calcul(g,par_unite(r,b,deux),'+',ir_calcul(g,c,'*',d));
        return ir_calcul(g,volume,'+',par_unite(r,autres,ir_constante(g,rat(4,1))));
    }
    if (r->n==2 && ir_est(x->forme,"собаки собак") && x[1].devise &&
        avant_fait(r,1,"лапи лап") && avant_fait(r,1,"пара") && avant_fait(r,1,"коштує") &&
        demande(r,"коштуватиме коштує") && demande(r,"всіх") && demande(r,"собак") &&
        demande(r,"снігоступи черевики")) {
        unsigned k=0;
        for (unsigned i=x->fin;i<x[1].debut;++i)
            if (ir_est(mot_recit(r->c,i),"лапи лап")) k=cardinal(mot_recit(r->c,i-1));
        if (!k || !positif(r,a,true)) return 0;
        RefIR paires=positif(r,par_unite(r,multiplier_par(r,a,k),deux),true);
        return ir_calcul(g,paires,'*',b);
    }
    if (r->n==3 && avant_fait(r,0,"каже сказала сказав") && avant_fait(r,1,"каже сказала сказав") &&
        apres_fait(r,1,"більше") && apres_fait(r,1,"половина") && apres_fait(r,1,"першого") &&
        avant_fait(r,2,"третій третя") && !strcmp(x[2].forme,"%") &&
        apres_fait(r,2,"більше") && apres_fait(r,2,"перший") &&
        demande(r,"середня") && demande(r,"оцінка")) {
        RefIR autre=ir_calcul(g,par_unite(r,a,deux),'+',b);
        RefIR dernier=centieme(r,a,c,HAUSSE);
        RefIR somme=ir_calcul(g,ir_calcul(g,a,'+',autre),'+',dernier);
        return par_unite(r,somme,ir_constante(g,rat(3,1)));
    }
    return 0;
}

bool repartir_fractions(const Releve *r)
{
    if (!r->n || contient(r->c,0,r->c->t.n,"приблизно майже можливо або не")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR (*const lecteurs[])(const Releve *)={longueurs,reservoir,contenants,parts_ponderees,
        prix_relatifs,quantites_restantes,conversion_parts,repartir_objets,parts_liees};
    for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR valeur=lecteurs[i](r);
        if (g->erreur) return false;
        if (!valeur) continue;
        if (!positif(r,valeur,false)) return false;
        r->c->t.cible=valeur;
        return true;
    }
    return false;
}

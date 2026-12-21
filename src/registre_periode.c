/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "scene.h"
#include "noms.h"
#include <string.h>

/* Deux échelles séparées. La longueur d'un mois civil ne se déduit
   pas du mot « mois ». Un mois nommé peut lever cette incertitude. */
Periode periode(const char *s)
{
    if (ir_est(s,"секунда секунду секунд секунди щосекунди")) return SECONDE;
    if (ir_est(s,"хвилина хвилину хвилин хвилини щохвилини")) return MINUTE;
    if (ir_est(s,"година годину годин години щогодини")) return HEURE;
    if (ir_est(s,"день дня дні днів добу щодня щоденно щоночі")) return JOUR;
    if (ir_est(s,"тиждень тижня тижні тижнів щотижня щотижневу тижневе")) return SEMAINE;
    if (ir_est(s,"місяць місяця місяці місяців щомісяця щомісячну")) return MOIS;
    if (ir_est(s,"рік року роки років щороку щорічно")) return AN;
    return INCONNUE;
}

static RefIR entier(RegistreIR *g, unsigned n)
{
    return ir_constante(g,rat(n,1));
}

RefIR convertir(RegistreIR *g, RefIR duree, Periode de, Periode vers)
{
    static const unsigned rapport[]={0,0,60,60,24,7,0,12};
    if (!de || !vers || de<vers || (de>=MOIS && vers<MOIS)) return 0;
    for (unsigned i=de;i>(unsigned)vers;--i)
        duree=ir_calcul(g,duree,'*',entier(g,rapport[i]));
    return duree;
}

/* Le génitif apparaît notamment après « протягом ». Le nombre
   reste lié au nom qui suit, indépendamment de sa place dans le récit. */
unsigned cardinal(const char *s)
{
    static const char *const formes[]={
        "один одну одного однієї перший першого","два дві двох двома двом","три трьох трьома трьом","чотири чотирьох чотирма чотирьом",
        "п'ять п'яти","шість шести","сім семи","вісім восьми","дев'ять дев'яти","десять десяти"
    };
    for (unsigned i=0;i<sizeof formes/sizeof *formes;++i)
        if (ir_est(s,formes[i])) return i+1;
    return 0;
}

RefIR horizon(const Releve *r, unsigned debut, unsigned fin, Periode vers)
{
    const Composition *c=r->c;
    RegistreIR *g=&r->c->t.graphe;
    RefIR resultat=0;
    for (unsigned i=debut;i<fin;++i) {
        const char *s=mot_recit(c,i);
        Periode de=periode(s);
        if (!de || i==debut) continue;
        unsigned n=cardinal(mot_recit(c,(int)i-1));
        if (!n && !ir_est(mot_recit(c,(int)i-1),"за протягом через впродовж на після")) continue;
        if (resultat || !strcmp(s,"дня")) return 0;
        g->ancre=c->t.mots[i].ancre;
        resultat=convertir(g,entier(g,n?n:1),de,vers);
        if (!resultat) return 0;
    }
    return resultat;
}

static Periode cadence(const Releve *r, unsigned debut, unsigned fin)
{
    Periode p=INCONNUE;
    for (unsigned i=debut;i<fin;++i) {
        const char *mot=mot_recit(r->c,i);
        Periode k=periode(mot);
        if (!k || (!ir_est(mot,"щодня щоденно щоночі щотижня щотижневу щомісяця щомісячну щороку") &&
            !ir_est(mot_recit(r->c,(int)i-1),"на кожну кожного кожен за"))) continue;
        if (p && p!=k) return INCONNUE;
        p=k;
    }
    return p;
}

static bool publier(const Releve *r, RefIR valeur)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',valeur)) return false;
    r->c->t.cible=valeur;
    return true;
}

/* État final = état initial + variation par période * nombre de périodes.
   Les deux sens utilisent le même contrôle de restitution. */
static bool evolution(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n, duree=n, taux=n, stock=n;
    bool remonter=demande(r,"спочатку початкова початковий початкову");
    if (n<3 || n>4 || (!remonter && !demande(r,"залишиться залишилося залишилось буде"))) return false;
    for (unsigned i=0;i<n;++i) {
        if (periode(x[i].forme)) {
            if (duree==n) duree=i;
            else if (periode(x[duree].forme)!=periode(x[i].forme) ||
                     !avant_fait(r,i,"наприкінці через") ||
                     !ir_controle(g,x[duree].valeur,'=',x[i].valeur)) return false;
        } else if (stock==n) stock=i;
        else if (taux==n) taux=i;
        else return false;
    }
    if (stock==n || taux==n || duree==n) return false;
    if (remonter) { unsigned i=taux; taux=stock; stock=i; }
    if (x[stock].devise!=x[taux].devise) return false;
    if (x[stock].devise) {
        if (!demande(r,"грошей") && !demande_nom(r,x[stock].nom)) return false;
    } else if (!meme_nom(x[taux].forme,x[stock].nom) ||
              (!demande_nom(r,x[stock].nom) && !(demande(r,"вага") &&
                ir_est(x[stock].nom,"фунт кілограм грам")))) return false;
    bool retrait=avant_fait(r,taux,"втратив втратила втрачала втрачав знімає витрачає витрачав витрачала");
    bool ajout=avant_fait(r,taux,"отримує одержує додає поповнює відкладає заощаджує набирав набрала");
    if (retrait==ajout) return false;
    Periode p=cadence(r,taux?x[taux-1].fin:0,taux+1<n?x[taux+1].debut:r->question);
    RefIR fois=convertir(g,x[duree].valeur,periode(x[duree].forme),p);
    if (!fois) return false;
    RefIR variation=ir_calcul(g,x[taux].valeur,'*',fois);
    char op=retrait!=remonter?'-':'+';
    RefIR solde=ir_calcul(g,x[stock].valeur,op,variation);
    RefIR autre=ir_calcul(g,solde,op=='-'?'+':'-',variation);
    return ir_controle(g,autre,'=',x[stock].valeur) && publier(r,solde);
}

/* Cumul de besoins par période. Une durée répétée doit être identique
   à la durée de commande. Chaque quantité doit viser le même article. */
static bool commande(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    if (n<4 || !avant_fait(r,0,"кожні") || !demande(r,"замовити придбати купити") ||
        !demande_nom(r,x[1].nom) || !periode(x[0].forme) ||
        periode(x[0].forme)!=periode(x[n-1].forme)) return false;
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,x[0].valeur,'=',x[n-1].valeur)) return false;
    RefIR somme=r->zero;
    for (unsigned i=1;i<n-1;++i) {
        if (!meme_nom(x[i].forme,x[1].nom) || !avant_fait(r,i,"потрібно треба")) return false;
        somme=ir_calcul(g,somme,'+',x[i].valeur);
    }
    Periode p=cadence(r,x[n-2].fin,r->question);
    RefIR duree=convertir(g,x[0].valeur,periode(x[0].forme),p);
    return duree && publier(r,ir_calcul(g,somme,'*',duree));
}

static bool semaine_type(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=3 || !avant_fait(r,0,"будніх робочих") || !avant_fait(r,1,"вихідних") ||
        !meme_nom(x[1].forme,x[0].nom) || !demande_nom(r,x[0].nom) ||
        !apres_fait(r,0,"щодня") || !apres_fait(r,1,"щодня") || x[2].debut<=r->question) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR semaines=x[2].valeur;
    if (!strcmp(x[2].forme,"-") && ir_est(mot_recit(r->c,x[2].fin+1),"тижневих тижневі") &&
        periode(mot_recit(r->c,x[2].fin+2))==MOIS) {
        unsigned mois=cardinal(mot_recit(r->c,x[2].debut-1));
        if (!mois) return false;
        semaines=ir_calcul(g,semaines,'*',entier(g,mois));
    } else if (periode(x[2].forme)!=SEMAINE) return false;
    RefIR semaine=ir_calcul(g,x[0].valeur,'*',entier(g,5));
    RefIR fin=ir_calcul(g,x[1].valeur,'*',entier(g,2));
    return publier(r,ir_calcul(g,ir_calcul(g,semaine,'+',fin),'*',semaines));
}

/* Une série de tarifs successifs partage la durée du contrat.
   Le dernier tarif couvre exactement le temps qui reste. */
static bool tarifs_successifs(const Releve *r)
{
    const Observation *x=r->faits;
    unsigned n=r->n;
    if (n<4 || n%2 || !demande(r,"коштуватиме заплатить коштує") ||
        !avant_fait(r,0,"перші перших") || !x[1].devise || !periode(x[0].forme)) return false;
    RegistreIR *g=&r->c->t.graphe;
    Periode p=periode(x[0].forme);
    RefIR total=convertir(g,x[n-1].valeur,periode(x[n-1].forme),p);
    if (!total || x[n-1].debut<r->question) return false;
    RefIR reste=total, cout=r->zero;
    for (unsigned j=0;j<n-1;j+=2) {
        unsigned tarif=j?j:1;
        if (x[tarif].devise!=x[1].devise || cadence(r,x[tarif].fin,
            tarif+1<n-1?x[tarif+1].debut:r->question)!=p) return false;
        RefIR duree=reste;
        if (j<n-2) {
            unsigned k=j?j+1:0;
            if (periode(x[k].forme)!=p || (j && !avant_fait(r,k,"після протягом"))) return false;
            duree=x[k].valeur;
            reste=ir_calcul(g,reste,'-',duree);
            if (!ir_controle(g,r->zero,'L',reste)) return false;
        }
        cout=ir_calcul(g,cout,'+',ir_calcul(g,duree,'*',x[tarif].valeur));
    }
    return publier(r,cout);
}

/* Un rapport de poids ou de temps est appliqué à une durée explicite.
   Les deux produits croisés doivent être égaux. */
static bool rendement(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR source, part, nombre, duree, supplement=r->zero;
    if (r->n==3 && avant_fait(r,1,"містить містять") && avant_fait(r,2,"щодня щоденно") &&
        meme_nom(x[1].forme,x[0].nom) && meme_nom(x[2].forme,x[0].nom) &&
        demande_nom(r,x[1].nom) && demande(r,mot_recit(r->c,x[1].fin+1))) {
        source=x[0].valeur;
        part=x[1].valeur;
        nombre=x[2].valeur;
        duree=horizon(r,r->question,r->c->t.n,JOUR);
    } else if (r->n==4 && avant_fait(r,0,"першого") && periode(x[0].forme)==MINUTE &&
               avant_fait(r,1,"другому") && apres_fait(r,0,"щоночі щодня") &&
               meme_nom(x[2].forme,x[1].nom) && periode(x[3].forme)==MINUTE &&
               demande_nom(r,x[1].nom) && demande(r,"два двох") && demande(r,"тижні тижнів")) {
        source=x[3].valeur;
        part=x[2].valeur;
        nombre=x[0].valeur;
        duree=convertir(g,r->un,SEMAINE,JOUR);
        supplement=x[1].valeur;
    } else return false;
    if (!duree) return false;
    RefIR quantite=ir_calcul(g,nombre,'*',duree);
    RefIR produit=ir_calcul(g,quantite,'*',part);
    RefIR resultat=ir_calcul(g,produit,'/',source);
    return ir_controle(g,ir_calcul(g,resultat,'*',source),'=',produit) &&
           publier(r,ir_calcul(g,resultat,'+',supplement));
}

static bool repetitions(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *c=r->c;
    if (r->n==1 && avant_fait(r,0,"щодня щоденно") &&
        avant_fait(r,0,"швидше") && demande(r,"обох") && demande(r,"тижня тижневе") &&
        demande(r,"всі усі") && demande(r,"дні")) {
        unsigned facteur=0;
        /* La cadence citée doit être celle de la personne la plus lente. */
        const char *personne=NULL;
        for (unsigned j=1;j<x[0].debut;++j)
            if (ir_est(mot_recit(c,j),"ніж") && j+1<x[0].debut)
                for (unsigned k=j+1;k<x[0].debut && strcmp(mot_recit(c,k),".");++k)
                    if (c->t.mots[k].majuscule) personne=mot_recit(c,k);
        if (!personne || x[0].debut<2 || strcmp(personne,mot_recit(c,x[0].debut-2))) return false;
        for (unsigned j=0;j<x[0].debut;++j)
            if (!strcmp(mot_recit(c,j),"швидше")) facteur=coefficient_recit(mot_recit(c,(int)j-1));
        if (!facteur) return false;
        RefIR autre=ir_calcul(g,x[0].valeur,'*',entier(g,facteur));
        RefIR somme=ir_calcul(g,x[0].valeur,'+',autre);
        return publier(r,convertir(g,somme,SEMAINE,JOUR));
    }
    if (r->n==1 && apres_fait(r,0,"зграя стадо група") && demande(r,"день") &&
        cadence(r,x[0].fin,r->question)==SEMAINE && demande_nom(r,x[0].nom)) {
        unsigned groupe=0;
        for (unsigned j=x[0].fin;j<r->question;++j)
            if (!strcmp(mot_recit(c,j),"з")) groupe=cardinal(mot_recit(c,j+1));
        if (!groupe) return false;
        RefIR semaine=ir_calcul(g,x[0].valeur,'*',entier(g,groupe));
        return publier(r,ir_calcul(g,semaine,'/',convertir(g,r->un,SEMAINE,JOUR)));
    }
    if (r->n==2 && periode(x[0].forme)==AN && avant_fait(r,1,"щомісяця") &&
        avant_fait(r,1,"одну один одне") && demande(r,"річчя") && demande(r,"до") &&
        !strcmp(x[1].forme,"-")) {
        for (unsigned j=x[0].fin;j<r->question;++j) {
            if (!ir_est(mot_recit(c,j),"одну один одне")) continue;
            const char *nom=mot_recit(c,j+1);
            char unite[64];
            if (!nom_vesum(nom,'s',unite) || !demande_nom(r,unite)) return false;
            RefIR annees=ir_calcul(g,x[1].valeur,'-',x[0].valeur);
            return publier(r,convertir(g,annees,AN,MOIS));
        }
    }
    if (r->n==2 && avant_fait(r,0,"кожну кожної") && avant_fait(r,0,"секунду секунди") &&
        demande(r,"швидкістю") && periode(x[1].forme)==HEURE && x[0].debut>r->question) {
        char unite[64];
        if (!nom_vesum(mot_recit(c,r->question+1),'m',unite)) return false;
        bool produit=false;
        for (unsigned j=0;j<r->question;++j)
            if (meme_nom(mot_recit(c,j),unite)) produit=true;
        if (!produit) return false;
        RefIR temps=convertir(g,x[1].valeur,HEURE,SECONDE);
        return publier(r,ir_calcul(g,x[0].valeur,'*',temps));
    }
    char metier[64];
    if (r->n==3 && demande(r,"кожен кожна") && demande(r,"годин") &&
        periode(x[2].forme)==SEMAINE && periode(x[1].forme)==JOUR &&
        avant_fait(r,2,"кожного щодня") && !strcmp(x[0].forme,"-") &&
        nom_vesum(mot_recit(c,x[0].fin+2),'m',metier) && demande_nom(r,metier) &&
        ir_controle(g,x[1].valeur,'L',r->un)) {
        RefIR heures=convertir(g,x[2].valeur,SEMAINE,HEURE);
        return publier(r,ir_calcul(g,heures,'*',x[1].valeur));
    }
    return false;
}

/* Bilan de deux flux. Leur unité est commune, mais chaque période
   doit être convertie séparément avant l'addition. */
static bool cumul(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n;
    if (n==4 && periode(x[0].forme)==MINUTE && periode(x[1].forme)==JOUR &&
        periode(x[2].forme)==HEURE && periode(x[3].forme)==SEMAINE &&
        avant_fait(r,0,"кожного щодня") && avant_fait(r,1,"знову вдруге двічі") &&
        avant_fait(r,2,"тиждень") && demande(r,"часу годин")) {
        RefIR jours=convertir(g,r->un,SEMAINE,JOUR);
        if (!ir_controle(g,x[1].valeur,'L',jours)) return false;
        RefIR minutes=ir_calcul(g,ir_calcul(g,x[0].valeur,'*',entier(g,2)),'*',jours);
        RefIR heures=ir_calcul(g,minutes,'/',convertir(g,r->un,HEURE,MINUTE));
        RefIR reste=ir_calcul(g,x[1].valeur,'*',x[2].valeur);
        return publier(r,ir_calcul(g,ir_calcul(g,heures,'+',reste),'*',x[3].valeur));
    }
    if (n>=4 && periode(x[n-1].forme)==AN && avant_fait(r,n-2,"щорічно щороку") && avant_fait(r,n-2,"отримує одержує") &&
        demande_nom(r,x[1].nom) && meme_nom(x[0].forme,x[1].nom)) {
        if (!ir_controle(g,entier(g,n-3),'=',x[n-1].valeur)) return false;
        RefIR total=x[0].valeur;
        for (unsigned i=1;i<n-2;++i) {
            if (!meme_nom(x[i].forme,x[1].nom) || !apres_fait(r,i,"місяць щомісяця") ||
                !(apres_fait(r,i,"року році") || avant_fait(r,i,"року році"))) return false;
            total=ir_calcul(g,total,'+',convertir(g,x[i].valeur,AN,MOIS));
        }
        if (!meme_nom(x[n-2].forme,x[1].nom)) return false;
        RefIR cadeaux=ir_calcul(g,x[n-2].valeur,'*',x[n-1].valeur);
        return publier(r,ir_calcul(g,total,'+',cadeaux));
    }
    if (n<4 || n%2 || !avant_fait(r,0,"починаючи спочатку") ||
        !demande(r,"загальна усього загалом") || !demande(r,"після через")) return false;
    char classe[64];
    if (!nom_vesum(mot_recit(r->c,r->question+3),'m',classe)) return false;
    RefIR jours=horizon(r,x[n-1].fin+2,r->question,JOUR);
    RefIR confirmation=horizon(r,r->question,r->c->t.n,JOUR);
    if (!jours || !confirmation || !ir_controle(g,jours,'=',confirmation)) return false;
    RefIR total=r->zero;
    for (unsigned i=0;i<n/2;++i) {
        const Observation *livraison=&x[n/2+i];
        if (!meme_classe(x[i].nom,classe) || !meme_nom(livraison->forme,x[i].nom) ||
            !apres_fait(r,n/2+i,"день щодня") || !avant_fait(r,n/2+i,"приносить привозить доставляє"))
            return false;
        RefIR ajout=ir_calcul(g,livraison->valeur,'*',jours);
        RefIR solde=ir_calcul(g,x[i].valeur,'+',ajout);
        total=ir_calcul(g,total,'+',solde);
    }
    return publier(r,total);
}

RefIR jours_du_mois(const Releve *r)
{
    bool court=demande(r,"квітні червні вересні листопаді");
    bool long_mois=demande(r,"січні березні травні липні серпні жовтні грудні");
    if (court==long_mois) return 0;
    return entier(&r->c->t.graphe,court?30:31);
}

static bool progression(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *c=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=2 || !contient(c,x[1].debut,x[1].fin,"/") ||
        !ir_est(x[1].forme,"більше менше") || !avant_fait(r,1,"на") ||
        !ir_controle(g,x[1].valeur,'L',r->un)) return false;
    char signe=!strcmp(x[1].forme,"більше")?'+':'-';
    RefIR delta=ir_calcul(g,x[0].valeur,'*',x[1].valeur);
    RefIR modifie=ir_calcul(g,x[0].valeur,signe,delta);
    if (avant_fait(r,0,"щомісяця") && apres_fait(r,1,"щомісяця") &&
        apres_fait(r,1,"ніж") && demande(r,"вони обидва обидві разом") &&
        demande_nom(r,x[0].nom)) {
        RefIR mois=horizon(r,r->question,c->t.n,MOIS);
        if (!mois) return false;
        RefIR ensemble=ir_calcul(g,x[0].valeur,'+',modifie);
        return publier(r,ir_calcul(g,ensemble,'*',mois));
    }
    if (avant_fait(r,1,"щодня") && apres_fait(r,1,"день") && apres_fait(r,1,"місяця місяць") &&
        demande(r,"дистанцію відстань") && ir_unite(x[0].forme).dim.exposant[LONGUEUR_IR] &&
        apres_fait(r,1,x[0].forme)) {
        RefIR duree=jours_du_mois(r);
        return duree && publier(r,ir_calcul(g,modifie,'*',duree));
    }
    return false;
}

/* Deux personnes partent d'un stock identique. Un écart est orienté
   par le nom demandé. Chaque retrait respecte le stock disponible. */
static bool ecart(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *c=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || !avant_fait(r,0,"обидві обидва") || !avant_fait(r,0,"починають почали") ||
        !avant_fait(r,1,"з'їдає витрачає використовує") || !apres_fait(r,1,"день") ||
        !apres_fait(r,2,"день") || !meme_nom(x[2].forme,x[1].nom) ||
        !demande_nom(r,x[1].nom) || !demande(r,"більше менше")) return false;
    RefIR jours=horizon(r,r->question,c->t.n,JOUR);
    if (!jours) return false;
    RefIR solde[2]={0};
    for (unsigned i=1;i<=2;++i) {
        unsigned debut=x[i-1].fin;
        while (debut<x[i].debut && (!c->t.mots[debut].majuscule ||
               ir_est(mot_recit(c,debut),"на у в") || !contient(c,0,x[0].debut,mot_recit(c,debut)))) ++debut;
        if (debut==x[i].debut) return false;
        bool cible=demande(r,mot_recit(c,debut));
        unsigned k=cible==demande(r,"більше")?0:1;
        if (solde[k]) return false;
        RefIR perte=ir_calcul(g,x[i].valeur,'*',jours);
        solde[k]=ir_calcul(g,x[0].valeur,'-',perte);
        if (!ir_controle(g,r->zero,'L',solde[k])) return false;
    }
    return publier(r,ir_calcul(g,solde[0],'-',solde[1]));
}

bool appliquer_periode(const Releve *r)
{
    const Composition *c=r->c;
    const Observation *x=r->faits;
    if (contient(c,0,c->t.n,"не % приблизно залишок половину знижку принаймні")) return false;
    if (r->n==2 && contient(c,x[1].debut,x[1].fin,"/")) return progression(r);
    if (r->n==3 && demande(r,"більше менше")) return ecart(r);
    if (r->n>=4 && avant_fait(r,0,"кожні")) return commande(r);
    if (r->n>=4 && avant_fait(r,0,"перші перших") && x[1].devise) return tarifs_successifs(r);
    if (avant_fait(r,0,"будніх робочих")) return semaine_type(r);
    if (r->n>=3 && demande(r,"спочатку початкова початковий залишиться залишилося залишилось"))
        return evolution(r);
    if (r->n>=3 && (avant_fait(r,1,"містить містять") || avant_fait(r,0,"першого")))
        return rendement(r);
    return r->n>=4?cumul(r):repetitions(r);
}

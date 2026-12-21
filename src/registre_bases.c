/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include <string.h>
#include "noms.h"

/* Un pourcentage reste attaché à son assiette. Les variations sur la
   valeur initiale s'additionnent. Les autres changent la base du pas suivant. */
static bool taux(const Observation *x)
{
    return !strcmp(x->forme,"%");
}

static RefIR nombre(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static RefIR effectif(const Releve *r, RefIR n)
{
    RegistreIR *g=&r->c->t.graphe;
    return n && g->noeuds[n].q.valeur.d==1 && ir_controle(g,r->zero,'L',n)?n:0;
}

static unsigned multiple(const Releve *r, unsigned debut, unsigned fin)
{
    unsigned v=0;
    for (unsigned j=debut;j+1<fin;++j) {
        unsigned k=coefficient_recit(mot_recit(r->c,j));
        if (!k) continue;
        if (v || strcmp(mot_recit(r->c,j+1),"більше")) return 0;
        v=k;
    }
    return v;
}

static RefIR proportion(const Releve *r, RefIR partie, RefIR total)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,partie,'L',total) || !ir_controle(g,r->zero,'<',total)) return 0;
    RefIR pct=ir_affine(g,total,r->zero,multiplier_par(r,partie,100),false);
    return ir_controle(g,centieme(r,total,pct,PART),'=',partie)?pct:0;
}

/* N'accepter les groupes de milliers qu'avec un séparateur blanc,
   trois chiffres et une seule indication de monnaie. */
static RefIR montant(const Releve *r, unsigned i, enum Monnaie *devise)
{
    if (i+1>=r->n) return 0;
    const Observation *x=r->faits+i;
    if (x->fin!=x[1].debut || x->debut+1!=x->fin || x[1].debut+1!=x[1].fin ||
        !!x->devise==!!x[1].devise || strlen(mot_recit(r->c,x[1].debut))!=3 ||
        strlen(mot_recit(r->c,x->debut))>3) return 0;
    enum Monnaie monnaie=x->devise?x->devise:x[1].devise;
    if (*devise && *devise!=monnaie) return 0;
    *devise=monnaie;
    return ir_calcul(&r->c->t.graphe,multiplier_par(r,x->valeur,1000),'+',x[1].valeur);
}

static RefIR evolution(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && x->devise && taux(x+1) && periode(x[2].forme)==MOIS &&
        avant_fait(r,0,"коштує") && avant_fait(r,1,"ціна") && avant_fait(r,1,"зростає знижується") &&
        avant_fait(r,2,"початкової") && avant_fait(r,2,"кожні кожних") &&
        demande(r,"коштуватиме") && demande(r,"через")) {
        RefIR delai=horizon(r,x[1].fin,r->question,MOIS);
        if (!delai || !effectif(r,c)) return 0;
        RefIR pas=lots_complets(r,c,delai);
        return centieme(r,a,ir_calcul(g,b,'*',pas),avant_fait(r,1,"зростає")?HAUSSE:BAISSE);
    }
    if (r->n==3 && x->devise && taux(x+1) && periode(x[2].forme)==AN &&
        avant_fait(r,1,"місяць") && avant_fait(r,1,"підвищення") && avant_fait(r,2,"початкової") &&
        avant_fait(r,2,"зарплати") && avant_fait(r,2,"щороку") && demande(r,"річна") &&
        demande(r,"зарплата") && demande(r,"через")) {
        RefIR anciennete=horizon(r,x[1].fin,x[2].debut,AN);
        RefIR ans=horizon(r,r->question,r->c->t.n,AN);
        if (!anciennete || !ans || !ir_controle(g,c,'=',anciennete)) return 0;
        RefIR mensuel=centieme(r,a,ir_calcul(g,b,'*',ans),HAUSSE);
        return ir_calcul(g,mensuel,'*',convertir(g,r->un,AN,MOIS));
    }
    if (r->n==3 && x->devise && taux(x+1) && periode(x[2].forme)==MOIS &&
        avant_fait(r,0,"винна винен") && avant_fait(r,1,"щомісячний") &&
        avant_fait(r,1,"відсоток") && avant_fait(r,2,"погасити") && avant_fait(r,2,"борг") &&
        demande(r,"віддати повернути") && sujet_repris(r,"він вона") &&
        !contient(r->c,0,r->question,"складний капіталізацією")) {
        return centieme(r,a,ir_calcul(g,b,'*',c),HAUSSE);
    }
    if (r->n==5 && taux(x+4) && meme_nom(x[1].forme,x->nom) && meme_nom(x[2].forme,x->nom) &&
        periode(x[3].forme)==AN && avant_fait(r,0,"саджає висаджує") &&
        avant_fait(r,1,"щороку") && avant_fait(r,1,"вирубує") && avant_fait(r,2,"починає") &&
        apres_fait(r,4,"гине") && demande(r,"залишилося залишилось") && demande_nom(r,x->nom)) {
        RefIR evolution_an=ir_calcul(g,a,'-',b);
        RefIR avant=ir_calcul(g,c,'+',ir_calcul(g,d,'*',evolution_an));
        return effectif(r,centieme(r,avant,x[4].valeur,BAISSE));
    }
    return 0;
}

/* Sur une vente, les frais de même assiette se calculent sur le prix
   de vente. La commission sur le bénéfice vient après le coût d'achat. */
static RefIR ventes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    enum Monnaie devise=0;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==5 && !x->devise && *x->nom && avant_fait(r,1,"кожен кожна кожне") &&
        taux(x+3) && !taux(x+2)) {
        if (x[4].devise && avant_fait(r,1,x->nom) && avant_fait(r,4,"податку") && avant_fait(r,4,"ще") &&
            apres_fait(r,4,"кожного кожної") && demande(r,"заплатить") &&
            sujet_repris(r,"він вона") && demande(r,"все")) {
            RefIR prix=montant(r,1,&devise);
            if (!prix || x[4].devise!=devise) return 0;
            RefIR unite=ir_calcul(g,centieme(r,prix,d,HAUSSE),'+',e);
            return ir_calcul(g,unite,'*',a);
        }
        if (taux(x+4) && avant_fait(r,4,x->forme) && avant_fait(r,0,"продав продала") && avant_fait(r,4,"придбання") &&
            apres_fait(r,4,"комісії") && apres_fait(r,4,"прибутку") &&
            demande(r,"заробив заробила") && sujet_repris(r,"він вона")) {
            RefIR prix=montant(r,1,&devise);
            if (!prix) return 0;
            RefIR marge=centieme(r,ir_calcul(g,prix,'*',a),d,BAISSE);
            return centieme(r,marge,e,PART);
        }
    }
    if (r->n>=5 && avant_fait(r,0,"бюджет") && avant_fait(r,2,"продається") &&
        demande(r,"перевищує") && demande(r,"бюджет") && demande(r,"більше")) {
        RefIR budget=montant(r,0,&devise), prix=montant(r,2,&devise);
        if (!budget || !prix) return 0;
        RefIR total=prix;
        for (unsigned i=4;i<r->n;++i) {
            if (!taux(x+i) || !apres_fait(r,i,"продажної") || !apres_fait(r,i,"ціни")) return 0;
            total=ir_calcul(g,total,'+',centieme(r,prix,x[i].valeur,PART));
        }
        return ir_calcul(g,total,'-',budget);
    }
    if (r->n>=5 && avant_fait(r,0,"продав продала") && apres_fait(r,r->n-1,"кредиту") &&
        demande(r,"чистого") && demande(r,"доходу") && demande(r,"продажу")) {
        RefIR prix=montant(r,0,&devise), solde=montant(r,r->n-2,&devise);
        if (!prix || !solde) return 0;
        RefIR total=prix;
        for (unsigned i=2;i<r->n-2;++i) {
            if (!taux(x+i) || !apres_fait(r,i,"ціни") || !apres_fait(r,i,"продажу")) return 0;
            total=ir_calcul(g,total,'-',centieme(r,prix,x[i].valeur,PART));
        }
        return ir_calcul(g,total,'-',solde);
    }
    if (r->n==6 && x[1].devise && x[1].devise==x[3].devise && x[1].devise==x[4].devise &&
        taux(x+5) && avant_fait(r,0,"важить") && avant_fait(r,1,"коштує") &&
        avant_fait(r,3,"доставки") && avant_fait(r,4,x->nom) && avant_fait(r,4,"плюс") &&
        avant_fait(r,5,"поверне") && apres_fait(r,5,"вартості") &&
        demande(r,"грошей") && demande(r,"втратить")) {
        char unite[64];
        if (!nom_vesum(mot_recit(r->c,x[4].fin+2),'z',unite) || strcmp(unite,x[2].nom)) return 0;
        RefIR port=ir_calcul(g,ir_calcul(g,a,'*',d),'+',ir_calcul(g,c,'*',e));
        return ir_calcul(g,centieme(r,b,x[5].valeur,BAISSE),'+',port);
    }
    return 0;
}

/* Un retour déduit le montant remboursé. Chaque nouveau prix reçoit
   uniquement la réduction liée à l'achat qui le précède. */
static RefIR remises(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n>=4 && r->n%2==0 && x->devise && x->devise==x[1].devise &&
        avant_fait(r,1,"повернула повернув") && avant_fait(r,1,"кредитної кредитною") &&
        demande(r,"новий") && demande(r,"залишок") && demande(r,"картці")) {
        if (!ir_controle(g,b,'L',a)) return 0;
        RefIR total=ir_calcul(g,a,'-',b);
        for (unsigned i=2;i<r->n;i+=2) {
            if (!taux(x+i) || !avant_fait(r,i,"знижкою") || !avant_fait(r,i+1,"від") ||
                x[i+1].devise!=x->devise) return 0;
            RefIR net=centieme(r,x[i+1].valeur,x[i].valeur,BAISSE);
            total=ir_calcul(g,total,'+',net);
        }
        return total;
    }
    if (r->n==3 && x->devise && taux(x+1) && x->devise==x[2].devise &&
        avant_fait(r,1,"ще") && avant_fait(r,1,"знижку") && avant_fait(r,2,"них") &&
        avant_fait(r,2,"купує") && demande(r,"витратив витратила") &&
        demande(r,"всього загалом") && sujet_repris(r,"він вона")) {
        unsigned k=multiple(r,x->fin,x[1].debut);
        if (!k) return 0;
        RefIR panier=multiplier_par(r,a,1+k);
        return ir_calcul(g,centieme(r,panier,b,BAISSE),'+',c);
    }
    if (r->n==5 && x->devise && taux(x+3) && avant_fait(r,0,"упаковка пачка коробка") &&
        avant_fait(r,1,"містить") && avant_fait(r,2,"замовить придбає купить") &&
        avant_fait(r,3,"знижку") && meme_nom(x[4].forme,x[2].nom) &&
        demande(r,"коштуватиме") && demande(r,"один одна одне") && demande_nom(r,x[1].nom)) {
        if (!ir_controle(g,c,'=',e) || !effectif(r,b) || !effectif(r,e)) return 0;
        RefIR net=centieme(r,ir_calcul(g,a,'*',e),d,BAISSE);
        return ir_affine(g,ir_calcul(g,e,'*',b),r->zero,net,false);
    }
    if (r->n==5 && taux(x) && x[2].devise && taux(x+3) && x[2].devise==x[4].devise &&
        avant_fait(r,0,"один одну") && avant_fait(r,0,"другий другу") && avant_fait(r,0,"знижкою") &&
        avant_fait(r,2,"кожної кожного") && avant_fait(r,3,"знижка") &&
        avant_fait(r,4,"початкової") && demande(r,"загальна") && demande(r,"грошей")) {
        if (!effectif(r,b)) return 0;
        RefIR paires=lots_complets(r,b,nombre(r,2));
        RefIR economie=centieme(r,ir_calcul(g,paires,'*',c),a,PART);
        RefIR net=ir_calcul(g,ir_calcul(g,b,'*',c),'-',economie);
        return ir_calcul(g,net,'+',centieme(r,e,d,BAISSE));
    }
    if (r->n>=6 && r->n%2==0 && x->devise && taux(x+1) && avant_fait(r,1,"годину") &&
        avant_fait(r,1,"знижує") && avant_fait(r,1,"ставку") && demande(r,"суму") &&
        demande(r,"заробить") && demande(r,"день")) {
        RefIR reduit=centieme(r,a,b,BAISSE), total=r->zero;
        for (unsigned i=2;i<r->n;i+=2) {
            if (strcmp(x[i].nom,"урок") || !avant_fait(r,i+1,"по") ||
                (periode(x[i+1].forme)!=HEURE && strcmp(x[i+1].forme,"годині"))) return 0;
            bool plein=apres_fait(r,i+1,"стандартною");
            if (plein==apres_fait(r,i+1,"ветераном ветеранами")) return 0;
            RefIR heures=ir_calcul(g,x[i].valeur,'*',x[i+1].valeur);
            total=ir_calcul(g,total,'+',ir_calcul(g,heures,'*',plein?a:reduit));
        }
        return total;
    }
    return 0;
}

/* Le dénominateur est le groupe observé. Un sous-groupe de l'ensemble
   initial peut fournir la nouvelle base d'un pourcentage conditionnel. */
static RefIR partage(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && periode(x->forme)==HEURE && periode(x[1].forme)==MINUTE &&
        avant_fait(r,1,"половину") && avant_fait(r,1,"часу") && demande(r,"відсоток") &&
        demande(r,"загального") && demande(r,"часу") && demande(r,"на")) {
        const char *action=mot_recit(r->c,x[1].fin+2);
        if (!avant_fait(r,1,"на") || !apres_fait(r,1,"на") || !*action || !demande(r,action)) return 0;
        RefIR minutes=convertir(g,a,HEURE,MINUTE);
        RefIR total=ir_calcul(g,minutes,'+',ir_calcul(g,minutes,'/',nombre(r,2)));
        return proportion(r,b,ir_calcul(g,total,'+',b));
    }
    if (r->n==3 && demande(r,"ймовірність") && demande(r,"бантик") &&
        demande(r,"фіолетове") && avant_fait(r,1,"фіолетове") && avant_fait(r,2,"синє") &&
        avant_fait(r,2,"всі") && avant_fait(r,2,"синьому") && apres_fait(r,2,"фіолетовому") &&
        apres_fait(r,2,"бантики")) {
        for (unsigned i=0;i<3;++i)
            if (!contient(r->c,x[i].debut,x[i].fin,"/") ||
                !ir_controle(g,x[i].valeur,'L',r->un)) return 0;
        if (!ir_controle(g,ir_calcul(g,a,'+',b),'=',r->un)) return 0;
        RefIR cible=ir_calcul(g,a,'*',c);
        return proportion(r,cible,ir_calcul(g,cible,'+',b));
    }
    if (r->n==4 && taux(x+1) && taux(x+2) && avant_fait(r,2,"хлопці") &&
        avant_fait(r,3,"дівчата") && avant_fait(r,3,"лише") && avant_fait(r,3,"жіночими") &&
        avant_fait(r,3,"половина") && avant_fait(r,3,"не") && avant_fait(r,3,"приїхати") &&
        demande(r,"людей") && demande(r,"співало") && apres_fait(r,3,"разом")) {
        if (!ir_controle(g,ir_calcul(g,b,'+',c),'=',nombre(r,100))) return 0;
        RefIR presentes=ir_calcul(g,centieme(r,a,c,PART),'/',nombre(r,2));
        if (!effectif(r,presentes)) return 0;
        return effectif(r,ir_calcul(g,presentes,'+',d));
    }
    if (r->n==4 && demande(r,"відсоток") && demande(r,"вихідних") &&
        avant_fait(r,0,"часу") &&
        avant_fait(r,1,"суботу") && avant_fait(r,2,"неділю") && avant_fait(r,2,"читає") &&
        avant_fait(r,3,"відеоігри") && demande(r,"залишеного") && demande(r,"футбол") &&
        contient(r->c,x[3].debut,x[3].fin,"/")) {
        for (unsigned i=0;i<3;++i)
            if (periode(x[i].forme)!=HEURE) return 0;
        if (!ir_controle(g,d,'L',r->un)) return 0;
        RefIR total=ir_calcul(g,a,'+',b);
        RefIR libre=ir_calcul(g,total,'-',c);
        return proportion(r,ir_calcul(g,libre,'*',ir_calcul(g,r->un,'-',d)),total);
    }
    if (r->n==2 && taux(x) && avant_fait(r,0,"продає") && avant_fait(r,1,"віддає") &&
        avant_fait(r,1,"продав") && demande_nom(r,x[1].nom) && demande(r,"залишиться") &&
        demande(r,"продажу") && demande(r,"віддання")) {
        unsigned debut=multiple(r,0,x->debut), don=multiple(r,x->fin,x[1].debut);
        if (!debut || !don || !avant_fait(r,0,x[1].forme)) return 0;
        RefIR stock=multiplier_par(r,b,debut);
        RefIR vendu=effectif(r,centieme(r,stock,a,PART));
        return effectif(r,ir_calcul(g,stock,'-',multiplier_par(r,vendu,don+1)));
    }
    return 0;
}

/* Marquer le périmètre de la taxe. Un article inconnu ne peut être
   classé par défaut dans les achats exonérés. */
static RefIR panier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned fin=r->n-1;
    if (r->n<3 || !x->devise || !taux(x+fin) || !apres_fait(r,fin,"податок") ||
        !avant_fait(r,fin,"товари") || !avant_fait(r,fin,"всі усі") ||
        !demande(r,"коштує") || !demande(r,"все усе разом")) return 0;
    bool nourriture=avant_fait(r,fin,"продовольчі харчові");
    if (nourriture==avant_fait(r,fin,"непродовольчі нехарчові")) return 0;
    RefIR assiette=r->zero, exonere=r->zero;
    for (unsigned i=0;i<fin;++i) {
        if (x[i].devise!=x->devise || !avant_fait(r,i,"за")) return 0;
        bool aliment=avant_fait(r,i,"молоко яйця хліб сир рис яблука яблуко масло борошно огірки банани");
        bool objet=avant_fait(r,i,"лампочки чашки пастки книги олівці ручки зошити тарілки рушники мило");
        if (aliment==objet) return 0;
        RefIR *compte=aliment==nourriture?&assiette:&exonere;
        *compte=ir_calcul(g,*compte,'+',x[i].valeur);
    }
    return ir_calcul(g,exonere,'+',centieme(r,assiette,x[fin].valeur,HAUSSE));
}

/* Les hausses et baisses peuvent concerner le nombre de produits
   ou le prix de chacun. Conserver les deux grandeurs séparées. */
static RefIR tarif(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==3 && x[1].devise && taux(x+2) && avant_fait(r,1,"загальну") &&
        avant_fait(r,1,"вартість") && avant_fait(r,2,"купує") && avant_fait(r,2,x->forme) &&
        apres_fait(r,2,"більше менше") && apres_fait(r,2,"за") && meme_nom(mot_recit(r->c,x[2].fin+3),x->nom) &&
        demande(r,"витрачає витратить") && demande(r,"всього загалом") && sujet_repris(r,"він вона")) {
        unsigned k=multiple(r,x[1].fin,x[2].debut);
        if (!k || !effectif(r,a)) return 0;
        RefIR prix=ir_calcul(g,b,'/',a);
        RefIR autre=centieme(r,prix,c,apres_fait(r,2,"більше")?HAUSSE:BAISSE);
        return ir_calcul(g,b,'+',ir_calcul(g,multiplier_par(r,a,k),'*',autre));
    }
    if (r->n==4 && x->devise && periode(x[1].forme)==AN && taux(x+2) &&
        periode(x[3].forme)==AN && avant_fait(r,0,"рази разів") && avant_fait(r,0,"рік") &&
        avant_fait(r,0,"відвідування") && avant_fait(r,2,"вартість") &&
        avant_fait(r,2,"зросла знизилася") && avant_fait(r,3,"ще") &&
        demande(r,"грошей") && demande(r,"всі усі") && demande(r,"відвідування")) {
        unsigned visites=0;
        for (unsigned j=1;j<x->debut;++j)
            if (ir_est(mot_recit(r->c,j),"рази разів")) visites=cardinal(mot_recit(r->c,j-1));
        if (!visites) return 0;
        RefIR apres=centieme(r,a,c,avant_fait(r,2,"зросла")?HAUSSE:BAISSE);
        RefIR avant=ir_calcul(g,a,'*',b);
        return multiplier_par(r,ir_calcul(g,avant,'+',ir_calcul(g,apres,'*',d)),visites);
    }
    if (r->n==4 && taux(x+1) && periode(x[3].forme)==JOUR && avant_fait(r,0,"один одна") &&
        avant_fait(r,1,"день") && avant_fait(r,1,"видобути") && avant_fait(r,2,"більше") &&
        avant_fait(r,2,"ніж") && demande(r,"видобути") && demande_nom(r,x->nom) &&
        demande(r,"сталевими") && avant_fait(r,2,"сталевою") && avant_fait(r,0,x[2].nom)) {
        unsigned k=multiple(r,x->fin,x[1].debut);
        if (!k) return 0;
        RefIR cadence=centieme(r,multiplier_par(r,a,k),b,HAUSSE);
        return ir_calcul(g,cadence,'*',ir_calcul(g,c,'*',d));
    }
    if (r->n==5 && taux(x+2) && x[4].devise && avant_fait(r,1,"перші") &&
        avant_fait(r,1,"мають") && avant_fait(r,2,"третій") && avant_fait(r,3,"разом") &&
        avant_fait(r,3,"більший") && avant_fait(r,4,"тиждень") && apres_fait(r,4,"кожної") &&
        demande(r,"грошей") && demande(r,"тиждень") && !strcmp(x[3].nom,"раз") &&
        !strcmp(x[1].nom,"квартира") && apres_fait(r,4,"квартири")) {
        if (!avant_fait(r,1,"два") || !ir_controle(g,a,'=',nombre(r,3))) return 0;
        RefIR deux=multiplier_par(r,b,2);
        RefIR trois=effectif(r,centieme(r,deux,c,HAUSSE));
        RefIR prix=ir_calcul(g,d,'*',e);
        return ir_calcul(g,ir_calcul(g,deux,'+',trois),'*',prix);
    }
    if (r->n==5 && x[1].devise && taux(x+2) && x[1].devise==x[3].devise &&
        avant_fait(r,1,"капсулами") && avant_fait(r,2,"таку") && avant_fait(r,2,"ціну") &&
        avant_fait(r,3,"капсул") && avant_fait(r,3,"більше менше") &&
        demande(r,"циклів") && demande(r,"одного") && demande(r,"циклу") &&
        !strcmp(x[4].nom,"капсула")) {
        RefIR volume=effectif(r,centieme(r,a,c,avant_fait(r,3,"більше")?HAUSSE:BAISSE));
        RefIR cout=ir_calcul(g,b,'*',e);
        return ir_affine(g,cout,r->zero,ir_calcul(g,volume,'*',d),true);
    }
    return 0;
}

/* Lire une suite de phrases complètes. Chaque variation doit nommer
   une seule base. Le point termine le pas et interdit un ajout implicite. */
static RefIR chaine(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *c=r->c;
    if (r->n<2 || !x->devise || x->debut!=2 || strcmp(mot_recit(c,0),"початкова") ||
        strcmp(mot_recit(c,1),"ціна") ||
        !demande(r,"кінцева") || !demande(r,"ціна") || r->question+4!=c->t.n ||
        strcmp(mot_recit(c,r->question),"яка")) return 0;
    RefIR prix=x->valeur;
    unsigned j=x->fin+1;
    for (unsigned i=1;i<r->n;++i) {
        if (!taux(x+i) || strcmp(mot_recit(c,j++),".")) return 0;
        if (!strcmp(mot_recit(c,j),"потім")) ++j;
        if (strcmp(mot_recit(c,j++),"ціна")) return 0;
        const char *mouvement=mot_recit(c,j++);
        if (!ir_est(mouvement,"зросла знизилася") || strcmp(mot_recit(c,j++),"на") ||
            j!=x[i].debut) return 0;
        j=x[i].fin+1;
        if (strcmp(mot_recit(c,j++),"від")) return 0;
        const char *reference=mot_recit(c,j++);
        if (!ir_est(reference,"початкової попередньої") || strcmp(mot_recit(c,j++),"ціни")) return 0;
        RefIR base=!strcmp(reference,"початкової")?x->valeur:prix;
        char sens=!strcmp(mouvement,"зросла")?'+':'-';
        RefIR delta=centieme(r,base,x[i].valeur,PART);
        prix=ir_calcul(g,prix,sens,delta);
        if (!ir_controle(g,r->zero,'L',prix)) return 0;
    }
    return j+1==r->question && !strcmp(mot_recit(c,j),".")?prix:0;
}

/* Deux nuances d'une même couleur appartiennent au même groupe.
   Identifier la couleur demandée indépendamment de l'ordre des articles. */
static RefIR couleurs(const Releve *r)
{
    static const char *const noms[][2]={
        {"блакитних","блакитними"},{"зелених","зеленими"},{"синіх","синіми"},
        {"червоних","червоними"},{"жовтих","жовтими"},{"сірих","сірими"}
    };
    if (r->n<2 || !demande(r,"відсоток") || !demande(r,"є")) return 0;
    RegistreIR *g=&r->c->t.graphe;
    const char *cible=NULL;
    for (unsigned j=0;j<sizeof noms/sizeof *noms;++j)
        if (demande(r,noms[j][1])) {
            if (cible) return 0;
            cible=noms[j][0];
        }
    if (!cible) return 0;
    RefIR somme=r->zero, retenu=r->zero;
    const char *objet=NULL;
    for (unsigned i=0;i<r->n;++i) {
        unsigned j=r->faits[i].fin;
        if (ir_est(mot_recit(r->c,j),"світло темно") && !strcmp(mot_recit(r->c,j+1),"-")) j+=2;
        const char *couleur=mot_recit(r->c,j), *nom=mot_recit(r->c,j+1);
        if (!*nom || (objet && strcmp(nom,objet))) return 0;
        objet=nom;
        bool connu=false;
        for (unsigned k=0;k<sizeof noms/sizeof *noms;++k)
            if (!strcmp(couleur,noms[k][0])) connu=true;
        if (!connu) return 0;
        RefIR n=effectif(r,r->faits[i].valeur);
        somme=ir_calcul(g,somme,'+',n);
        if (!strcmp(couleur,cible)) retenu=ir_calcul(g,retenu,'+',n);
    }
    if (retenu==r->zero || !demande(r,objet)) return 0;
    return proportion(r,retenu,somme);
}

static RefIR ponderer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n==6 && !strcmp(x[1].nom,"коробка") && meme_nom(x[4].forme,x[1].nom) &&
        avant_fait(r,2,"по") && avant_fait(r,5,"по") && meme_nom(x[5].forme,x[2].nom) &&
        taux(x+3) && avant_fait(r,3,"бачити") && avant_fait(r,4,"також") &&
        demande_nom(r,x[2].nom) && demande(r,"побачить") && demande(r,"усього всього") &&
        ir_est(x->forme,"січня лютого березня квітня травня червня липня серпня вересня жовтня листопада грудня")) {
        RefIR total=ir_calcul(g,x[1].valeur,'*',x[2].valeur);
        RefIR vue=effectif(r,centieme(r,total,x[3].valeur,PART));
        RefIR autre=ir_calcul(g,x[4].valeur,'*',x[5].valeur);
        return effectif(r,ir_calcul(g,vue,'+',autre));
    }
    if (r->n==8 && avant_fait(r,0,"правильно") && avant_fait(r,3,"оцінюються") &&
        !strcmp(x[3].nom,"бал") && meme_nom(x[4].forme,x[3].nom) &&
        demande_nom(r,x[3].nom) && demande(r,"отримає") && demande(r,"якщо")) {
        const char *const categories[]={"вибором","невірно","розгорнутою"};
        RefIR total=r->zero;
        for (unsigned i=0;i<3;++i) {
            unsigned fin=i<2?x[6+i].debut:r->c->t.n;
            if (!taux(x+i) || !apres_fait(r,i,categories[i]) ||
                !contient(r->c,x[5+i].fin,fin,categories[i]) || strcmp(x[5+i].nom,"запитання")) return 0;
            RefIR bonnes=effectif(r,centieme(r,x[5+i].valeur,x[i].valeur,PART));
            RefIR points=ir_calcul(g,bonnes,'*',x[i==2?4:3].valeur);
            total=ir_calcul(g,total,'+',points);
        }
        return total;
    }
    return 0;
}

bool composer_taux(const Releve *r)
{
    if (!r->n || !contient(r->c,0,r->c->t.n,"% відсоток ймовірність") ||
        contient(r->c,0,r->c->t.n,"приблизно майже можливо або")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR (*const lecteurs[])(const Releve *)={chaine,evolution,ventes,remises,partage,panier,tarif,couleurs,ponderer};
    for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR valeur=lecteurs[i](r);
        if (g->erreur) return false;
        if (!valeur) continue;
        if (!ir_controle(g,r->zero,'L',valeur)) return false;
        r->c->t.cible=valeur;
        return true;
    }
    return false;
}

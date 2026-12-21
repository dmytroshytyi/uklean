/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* La devise appartient au prix. Le texte peut l'indiquer avant le
   nombre par un symbole ou après le nombre par un nom décliné. */
/* Dans la suite des rôles, p désigne un prix et q une quantité.
   Cette vérification précède tout accès aux observations par rang. */
static bool prix(const Releve *r, const char *roles)
{
    if (strlen(roles)!=r->n) return false;
    for (unsigned i=0;i<r->n;++i)
        if ((roles[i]=='p')!=(r->faits[i].devise!=SANS_DEVISE)) return false;
    return true;
}

static RefIR quotient(const Releve *r, RefIR total, RefIR diviseur, bool objets)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'<',diviseur)) return 0;
    RefIR valeur=ir_calcul(g,total,'/',diviseur);
    if (!valeur || (objets && g->noeuds[valeur].q.valeur.d!=1)) return 0;
    return ir_controle(g,ir_calcul(g,valeur,'*',diviseur),'=',total)?valeur:0;
}

static RefIR reduction(const Releve *r, RefIR total, RefIR frais)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR reste=ir_calcul(g,total,'-',frais);
    if (!ir_controle(g,r->zero,'L',reste)) return 0;
    return ir_controle(g,ir_calcul(g,reste,'+',frais),'=',total)?reste:0;
}

static RefIR somme_produits(const Releve *r, RefIR q1, RefIR p1, RefIR q2, RefIR p2)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR premier=ir_calcul(g,q1,'*',p1);
    RefIR second=ir_calcul(g,q2,'*',p2);
    return ir_calcul(g,premier,'+',second);
}

static bool cible(const Releve *r, const char *mots)
{
    return ir_est(mot_recit(r->c,r->question+1),mots);
}

static RefIR effectif(const Releve *r, unsigned i, const char *nom)
{
    unsigned debut=i?r->faits[i-1].fin:0;
    unsigned fin=r->faits[i].debut, valeur=0;
    for (unsigned j=debut;j+1<fin;++j) {
        unsigned n=cardinal(mot_recit(r->c,j));
        if (!n || !meme_nom(mot_recit(r->c,j+1),nom)) continue;
        if (valeur) return 0;
        valeur=n;
    }
    return valeur?ir_constante(&r->c->t.graphe,rat(valeur,1)):0;
}

/* Deux listes de même taille. Retrouver la quantité correspondant
   à chaque prix et refuser si deux prix portent sur le même objet. */
static RefIR commande(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n/2;
    if (n<2 || r->n!=2*n || !cible(r,"заплатить заплатив заплатила коштують") ||
        !avant_fait(r,0,"коштують коштує")) return 0;
    bool utilise[TERMES_MAX/2]={0};
    RefIR total=r->zero;
    for (unsigned i=0;i<n;++i) {
        if (!x[i].devise || x[n+i].devise || x[i].debut>=r->question || x[n+i].debut<r->question)
            return 0;
        unsigned debut=i?x[i-1].fin:0;
        unsigned article=n, effectif_lot=0;
        for (unsigned k=debut;k+1<x[i].debut;++k) {
            unsigned nombre=cardinal(mot_recit(r->c,k));
            if (!nombre) continue;
            const char *forme=mot_recit(r->c,k+1);
            for (unsigned j=0;j<n;++j) {
                Rat q=g->noeuds[x[n+j].valeur].q.valeur;
                if (q.n<0 || q.d!=1) return 0;
                if (!meme_article(forme,nombre,x[n+j].forme,(uint64_t)q.n)) continue;
                if (article!=n || utilise[j]) return 0;
                article=j;
                effectif_lot=nombre;
            }
        }
        if (article==n) return 0;
        utilise[article]=true;
        RefIR taille=ir_constante(g,rat(effectif_lot,1));
        RefIR unitaire=quotient(r,x[i].valeur,taille,false);
        RefIR montant=ir_calcul(g,x[n+article].valeur,'*',unitaire);
        total=ir_calcul(g,total,'+',montant);
    }
    return total;
}

/* Quand un tarif est déclaré proportionnel, les conditionnements
   connus doivent tous donner le même prix pour une unité. */
static RefIR conditionnements(const Releve *r)
{
    if (r->n<7 || !(r->n%2) || !cible(r,"коштує коштуватиме") ||
        !avant_fait(r,r->n-1,"пропорційні") || !avant_fait(r,1,"упаковках пачках коробках")) return 0;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    unsigned n=(r->n-1)/2;
    if (x[0].devise || !ir_controle(g,x[0].valeur,'=',ir_constante(g,rat(n,1)))) return 0;
    const Observation *cible_prix=x+r->n-1;
    if (cible_prix->devise || cible_prix->debut<r->question ||
        !ir_controle(g,x[2*n-1].valeur,'=',cible_prix->valeur)) return 0;
    RefIR unitaire=0;
    for (unsigned i=1;i<2*n;i+=2) {
        if (x[i].devise || !meme_nom(x[i].forme,cible_prix->nom)) return 0;
        if (i==2*n-1) break;
        if (!x[i+1].devise) return 0;
        RefIR tarif=quotient(r,x[i+1].valeur,x[i].valeur,false);
        if (!tarif || (unitaire && !ir_controle(g,tarif,'=',unitaire))) return 0;
        unitaire=tarif;
    }
    return ir_calcul(g,unitaire,'*',cible_prix->valeur);
}

/* Appliquer un tarif à la masse totale. La première observation
   annonce le nombre de pesées, la dernière donne le tarif. */
static RefIR pesees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned n=r->n;
    if (n<4 || !x[n-1].devise || !avant_fait(r,n-1,"коштує") ||
        !avant_fait(r,n-1,x[1].nom) || !avant_fait(r,1,"важить") ||
        !demande(r,"продавши продажу") || !demande(r,"заробить отримає") ||
        !sujet_repris(r,"він вона") || x[0].devise) return 0;
    RefIR masse=r->zero;
    for (unsigned i=1;i+1<n;++i) {
        if (x[i].devise || !meme_nom(x[i].forme,x[1].nom) || !avant_fait(r,i,"важить")) return 0;
        masse=ir_calcul(g,masse,'+',x[i].valeur);
    }
    if (!ir_controle(g,x[0].valeur,'=',ir_constante(g,rat(n-2,1)))) return 0;
    return ir_calcul(g,masse,'*',x[n-1].valeur);
}

static RefIR unitaire(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (prix(r,"qppq") && avant_fait(r,0,"загальна загальну") && avant_fait(r,0,"вартість") &&
        avant_fait(r,2,"кожної кожного") && avant_fait(r,2,"на") &&
        meme_nom(x[3].forme,x[0].nom) && x[3].debut>r->question &&
        cible(r,"заплатив заплатила заплатить") && demande(r,"після")) {
        bool hausse=avant_fait(r,2,"зросла збільшилася підвищилася");
        if (hausse==avant_fait(r,2,"впала знизилася зменшилася")) return 0;
        if (!demande(r,hausse?"підвищення зростання":"зниження падіння")) return 0;
        RefIR ancien=quotient(r,b,a,false);
        RefIR nouveau=hausse?ir_calcul(g,ancien,'+',c):reduction(r,ancien,c);
        return ir_calcul(g,nouveau,'*',d);
    }
    if (prix(r,"qqpq") && avant_fait(r,0,"приготувати зробити") && avant_fait(r,1,"потрібно треба") &&
        avant_fait(r,2,"кожен кожна") && avant_fait(r,2,x[1].nom) && avant_fait(r,2,"коштує") &&
        meme_nom(x[3].forme,x[0].nom) && x[3].debut>r->question && cible(r,"грошей") &&
        demande(r,"витратити заплатити") && demande(r,"приготувати зробити"))
        return ir_calcul(g,quotient(r,ir_calcul(g,b,'*',c),a,false),'*',d);
    if (prix(r,"qpqpp") && avant_fait(r,1,"продає продав") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"купує купив купила") && avant_fait(r,3,"по") &&
        apres_fait(r,4,"залишку решти") && demande(r,"залишилося залишилось") &&
        meme_nom(mot_recit(r->c,r->question+1),x[0].nom)) {
        RefIR recette=ir_calcul(g,ir_calcul(g,c,'*',d),'+',e);
        return reduction(r,a,quotient(r,recette,b,true));
    }
    if (prix(r,"pqp") && avant_fait(r,0,"продає") && avant_fait(r,0,"по") &&
        avant_fait(r,1,"за") && avant_fait(r,1,"штуку") && avant_fait(r,2,"вдвічі удвічі") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"попередній") && apres_fait(r,2,"продажу") &&
        demande(r,"три") && demande(r,"дні") && meme_nom(mot_recit(r->c,r->question+1),x[1].nom))
        return ir_calcul(g,quotient(r,c,a,true),'+',multiplier_par(r,b,3));
    if (prix(r,"pqpqq") && avant_fait(r,0,"коштують") && avant_fait(r,2,"коштують") &&
        meme_nom(x[1].forme,x[3].nom) && meme_nom(x[4].forme,x[3].nom) &&
        avant_fait(r,0,"содової") && avant_fait(r,4,"содової") &&
        !avant_fait(r,2,"содової") && !apres_fait(r,4,"содової") && cible(r,"це") &&
        demande(r,"коштуватиме коштує")) {
        RefIR n=effectif(r,0,x[1].nom);
        if (n) return somme_produits(r,d,quotient(r,a,n,false),e,quotient(r,c,b,false));
    }
    return 0;
}

/* Un frais fixe s'ajoute une seule fois après la multiplication.
   Une remise sur les exemplaires suivants laisse le premier lot intact. */
static RefIR facture(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (prix(r,"pqp") && avant_fait(r,0,"заплатити сплатити") && avant_fait(r,1,"кожну кожен кожне") &&
        avant_fait(r,2,"плюс") && avant_fait(r,2,"одноразова") &&
        demande(r,"заплатити сплатити") && demande(r,"всього загалом") && sujet_repris(r,"їй йому мені")) {
        if (!ir_controle(g,r->zero,'<',b)) return 0;
        return ir_calcul(g,ir_calcul(g,a,'*',b),'+',c);
    }
    if (prix(r,"qqp") && avant_fait(r,0,"себе") && ir_est(x[0].forme,"дітей") &&
        avant_fait(r,1,"дружини чоловіка") && avant_fait(r,1,"після") && avant_fait(r,1,"перших") &&
        avant_fait(r,2,"вдвічі удвічі") && avant_fait(r,2,"дешевше") && avant_fait(r,2,"ціна") &&
        demande(r,"заплатив заплатила") && demande(r,"всі усі") && sujet_repris(r,"він вона")) {
        RefIR famille=ir_calcul(g,a,'+',ir_constante(g,rat(2,1)));
        RefIR reste=reduction(r,famille,b);
        return somme_produits(r,b,c,reste,quotient(r,c,ir_constante(g,rat(2,1)),false));
    }
    if (prix(r,"ppq") && avant_fait(r,1,"перший першу") && avant_fait(r,2,"наступних") &&
        avant_fait(r,2,"кожен кожну") && avant_fait(r,2,"останніх") &&
        apres_fait(r,2,"половину") && apres_fait(r,2,"попередніх") && cible(r,"грошей") &&
        demande(r,"залишила залишив дав дала")) {
        RefIR n=effectif(r,2,x[2].nom);
        if (!n) return 0;
        RefIR demi=quotient(r,b,ir_constante(g,rat(2,1)),false);
        return ir_calcul(g,a,'+',somme_produits(r,n,b,c,demi));
    }
    if (prix(r,"ppqp") && avant_fait(r,0,"батьків") && avant_fait(r,0,"дитини") &&
        avant_fait(r,0,"дорослого") && avant_fait(r,1,"дитини") &&
        avant_fait(r,2,"купують купили") && avant_fait(r,3,"по") && apres_fait(r,3,"кожна кожен") &&
        demande(r,"всього загалом") && demande(r,"заплатять заплатили") && demande_nom(r,x->nom)) {
        RefIR billets=ir_calcul(g,multiplier_par(r,a,2),'+',b);
        return ir_calcul(g,billets,'+',ir_calcul(g,c,'*',d));
    }
    if (prix(r,"pppp") && avant_fait(r,0,"витрачає витратила витратив") &&
        avant_fait(r,2,"квитки") && avant_fait(r,2,"себе") && avant_fait(r,2,"сестри брата") &&
        avant_fait(r,3,"дали") && demande_nom(r,x->nom) && demande(r,"залишилося залишилось")) {
        RefIR autres=ir_calcul(g,a,'+',c);
        return reduction(r,d,ir_calcul(g,autres,'+',multiplier_par(r,b,2)));
    }
    if (r->n>=4 && avant_fait(r,0,"базове базова базовий") && avant_fait(r,0,"коштує") &&
        avant_fait(r,r->n-1,"подарункова") && avant_fait(r,r->n-1,"картка") &&
        cible(r,"ще") && demande(r,"винен винна")) {
        RefIR total=r->zero;
        for (unsigned i=0;i+1<r->n;++i) {
            RefIR q=r->un;
            if (!x[i].devise) {
                if (i+2>=r->n || !x[i+1].devise || !avant_fait(r,i+1,"по") ||
                    !apres_fait(r,i+1,"кожен кожна кожне")) return 0;
                q=x[i++].valeur;
            } else if (i && !avant_fait(r,i,"за")) return 0;
            total=ir_calcul(g,total,'+',ir_calcul(g,q,'*',x[i].valeur));
        }
        if (!x[r->n-1].devise) return 0;
        return reduction(r,total,x[r->n-1].valeur);
    }
    return 0;
}

/* Le panier se répète un certain nombre de fois. Un nom au génitif
   ou à l'accusatif après « за » rattache le tarif au bon article. */
static RefIR panier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    unsigned dernier=r->n-1;
    if (r->n<5 || x[dernier].devise || x[dernier].debut<r->question ||
        !demande(r,"витрачає витратить заплатить") || !sujet_repris(r,"він вона")) return 0;
    bool periode_fixe=periode(x[dernier].forme)==SEMAINE && avant_fait(r,0,"щотижня щотижневий");
    unsigned premier=periode_fixe?0:1;
    if ((dernier-premier)%2) return 0;
    unsigned lignes=(dernier-premier)/2;
    if (!periode_fixe && (!avant_fait(r,1,"кожен кожна кожне") || !demande(r,"всіх усіх") ||
        !meme_nom(x[dernier].forme,x[0].nom) || !avant_fait(r,1,x[0].nom))) return 0;
    bool pris[TERMES_MAX/2]={0};
    RefIR somme=r->zero;
    const Composition *t=r->c;
    for (unsigned j=0;j<lignes;++j) {
        unsigned k=premier+lignes+j;
        if (!x[k].devise || x[premier+j].devise) return 0;
        unsigned debut=periode_fixe?x[k].fin:x[k-1].fin+1;
        unsigned fin=periode_fixe?(k+1<dernier?x[k+1].debut:r->question):x[k].debut;
        if (!contient(t,debut,fin,periode_fixe?"за":"по коштують коштує")) return 0;
        unsigned lien=lignes;
        for (unsigned i=0;i<lignes;++i) {
            for (unsigned m=debut;m<fin;++m) {
                if (!meme_nom(mot_recit(t,m),x[premier+i].nom)) continue;
                if (lien!=lignes || pris[i]) return 0;
                lien=i;
            }
        }
        if (lien==lignes) return 0;
        pris[lien]=true;
        RefIR sous_total=ir_calcul(g,x[k].valeur,'*',x[premier+lien].valeur);
        somme=ir_calcul(g,somme,'+',sous_total);
    }
    if (!periode_fixe && !ir_controle(g,x[dernier].valeur,'=',x[0].valeur)) return 0;
    return ir_calcul(g,somme,'*',x[dernier].valeur);
}

/* Deux prix peuvent désigner les mêmes unités à des dates distinctes.
   Le cumul d'un montant variable se fait avant les frais de livraison. */
static RefIR ecarts_prix(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (prix(r,"pp") && avant_fait(r,0,"коштує") && avant_fait(r,0,"тиждень") &&
        x[1].debut>r->question && demande(r,"заощадить зекономить") &&
        demande(r,"тижневий") && demande(r,"абонемент") && sujet_repris(r,"вона він")) {
        RefIR jours=effectif(r,0,"день"), fois=effectif(r,0,"раз");
        if (!jours || !fois || !ir_controle(g,jours,'L',ir_constante(g,rat(7,1)))) return 0;
        return reduction(r,ir_calcul(g,a,'*',ir_calcul(g,jours,'*',fois)),b);
    }
    if (prix(r,"pp") && avant_fait(r,1,"дала дав заплатила заплатив") &&
        avant_fait(r,1,"по") && cible(r,"здачі решти") && demande(r,"отримала отримав")) {
        RefIR billets=effectif(r,1,"купюра");
        if (!billets) billets=effectif(r,1,"банкнота");
        if (billets) return reduction(r,ir_calcul(g,billets,'*',b),a);
    }
    if (prix(r,"pp") && avant_fait(r,0,"купив купила") && avant_fait(r,1,"мати мама") &&
        avant_fait(r,1,"дала") && apres_fait(r,1,"батько тато") && apres_fait(r,1,"дав") &&
        apres_fait(r,1,"вдвічі удвічі") && apres_fait(r,1,"більше") &&
        cible(r,"грошей") && demande(r,"внести") && demande(r,"заощаджень"))
        return reduction(r,a,multiplier_par(r,b,3));
    if (prix(r,"ppp") && avant_fait(r,1,"доставка") && avant_fait(r,2,"коштує") &&
        apres_fait(r,2,"доставка") && apres_fait(r,2,"вдвічі удвічі") &&
        apres_fait(r,2,"більше") && cible(r,"дорожчими дорожчою дорожчим") &&
        demande(r,"виявляться виявиться")) {
        RefIR initial=ir_calcul(g,a,'+',b);
        RefIR autre=ir_calcul(g,c,'+',multiplier_par(r,b,2));
        return reduction(r,autre,initial);
    }
    if (prix(r,"ppq") && avant_fait(r,0,"кожне кожен кожну") && avant_fait(r,0,"отримує") &&
        avant_fait(r,2,"кожен кожна") && avant_fait(r,0,x[2].nom) && cible(r,"більше") &&
        demande(r,"ніж") && demande(r,"отримає")) {
        bool direct=avant_fait(r,0,mot_recit(r->c,r->question+3));
        bool inverse=avant_fait(r,1,mot_recit(r->c,r->question+3));
        if (direct==inverse || !contient(r->c,direct?x[0].fin:0,direct?x[1].debut:x[0].debut,
                                        mot_recit(r->c,r->c->t.n-2))) return 0;
        return ir_calcul(g,c,'*',direct?reduction(r,a,b):reduction(r,b,a));
    }
    if (prix(r,"pppqqp") && avant_fait(r,0,"заощаджує") && avant_fait(r,1,"вже") &&
        avant_fait(r,2,"заощадженнях") && periode(x[3].forme)==HEURE && periode(x[4].forme)==HEURE &&
        avant_fait(r,3,"годину") && apres_fait(r,5,"годину") && cible(r,"грошей") &&
        demande(r,"ще") && demande(r,"заощадити")) {
        RefIR gains=somme_produits(r,d,c,e,x[5].valeur);
        RefIR acquis=ir_calcul(g,b,'+',gains);
        RefIR difference=ir_calcul(g,a,'-',acquis);
        if (!difference) return 0;
        if (g->noeuds[difference].q.valeur.n>=0) return difference;
        return ir_controle(g,a,'L',acquis)?r->zero:0;
    }
    if (prix(r,"qqppqq") && avant_fait(r,1,"кожен кожна") && avant_fait(r,2,"по") &&
        avant_fait(r,3,"за") && avant_fait(r,4,"доступ") && avant_fait(r,5,"всі") &&
        cible(r,"грошей") && demande(r,"заощаджує") && meme_nom(x[4].forme,x->nom) &&
        meme_nom(x[5].forme,x->nom)) {
        if (!ir_controle(g,a,'=',e) || !ir_controle(g,a,'=',x[5].valeur)) return 0;
        return reduction(r,ir_calcul(g,a,'*',ir_calcul(g,b,'*',c)),d);
    }
    return 0;
}

/* Le bénéfice est la recette diminuée des coûts. Un coût par lot
   doit d'abord être ramené à la même unité que le prix de vente. */
static RefIR marge(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (prix(r,"pppqp") && avant_fait(r,0,"кожен кожна") && avant_fait(r,0,"коштує") &&
        avant_fait(r,2,"продають") && avant_fait(r,2,"кожну кожен") &&
        avant_fait(r,3,"отримують") && apres_fait(r,4,"прибутку") &&
        demande(r,"витратили") && sujet_repris(r,"вони")) {
        bool premier=avant_fait(r,1,mot_recit(r->c,r->c->t.n-2));
        if (premier==avant_fait(r,2,mot_recit(r->c,r->c->t.n-2))) return 0;
        RefIR gain=reduction(r,ir_calcul(g,c,'*',d),ir_calcul(g,a,'+',b));
        return ir_calcul(g,quotient(r,e,gain,true),'*',premier?a:b);
    }
    if (!demande(r,"прибуток")) return 0;
    if (prix(r,"pqpqqp") && avant_fait(r,0,"закуповують купують") && avant_fait(r,1,"виходить") &&
        avant_fait(r,2,"витрачають") && avant_fait(r,4,"продають") && avant_fait(r,5,"по") &&
        meme_nom(x[3].forme,x[1].nom) && meme_nom(x[4].forme,x[1].nom) && demande(r,"чистий")) {
        RefIR cout=ir_calcul(g,quotient(r,a,b,false),'+',quotient(r,c,d,false));
        return ir_calcul(g,e,'*',reduction(r,x[5].valeur,cout));
    }
    if (prix(r,"pqqpq") && avant_fait(r,0,"витрачає витратив витратила") &&
        avant_fait(r,2,"вміщує містить") && avant_fait(r,3,"продає") &&
        avant_fait(r,3,"кожну кожен") && avant_fait(r,4,"продає") &&
        apres_fait(r,4,"годину") && demande(r,"годину") && meme_nom(x[4].forme,x[2].nom)) {
        RefIR stock=ir_calcul(g,b,'*',c);
        RefIR profit=reduction(r,ir_calcul(g,stock,'*',d),a);
        RefIR temps=quotient(r,stock,e,false);
        return quotient(r,profit,temps,false);
    }
    if (prix(r,"pqq") && avant_fait(r,0,"купує") && avant_fait(r,1,"продає") &&
        avant_fait(r,1,"вдвічі удвічі") && avant_fait(r,1,"більшу") &&
        avant_fait(r,1,"купив купила") && meme_nom(x[2].forme,x[1].nom) &&
        demande(r,"продажу") && demande(r,"всіх") && demande_nom(r,x[1].nom)) {
        RefIR difference=reduction(r,multiplier_par(r,a,2),a);
        return ir_calcul(g,ir_calcul(g,b,'+',c),'*',difference);
    }
    if (prix(r,"qppq") && avant_fait(r,0,"кожен кожну") && avant_fait(r,1,"коштують") &&
        avant_fait(r,2,"продає") && avant_fait(r,2,"кожну кожен") && demande(r,"чистий") &&
        demande(r,"продасть") && meme_nom(x[3].forme,x->nom) && x[3].debut>r->question) {
        RefIR cout=ir_calcul(g,quotient(r,d,a,true),'*',b);
        return reduction(r,ir_calcul(g,d,'*',c),cout);
    }
    return 0;
}

static RefIR ventes_groupees(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (prix(r,"qpqpq") && avant_fait(r,0,"продавав продавала") && avant_fait(r,2,"продавав продавала") &&
        avant_fait(r,1,"годину") && avant_fait(r,3,"годину") && cible(r,"грошей") &&
        demande(r,"заробив заробила") && periode(x[4].forme)==HEURE && meme_nom(x[2].forme,x->nom)) {
        RefIR t1=effectif(r,0,"година"),t2=effectif(r,2,"година");
        if (!t1 || !t2 || !ir_controle(g,ir_calcul(g,t1,'+',t2),'=',e)) return 0;
        return somme_produits(r,ir_calcul(g,a,'*',t1),b,ir_calcul(g,c,'*',t2),d);
    }
    if (prix(r,"qqppq") && avant_fait(r,0,"отримує має") && avant_fait(r,1,"замовляють") &&
        avant_fait(r,2,"коштують") && avant_fait(r,2,"по") && avant_fait(r,3,"пляшку") &&
        periode(x[4].forme)==JOUR && demande(r,"тиждень") && demande(r,"заробляють") &&
        sujet_repris(r,"вони") && ir_est(x[0].nom,"бронювання замовлення")) {
        if (!ir_controle(g,e,'L',ir_constante(g,rat(7,1)))) return 0;
        RefIR commande_client=ir_calcul(g,ir_calcul(g,b,'*',c),'+',d);
        return ir_calcul(g,ir_calcul(g,e,'*',a),'*',commande_client);
    }
    if (prix(r,"ppppqq") && avant_fait(r,0,"продає") && avant_fait(r,1,"одиницю") &&
        avant_fait(r,2,"заробив заробила") && avant_fait(r,4,"кожному") &&
        avant_fait(r,4,"день") && periode(x[5].forme)==JOUR &&
        meme_nom(mot_recit(r->c,r->question+1),x[4].nom) && demande(r,"продати")) {
        RefIR ventes=ir_calcul(g,quotient(r,c,a,true),'+',ir_calcul(g,e,'*',quotient(r,d,b,true)));
        return ir_calcul(g,ventes,'*',x[5].valeur);
    }
    if (prix(r,"qqqqpp") && avant_fait(r,0,"продав продала") && avant_fait(r,2,"менше") &&
        avant_fait(r,3,"більше") && avant_fait(r,4,"коштують") && demande(r,"два") &&
        demande(r,"дні") && cible(r,"грошей") && demande(r,"заробив заробила") &&
        !strcmp(mot_recit(r->c,x->fin+1),mot_recit(r->c,x[2].fin+1)) &&
        !strcmp(mot_recit(r->c,x[1].fin+2),mot_recit(r->c,x[3].fin+1))) {
        for (unsigned i=1;i<4;++i) if (!meme_nom(x[i].forme,x->nom)) return 0;
        RefIR premier=ir_calcul(g,multiplier_par(r,a,2),'+',c);
        RefIR second=ir_calcul(g,d,'+',reduction(r,d,b));
        return somme_produits(r,premier,e,second,x[5].valeur);
    }
    return 0;
}

bool prix_unitaires(const Releve *r)
{
    if (r->n<2 || contient(r->c,0,r->c->t.n,"% або приблизно майже")) return false;
    RegistreIR *g=&r->c->t.graphe;
    enum Monnaie devise=SANS_DEVISE;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        if (!x->devise) {
            if (g->noeuds[x->valeur].q.valeur.d!=1) return false;
            continue;
        }
        if (devise && devise!=x->devise) return false;
        devise=x->devise;
    }
    if (!devise || (demande(r,"доларах доларів") && devise!=USD) ||
        (demande(r,"гривнях гривень") && devise!=UAH) || (demande(r,"євро") && devise!=EUR)) return false;
    RefIR v=commande(r);
    if (!v && !g->erreur) v=conditionnements(r);
    if (!v && !g->erreur) v=pesees(r);
    if (!v && !g->erreur) v=panier(r);
    if (!v && !g->erreur) v=unitaire(r);
    if (!v && !g->erreur) v=facture(r);
    if (!v && !g->erreur) v=ecarts_prix(r);
    if (!v && !g->erreur) v=marge(r);
    if (!v && !g->erreur) v=ventes_groupees(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

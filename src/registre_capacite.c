/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include "scene.h"
#include <string.h>

/* Acheter assez de lots exige le plafond. Former autant de lots
   complets que possible exige le plancher. Le contrôle porte aussi
   sur le voisin qui ferait échouer la contrainte. */
typedef enum { COMPLETS, SUFFISANTS } Choix;

static RefIR lots(const Releve *r, RefIR besoin, RefIR taille, Choix choix)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',besoin) || !ir_controle(g,r->zero,'<',taille)) return 0;
    Rat t=rat_div(g->noeuds[besoin].q.valeur,g->noeuds[taille].q.valeur);
    if (!t.d) return 0;
    int64_t n=t.n/t.d;
    if (choix==SUFFISANTS && t.n%t.d) ++n;
    RefIR k=ir_constante(g,rat(n,1));
    RefIR quantite=ir_calcul(g,k,'*',taille);
    if (choix==SUFFISANTS) {
        if (!ir_controle(g,besoin,'L',quantite)) return 0;
        if (!n) return k;
        RefIR avant=ir_calcul(g,k,'-',r->un);
        if (!ir_controle(g,ir_calcul(g,avant,'*',taille),'<',besoin)) return 0;
    } else {
        if (!ir_controle(g,quantite,'L',besoin)) return 0;
        RefIR apres=ir_calcul(g,k,'+',r->un);
        if (!ir_controle(g,besoin,'<',ir_calcul(g,apres,'*',taille))) return 0;
    }
    return k;
}

RefIR lots_complets(const Releve *r, RefIR besoin, RefIR taille)
{
    return lots(r,besoin,taille,COMPLETS);
}

RefIR lots_necessaires(const Releve *r, RefIR besoin, RefIR taille)
{
    return lots(r,besoin,taille,SUFFISANTS);
}

RefIR reste_positif(const Releve *r, RefIR x)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!x || g->erreur) return 0;
    if (g->noeuds[x].q.valeur.n<0)
        return ir_controle(g,x,'<',r->zero)?r->zero:0;
    return ir_controle(g,r->zero,'L',x)?x:0;
}

static bool meme_devise(const Releve *r, unsigned i, unsigned j)
{
    return r->faits[i].devise && r->faits[i].devise==r->faits[j].devise;
}

static bool entre(const Releve *r, unsigned i, const char *nom)
{
    unsigned debut=i?r->faits[i-1].fin:0;
    for (unsigned j=debut;j<r->faits[i].debut;++j)
        if (meme_nom(mot_recit(r->c,j),nom)) return true;
    return false;
}

/* Les contenants sont séparés par couleur ou par variété. Additionner
   les contenus avant l'arrondi permettrait de mélanger les groupes. */
static RefIR groupes_distincts(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *recit=r->c;
    if (r->n==4 && apres_fait(r,0,"ряді рядку") && apres_fait(r,1,"ряді рядку") &&
        demande(r,"рядів рядків") && avant_fait(r,2,"купує купив купила придбав придбала") &&
        meme_nom(x[1].forme,x[0].nom) && meme_nom(x[2].forme,x[0].nom) &&
        meme_nom(x[3].forme,x[0].nom)) {
        const char *p=mot_recit(recit,x[0].fin), *q=mot_recit(recit,x[1].fin);
        if (!descriptif(p) || !descriptif(q) || !strcmp(p,q)) return 0;
        RefIR somme=r->zero;
        for (unsigned i=2;i<4;++i) {
            const char *teinte=mot_recit(recit,x[i].fin);
            if ((strcmp(teinte,p) && strcmp(teinte,q)) ||
                (i==3 && !strcmp(teinte,mot_recit(recit,x[2].fin)))) return 0;
            RefIR capacite=x[!strcmp(teinte,q)].valeur;
            RefIR lignes=lots(r,x[i].valeur,capacite,SUFFISANTS);
            somme=ir_calcul(g,somme,'+',lignes);
        }
        return somme;
    }
    if (r->n==5 && avant_fait(r,0,"нарізана поділена розрізана") &&
        avant_fait(r,0,"піца") && avant_fait(r,1,"піца") &&
        meme_nom(x[1].forme,x[0].nom) && meme_nom(x[3].forme,x[0].nom) &&
        meme_nom(x[4].forme,x[0].nom) && avant_fait(r,3,"по") && avant_fait(r,4,"по") &&
        demande(r,"піц") && demande(r,"купити замовити")) {
        const char *variete=mot_recit(recit,x[4].fin+3);
        if (!*variete || !avant_fait(r,1,variete) || avant_fait(r,0,variete) ||
            !apres_fait(r,3,"піци") || !apres_fait(r,4,"піци")) return 0;
        RefIR somme=r->zero;
        for (unsigned i=0;i<2;++i) {
            RefIR total=ir_calcul(g,x[2].valeur,'*',x[3+i].valeur);
            RefIR pizzas=lots(r,total,x[i].valeur,SUFFISANTS);
            somme=ir_calcul(g,somme,'+',pizzas);
        }
        return somme;
    }
    return 0;
}

/* La demande, la capacité et la monnaie ont des rôles distincts. */
static RefIR transformations(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && avant_fait(r,0,"потребує потрібно") &&
        avant_fait(r,1,"приготувати зробити") && meme_nom(x[2].forme,x[1].nom) &&
        avant_fait(r,2,"кожен кожна") && avant_fait(r,2,"по") &&
        ir_est(x[3].forme,"гостей гостя") && demande_nom(r,x[0].nom) && demande(r,"десяток десятків")) {
        RefIR demandees=ir_calcul(g,c,'*',d);
        RefIR produit=ir_calcul(g,demandees,'*',a);
        RefIR dix=ir_constante(g,rat(10,1));
        return lots(r,produit,ir_calcul(g,b,'*',dix),SUFFISANTS);
    }
    if (r->n==4 && meme_devise(r,0,3) && avant_fait(r,1,"розподілених поділених") &&
        avant_fait(r,1,"між") && avant_fait(r,2,"купити придбати") &&
        avant_fait(r,3,"за") && demande(r,"кожній кожному") && demande_nom(r,x[2].nom)) {
        char lieu[64];
        if (!nom_vesum(x[1].forme,'i',lieu)) return 0;
        size_t n=strlen(lieu);
        if (n<4 || strncmp(lieu,mot_recit(r->c,r->c->t.n-2),n-2)) return 0;
        RefIR part=ir_calcul(g,a,'/',b);
        RefIR valeur=ir_calcul(g,part,'*',c);
        return lots(r,valeur,d,COMPLETS);
    }
    if (r->n==4 && avant_fait(r,0,"потребує потрібно") && avant_fait(r,1,"запрошеного") &&
        avant_fait(r,2,"приходить приходять") && avant_fait(r,2,"не") &&
        avant_fait(r,2,"запросила запросив") && avant_fait(r,3,"коштують") && x[3].devise &&
        entre(r,3,x[0].nom) && demande(r,"витратить заплатить") && sujet_repris(r,"він вона вони я ми ви витратить заробить заплатить") &&
        ir_controle(g,ir_calcul(g,a,'+',b),'=',r->un)) {
        RefIR presents=ir_calcul(g,a,'*',c);
        return ir_calcul(g,lots(r,presents,r->un,SUFFISANTS),'*',d);
    }
    if (r->n==5 && !strcmp(x[0].forme,"-") && !strcmp(x[1].forme,"%") &&
        avant_fait(r,1,"використати") && avant_fait(r,2,"нарізає розрізає") &&
        avant_fait(r,3,"кожної кожного") && avant_fait(r,4,"продає") &&
        entre(r,4,x[3].nom) && x[4].devise && demande(r,"заробить отримає") && sujet_repris(r,"він вона вони я ми ви витратить заробить заплатить")) {
        const char *adjectif=mot_recit(r->c,x[0].fin+1);
        if (!ir_est(adjectif,"футове футовий футову") || !ir_est(x[2].nom,"фут")) return 0;
        RefIR cent=ir_constante(g,rat(100,1));
        if (!ir_controle(g,b,'L',cent)) return 0;
        RefIR utilisable=ir_calcul(g,ir_calcul(g,a,'*',b),'/',cent);
        RefIR pieces=lots(r,utilisable,c,COMPLETS);
        RefIR produits=ir_calcul(g,pieces,'*',d);
        return ir_calcul(g,produits,'*',x[4].valeur);
    }
    return 0;
}

static RefIR reserve(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    if (avant_fait(r,0,"витримати вміщує") && avant_fait(r,0,"більше") &&
        avant_fait(r,1,"важить") && avant_fait(r,1,"кожна кожен кожне") &&
        avant_fait(r,2,"порожньої порожнього") && demande(r,"максимальна найбільша") &&
        meme_nom(x[1].forme,x[0].nom) && meme_nom(x[2].forme,x[0].nom)) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+3),'m',objet) || !entre(r,1,objet)) return 0;
        return lots(r,ir_calcul(g,a,'-',c),b,COMPLETS);
    }
    if (avant_fait(r,0,"вміщує") && ir_est(x[0].nom,"особа людина") &&
        ir_est(x[1].nom,"місце") && meme_nom(x[2].forme,x[1].nom) &&
        demande(r,"квитків") && demande(r,"порівну") && demande(r,"кожен кожна")) {
        char groupe[64];
        if (!nom_vesum(mot_recit(r->c,x[1].fin+2),'m',groupe) || !demande_nom(r,groupe)) return 0;
        RefIR places=ir_calcul(g,b,'+',c);
        return lots(r,ir_calcul(g,a,'-',places),b,COMPLETS);
    }
    if (ir_est(x[1].forme,"дні днів") && avant_fait(r,1,"протягом за") &&
        !strcmp(x[0].forme,"-") && ir_est(mot_recit(r->c,x[0].fin+1),"сторінкову сторінковий") &&
        ir_est(x[2].nom,"сторінка") && apres_fait(r,2,"день щодня") &&
        demande_nom(r,x[1].nom) && demande(r,"терміну строку")) {
        RefIR jours=lots(r,a,c,SUFFISANTS);
        return ir_calcul(g,b,'-',jours);
    }
    if (meme_devise(r,0,1) && avant_fait(r,1,"перевищить перевищувати") &&
        apres_fait(r,1,"за") && entre(r,2,x[2].nom) && sujet_repris(r,"він вона вони я ми ви витратить заробить заплатить") && demande(r,"пропустити") &&
        demande(r,"перш") && apres_fait(r,1,"всього загалом")) {
        RefIR requis=lots(r,a,b,SUFFISANTS);
        return ir_calcul(g,c,'-',requis);
    }
    if (meme_nom(x[2].forme,x[0].nom) && demande(r,"найменша мінімальна") &&
        demande_nom(r,x[1].nom) && avant_fait(r,1,"однакову") &&
        demande(r,"один одну") && x[1].debut>r->question && ir_est(x[0].nom,"година хвилина день")) {
        RefIR trajets=lots(r,c,a,COMPLETS);
        return lots(r,b,trajets,SUFFISANTS);
    }
    if (meme_nom(x[1].forme,x[0].nom) && avant_fait(r,1,"кожні") &&
        avant_fait(r,2,"першої першого") && apres_fait(r,2,"наступної наступного") &&
        (ir_unite(x[0].forme).dim.exposant[LONGUEUR_IR] || ir_est(x[0].nom,"фут")) && ir_est(x[2].nom,"секунда хвилина") &&
        demande_nom(r,x[2].nom) && demande(r,"всі усі")) {
        RefIR points=lots(r,a,b,COMPLETS);
        return ir_calcul(g,ir_calcul(g,points,'-',r->un),'*',c);
    }
    if (avant_fait(r,1,"щоразу") && avant_fait(r,1,"потрібно треба") &&
        meme_nom(x[0].forme,x[1].nom) && demande(r,"разів") &&
        demande(r,"потрібно треба") && avant_fait(r,2,"приготувати зробити")) {
        RefIR besoin=ir_calcul(g,b,'*',c);
        return lots(r,besoin,a,SUFFISANTS);
    }
    return 0;
}

/* Un conditionnement se rapporte soit à la demande du groupe, soit
   au poids du contenu. Le nombre de paquets est toujours entier. */
static RefIR paquets(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && avant_fait(r,1,"кожному кожній") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"упаковках пачках") && ir_est(x[2].nom,"штука") &&
        demande(r,"упаковок пачок") && demande(r,"цілі") && demande(r,"купити придбати") &&
        x[3].debut>r->question && !strcmp(x[1].forme,x[3].forme) &&
        !strcmp(mot_recit(r->c,x[1].fin+1),mot_recit(r->c,x[3].fin+1)) &&
        ir_controle(g,b,'=',d)) {
        RefIR quantite=ir_calcul(g,a,'*',b);
        return lots(r,quantite,c,SUFFISANTS);
    }
    if (r->n==4 && meme_nom(x[2].forme,x[0].nom) && avant_fait(r,0,"робить дає містить") &&
        avant_fait(r,2,"кожна кожен кожне") && entre(r,2,x[1].nom) &&
        x[3].devise && avant_fait(r,3,"продається коштує") &&
        sujet_repris(r,"він вона вони я ми ви витратить заробить заплатить") && demande(r,"витратить заплатить") && demande(r,mot_recit(r->c,x[2].fin+1))) {
        RefIR quantite=ir_calcul(g,b,'*',c);
        return ir_calcul(g,lots(r,quantite,a,SUFFISANTS),'*',d);
    }
    if (r->n==5 && avant_fait(r,0,"команді групі класі") && ir_est(x[0].nom,"гравець учень учасник") &&
        avant_fait(r,2,"кожен кожна") && entre(r,2,x[0].nom) && ir_est(x[2].forme,"гостей гостя") &&
        avant_fait(r,3,"розрахована розрахований") && ir_est(x[3].nom,"людина особа") &&
        ir_est(x[1].nom,"тренер учитель вчитель") && avant_fait(r,4,"коштує") && x[4].devise &&
        demande_nom(r,x[4].nom) && demande(r,"витратить заплатить")) {
        RefIR invites=ir_calcul(g,a,'*',c);
        RefIR membres=ir_calcul(g,a,'+',b);
        RefIR personnes=ir_calcul(g,membres,'+',invites);
        return ir_calcul(g,lots(r,personnes,d,SUFFISANTS),'*',x[4].valeur);
    }
    if (r->n==5 && apres_fait(r,0,"пожертвували передали принесли") &&
        avant_fait(r,1,"по") && apres_fait(r,1,"кожен кожна") &&
        avant_fait(r,2,"вже також") && meme_nom(x[2].forme,x[1].nom) &&
        avant_fait(r,3,"вмістити помістити") && meme_nom(x[3].forme,x[1].nom) &&
        avant_fait(r,4,"вже") && demande_nom(r,x[4].nom) && demande(r,"нових додаткових")) {
        RefIR apports=ir_calcul(g,a,'*',b);
        RefIR besoin=ir_calcul(g,apports,'+',c);
        RefIR quantite=lots(r,besoin,d,SUFFISANTS);
        return reste_positif(r,ir_calcul(g,quantite,'-',x[4].valeur));
    }
    if (r->n==5 && avant_fait(r,1,"групи") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"кожна кожен") && avant_fait(r,2,"важить") &&
        avant_fait(r,3,"важить") && entre(r,3,x[0].nom) && meme_nom(x[3].forme,x[2].nom) &&
        meme_nom(x[4].forme,x[2].nom) && demande(r,"вага маса") && demande_nom(r,x[0].nom) &&
        demande(r,"одному одній") && x[4].debut>r->question) {
        RefIR quantite=lots(r,a,b,SUFFISANTS);
        RefIR tare=ir_calcul(g,quantite,'*',c);
        RefIR contenu=ir_calcul(g,a,'*',d);
        return ir_calcul(g,ir_calcul(g,tare,'+',contenu),'/',x[4].valeur);
    }
    return 0;
}

/* Un coût fixe, une réserve ou un acompte n'est décompté qu'une fois. */
static RefIR depenses(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && avant_fait(r,0,"нижче") && avant_fait(r,1,"підвищує") &&
        avant_fait(r,1,"кожне кожен кожна") && avant_fait(r,2,"вдень") &&
        avant_fait(r,3,"вночі") && apres_fait(r,3,"холодніше") &&
        demande(r,"спалити") && demande(r,"дров") && avant_fait(r,1,"дрово дрова") &&
        ir_est(x[0].nom,"градус") && meme_nom(x[1].forme,x[0].nom) &&
        meme_nom(x[2].forme,x[0].nom) && meme_nom(x[3].forme,x[0].nom)) {
        RefIR nuit=ir_calcul(g,c,'-',d);
        RefIR manque=reste_positif(r,ir_calcul(g,a,'-',nuit));
        return lots(r,manque,b,SUFFISANTS);
    }
    if (r->n==4 && ir_est(x[0].nom,"рік") && meme_nom(x[1].forme,x[0].nom) &&
        avant_fait(r,0,"двох") && avant_fait(r,0,"народження") && avant_fait(r,1,"інший інша") &&
        apres_fait(r,1,"молодший молодша старший старша") && apres_fait(r,1,"упаковка пачка") &&
        ir_est(x[2].nom,"свічка") && x[3].devise && apres_fait(r,2,"коштує") &&
        sujet_repris(r,"він вона вони я ми ви витратить заробить заплатить") && demande_nom(r,x[2].nom) && demande(r,"витратить заплатить")) {
        char op=apres_fait(r,1,"молодший молодша")?'-':'+';
        RefIR age=ir_calcul(g,a,op,b);
        if (!ir_controle(g,r->zero,'L',age)) return 0;
        RefIR somme=ir_calcul(g,a,'+',age);
        return ir_calcul(g,lots(r,somme,c,SUFFISANTS),'*',d);
    }
    if (r->n==5 && avant_fait(r,1,"кожен кожна кожне") && entre(r,1,x[0].nom) &&
        avant_fait(r,1,"ціну вартість") && avant_fait(r,2,"додатково") &&
        avant_fait(r,3,"аванс") && avant_fait(r,4,"заробляє отримує") &&
        apres_fait(r,4,"годину") && demande(r,"годин") && demande(r,"працювати") &&
        meme_devise(r,1,2) && meme_devise(r,1,3) && meme_devise(r,1,4)) {
        RefIR prix=ir_calcul(g,a,'*',b);
        RefIR net=ir_calcul(g,ir_calcul(g,prix,'+',c),'-',d);
        return lots(r,reste_positif(r,net),x[4].valeur,SUFFISANTS);
    }
    if (r->n==5 && apres_fait(r,0,"щотижня") && ir_est(x[1].nom,"тиждень") &&
        avant_fait(r,2,"себе") && avant_fait(r,2,"купив купила") &&
        apres_fait(r,2,"по") && apres_fait(r,3,"штуку") && avant_fait(r,4,"коштують") &&
        apres_fait(r,4,"штуку") && demande(r,"купити придбати") &&
        meme_devise(r,0,3) && meme_devise(r,0,4)) {
        char objet[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',objet) || !entre(r,4,objet)) return 0;
        RefIR argent=ir_calcul(g,a,'*',b);
        RefIR personnes=ir_calcul(g,c,'+',r->un);
        RefIR frais=ir_calcul(g,personnes,'*',d);
        return lots(r,ir_calcul(g,argent,'-',frais),x[4].valeur,COMPLETS);
    }
    if (r->n==7 && avant_fait(r,0,"заробляв заробляла") && apres_fait(r,0,"годину") &&
        ir_est(x[1].nom,"година") && avant_fait(r,2,"витрачає") && avant_fait(r,3,"внести") &&
        x[4].debut>r->question && avant_fait(r,4,"по") && avant_fait(r,5,"купить") &&
        avant_fait(r,6,"коштують") && apres_fait(r,5,"по") && demande(r,"купити") &&
        demande(r,"кожен кожна") && x[4].debut==r->question+3 &&
        nom_vesum(mot_recit(r->c,r->question+1),'m',NULL) &&
        meme_devise(r,0,2) && meme_devise(r,0,3) && meme_devise(r,0,4) && meme_devise(r,0,6)) {
        RefIR argent=ir_calcul(g,a,'*',b);
        RefIR fixes=ir_calcul(g,c,'+',d);
        RefIR achat=ir_calcul(g,x[5].valeur,'*',x[6].valeur);
        RefIR total=ir_calcul(g,fixes,'+',achat);
        return lots(r,ir_calcul(g,argent,'-',total),x[4].valeur,COMPLETS);
    }
    return 0;
}

static RefIR deux_quantites(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur;
    if (meme_devise(r,0,1) && avant_fait(r,0,"купив купила") &&
        avant_fait(r,1,"загалом всього") && avant_fait(r,1,"заплатив заплатила") &&
        demande(r,"додаткових") && demande(r,"купити") && demande(r,"не") &&
        x[0].debut>=3 && !strcmp(mot_recit(r->c,x[0].debut-1),"$") &&
        !strcmp(mot_recit(r->c,r->question+2),mot_recit(r->c,x[0].debut-3)) &&
        demande(r,mot_recit(r->c,x[0].fin+1))) {
        return lots(r,ir_calcul(g,b,'-',a),a,COMPLETS);
    }
    if (avant_fait(r,0,"вдвічі удвічі") && avant_fait(r,0,"більше") &&
        apres_fait(r,0,"день щодня") && apres_fait(r,0,"одна один") &&
        apres_fait(r,0,"дати виробляє") && apres_fait(r,1,"тиждень щотижня") &&
        meme_nom(x[1].forme,x[0].nom) && demande(r,"потрібно треба")) {
        char source[64];
        if (!nom_vesum(mot_recit(r->c,r->question+1),'m',source) || !entre(r,1,source)) return 0;
        RefIR autre=ir_calcul(g,a,'/',ir_constante(g,rat(2,1)));
        RefIR somme=ir_calcul(g,a,'+',autre);
        RefIR semaine=ir_calcul(g,somme,'*',ir_constante(g,rat(7,1)));
        return lots(r,semaine,b,SUFFISANTS);
    }
    return 0;
}

/* Le client demande une somme. Chaque unité de facturation doit
   se rattacher à une quantité de matière ou de temps explicite. */
static RefIR facturer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && avant_fait(r,0,"стягує бере") && avant_fait(r,1,"плюс") &&
        meme_devise(r,0,1) && meme_devise(r,0,3) && ir_est(x[2].nom,"година") &&
        apres_fait(r,1,"годину") && apres_fait(r,1,"частину") && apres_fait(r,1,"плюс") &&
        apres_fait(r,3,"деталі матеріали") && ir_est(mot_recit(r->c,r->question+1),"стягнула стягнув взяв взяла")) {
        RefIR duree=lots(r,c,r->un,SUFFISANTS);
        RefIR travail=ir_calcul(g,duree,'*',b);
        return ir_calcul(g,ir_calcul(g,a,'+',travail),'+',d);
    }
    if (r->n==4 && ir_est(x[0].nom,"коробка ящик") && ir_est(x[2].nom,"шматочок шматок") &&
        avant_fait(r,2,"розтопивши використовуючи") && avant_fait(r,3,"продавати продати") &&
        apres_fait(r,3,"кожен кожна") && x[3].devise && demande(r,"грошей") && demande(r,"заробити")) {
        char objet[64];
        if (!nom_vesum(x[1].forme,'i',objet) || !entre(r,3,objet)) return 0;
        RefIR matiere=ir_calcul(g,a,'*',b);
        return ir_calcul(g,lots(r,matiere,c,COMPLETS),'*',d);
    }
    if (r->n==6 && avant_fait(r,0,"кожен кожна") && avant_fait(r,0,"по") &&
        avant_fait(r,1,"розрахований розрахована") && ir_est(x[1].nom,"людина") &&
        meme_nom(x[2].forme,x[1].nom) && meme_nom(x[5].forme,x[1].nom) &&
        avant_fait(r,3,"коштує") && apres_fait(r,3,"фунт") && apres_fait(r,4,"фунт") &&
        ir_est(x[0].forme,"фунт фунту фунта фунтів") && meme_devise(r,3,4) &&
        demande(r,"грошей") && demande(r,"достатньо") && x[5].debut>r->question &&
        ir_controle(g,c,'=',x[5].valeur)) {
        RefIR nombre=lots(r,c,b,SUFFISANTS);
        RefIR poids=ir_calcul(g,nombre,'*',a);
        RefIR prix=ir_calcul(g,d,'+',x[4].valeur);
        return ir_calcul(g,poids,'*',prix);
    }
    if (r->n==4 && descriptif(mot_recit(r->c,r->question+1)) &&
        meme_nom(mot_recit(r->c,r->question+2),x[0].nom) && demande(r,"зробити виготовити") &&
        avant_fait(r,1,"вагою") && avant_fait(r,1,"по") && apres_fait(r,1,"кожен кожна") &&
        avant_fait(r,2,"одній одному") && entre(r,2,x[1].nom) && avant_fait(r,2,"міститься містяться") &&
        avant_fait(r,3,"покладе помістить") && avant_fait(r,3,"по") && x[3].debut>r->question &&
        demande(r,"кожен кожна")) {
        RefIR poids=ir_calcul(g,a,'*',b);
        RefIR objets=ir_calcul(g,poids,'*',c);
        return lots(r,objets,d,COMPLETS);
    }
    return 0;
}

bool capacite_discrete(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR resultat=0;
    if (r->n==4 || r->n==6) resultat=facturer(r);
    if (!resultat && contient(r->c,0,r->c->t.n,"або")) return false;
    if (r->n==2) resultat=deux_quantites(r);
    if (r->n==3) resultat=reserve(r);
    if (!resultat && !g->erreur && (r->n==4 || r->n==5)) resultat=paquets(r);
    if (!resultat && !g->erreur && (r->n==4 || r->n==5)) resultat=groupes_distincts(r);
    if (!resultat && !g->erreur && (r->n==4 || r->n==5)) resultat=transformations(r);
    if (!resultat && !g->erreur && (r->n==4 || r->n==5 || r->n==7)) resultat=depenses(r);
    if (!resultat || !ir_controle(g,r->zero,'L',resultat)) return false;
    r->c->t.cible=resultat;
    return true;
}

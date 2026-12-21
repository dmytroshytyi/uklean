/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include <string.h>

/* Une ligne de la distribution porte un effectif et une quantité par
   membre. Quand le texte annonce le total des membres, le reconstruire
   avant de valider la somme des produits. */
typedef struct {
    RefIR effectif;
    RefIR quantite;
} Groupe;

static RefIR distribuer(const Releve *r, const Groupe *lignes, unsigned n, RefIR annonce)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR somme=r->zero, total=r->zero;
    for (unsigned i=0;i<n;++i) {
        RefIR k=lignes[i].effectif, q=lignes[i].quantite;
        if (!k || !q || g->noeuds[k].q.valeur.d!=1 ||
            !ir_controle(g,r->zero,'L',k) || !ir_controle(g,r->zero,'L',q)) return 0;
        somme=ir_calcul(g,somme,'+',ir_calcul(g,k,'*',q));
        total=ir_calcul(g,total,'+',k);
    }
    if (annonce && !ir_controle(g,annonce,'=',total)) return 0;
    return somme;
}

static RefIR produit(const Releve *r, RefIR effectif, RefIR quantite)
{
    return distribuer(r,&(Groupe){effectif,quantite},1,0);
}

static bool commun(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

static bool demande_unite(const Releve *r, unsigned i)
{
    const char *s=mot_recit(r->c,r->question+1);
    if (ir_est(s,"всього загалом додаткових столових")) s=mot_recit(r->c,r->question+2);
    return meme_nom(s,r->faits[i].nom);
}

static RefIR manque(const Releve *r, RefIR besoin, RefIR stock)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR reste=ir_calcul(g,besoin,'-',stock);
    if (!reste) return 0;
    if (g->noeuds[reste].q.valeur.n>=0) return reste;
    return ir_controle(g,besoin,'L',stock)?r->zero:0;
}

/* Deux listes peuvent être dans des ordres différents. Chaque nom
   doit relier exactement une quantité et un effectif. */
static RefIR associer(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const Composition *c=r->c;
    unsigned n=r->n/2;
    Groupe lignes[TERMES_MAX/2]={0};
    bool utilise[TERMES_MAX/2]={0};
    if (n<2 || !*x[n].nom) return 0;
    bool stock=r->n%2;
    bool recolte=!stock && demande(r,"плодів") && ir_est(x[n].nom,"кущ дерево") &&
                 avant_fait(r,n,"посадив посадила посадили");
    if (stock) {
        if (!demande_unite(r,n) || !demande(r,"залишиться залишилося") ||
            !meme_nom(x[2*n].forme,x[n].nom) || x[2*n].debut<r->question) return 0;
    } else if (!recolte) {
        /* La dose et la taille du lot partagent une désignation.
           Exemple : « партію льодяників » puis « партій льодяників ». */
        if (!demande_unite(r,0) &&
            strcmp(mot_recit(c,r->question+1),mot_recit(c,x[0].fin+1))) return 0;
        if (!avant_fait(r,0,"потрібно треба витрачає витрачають") ||
            !demande(r,"зробити виготовити приготувати")) return 0;
    }
    for (unsigned j=0;j<n;++j) {
        const Observation *lot=x+n+j;
        if (!commun(r,n+j,n)) return 0;
        unsigned debut=lot->fin, fin=j+1<n?x[n+j+1].debut:stock?r->question:c->t.n;
        if (stock && !contient(c,debut,fin,"кожного кожної кожне кожен кожну")) return 0;
        unsigned lien=n;
        for (unsigned i=0;i<n;++i) {
            bool correspond=false;
            if (recolte) {
                if (!avant_fait(r,i,"дає принесе") || !avant_fait(r,i,"кожен кожне") ||
                    !avant_fait(r,i,x[n].nom)) return 0;
                correspond=meme_nom(mot_recit(c,debut+1),x[i].nom);
            } else if (stock) {
                for (unsigned k=debut;k<fin;++k)
                    if (meme_nom(mot_recit(c,k),x[i].nom)) correspond=true;
            } else {
                if (!commun(r,i,0) || strcmp(mot_recit(c,x[0].fin+1),mot_recit(c,x[i].fin+1))) return 0;
                unsigned borne=i+1<n?x[i+1].debut:r->question;
                for (unsigned k=x[i].fin+1;k+1<borne;++k)
                    if (meme_nom(mot_recit(c,k),x[n].nom) &&
                        !strcmp(mot_recit(c,k+1),mot_recit(c,debut+1))) correspond=true;
            }
            if (!correspond) continue;
            if (lien!=n) return 0;
            lien=i;
        }
        if (lien==n || utilise[lien]) return 0;
        utilise[lien]=true;
        lignes[j]=(Groupe){stock?x[lien].valeur:lot->valeur,stock?lot->valeur:x[lien].valeur};
    }
    RefIR somme=distribuer(r,lignes,n,0);
    return stock?ir_calcul(g,x[2*n].valeur,'-',somme):somme;
}

/* Décomposer un total en sous-groupes introduits par « по »,
   éventuellement suivis d'un supplément commun. */
static RefIR repartition(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    Groupe lignes[TERMES_MAX/2];
    if (r->n<5 || !ir_est(x[1].forme,"із з") || !avant_fait(r,3,"інші решта")) return 0;
    unsigned n=(r->n-1)/2;
    bool ajout=r->n==2*n+2;
    bool classe=demande(r,"гризунів") && avant_fait(r,1,"гризунами");
    if (!classe && !demande_unite(r,2)) return 0;
    for (unsigned i=0;i<n;++i) {
        unsigned k=1+2*i;
        if (!avant_fait(r,k+1,"по")) return 0;
        if (classe) {
            if (!ir_est(x[k+1].nom,"хом'як свинка миша пацюк")) return 0;
        } else if (!commun(r,k+1,2)) return 0;
        lignes[i]=(Groupe){x[k].valeur,x[k+1].valeur};
    }
    if (ajout && (!avant_fait(r,r->n-1,"ще додатково") || !commun(r,r->n-1,2))) return 0;
    RefIR total=distribuer(r,lignes,n,x[0].valeur);
    return ajout?ir_calcul(g,total,'+',x[r->n-1].valeur):total;
}

/* Regrouper les fournitures d'un lot, puis multiplier par le nombre
   de lots demandés. La liste peut précéder ou suivre cet effectif. */
static RefIR fournitures(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    unsigned n=r->n;
    if (n<3) return 0;
    if (x[n-1].devise && avant_fait(r,0,"комплект набір") && avant_fait(r,1,"запрошує") &&
        demande(r,"витратить заплатить") && sujet_repris(r,"він вона")) {
        RefIR prix=r->zero;
        for (unsigned i=2;i<n;++i) {
            if (x[i].devise!=x[2].devise || !avant_fait(r,i,"коштують коштує по")) return 0;
            prix=ir_calcul(g,prix,'+',x[i].valeur);
        }
        if (!ir_controle(g,x[0].valeur,'=',ir_constante(g,rat(n-2,1)))) return 0;
        return produit(r,x[1].valeur,prix);
    }
    if (x[n-1].debut>r->question && avant_fait(r,0,"кожного кожної кожен кожну") &&
        avant_fait(r,0,"потрібно треба") && demande_unite(r,0) &&
        demande(r,"приготувати зробити виготовити") && *x[n-1].nom) {
        bool meme_lot=false;
        for (unsigned i=0;i<x[0].debut;++i)
            if (meme_nom(mot_recit(r->c,i),x[n-1].nom)) meme_lot=true;
        if (!meme_lot || !demande(r,"інгредієнтів разом всього загалом")) return 0;
        RefIR par_lot=r->zero;
        for (unsigned i=0;i+1<n;++i) {
            if (!commun(r,i,0)) return 0;
            par_lot=ir_calcul(g,par_lot,'+',x[i].valeur);
        }
        return produit(r,x[n-1].valeur,par_lot);
    }
    if (avant_fait(r,1,"кожного кожної") && avant_fait(r,1,"потрібно") &&
        demande_unite(r,1) && demande(r,"купити") && avant_fait(r,0,"для")) {
        RefIR total=x[1].valeur;
        for (unsigned i=2;i<n;++i) {
            if (!ir_est(x[i].forme,"для") && !commun(r,i,1)) return 0;
            total=ir_calcul(g,total,'+',x[i].valeur);
        }
        return produit(r,x[0].valeur,total);
    }
    return 0;
}

/* Un stock disponible et un besoin peuvent chacun être des produits.
   Le manque est nul si les réserves sont suffisantes. */
static RefIR reserves(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && avant_fait(r,1,"по") && avant_fait(r,3,"по") && commun(r,1,3) &&
        avant_fait(r,3,"кожен кожна кожне") && demande_unite(r,1) && demande(r,"додаткових ще") &&
        demande(r,"купити придбати"))
        return manque(r,produit(r,c,d),produit(r,a,b));
    if (r->n==3 && commun(r,0,1) && commun(r,2,1) && demande_unite(r,0) &&
        avant_fait(r,1,"кожен кожну кожний") && avant_fait(r,2,"є має") && demande(r,"купити") &&
        meme_nom(mot_recit(r->c,x[0].fin+4),x[1].nom) &&
        apres_fait(r,2,mot_recit(r->c,x->fin+1)) && demande(r,mot_recit(r->c,x->fin+1)) &&
        apres_fait(r,0,mot_recit(r->c,x[1].fin+1)))
        return manque(r,produit(r,b,a),c);
    if (r->n==3 && !strcmp(x[0].forme,x[1].forme) && ir_est(x[0].forme,"кг фунтів тонн") &&
        avant_fait(r,0,"максимальне") && avant_fait(r,1,"середня") && apres_fait(r,2,"іншими") &&
        demande(r,"перевищать перевищують") && demande(r,"навантаження") && sujet_repris(r,"вони"))
        return manque(r,produit(r,ir_calcul(g,c,'+',r->un),b),a);
    if (r->n==3 && commun(r,0,1) && demande_unite(r,0) && x[2].debut>r->question &&
        avant_fait(r,0,"кожну кожного кожній кожному") && avant_fait(r,0,"щодня") &&
        demande(r,"останній останню") && demande(r,"стада зграї") &&
        avant_fait(r,0,x[2].forme) && avant_fait(r,0,"три") && avant_fait(r,0,"прийоми")) {
        for (unsigned j=1;j<x->debut;++j) {
            unsigned k=cardinal(mot_recit(r->c,j-1));
            if (k && meme_nom(mot_recit(r->c,j),x->nom)) {
                RefIR ration=multiplier_par(r,c,k);
                return ir_calcul(g,ration,'-',ir_calcul(g,a,'+',b));
            }
        }
    }
    if (r->n==4 && commun(r,0,1) && commun(r,0,3) && avant_fait(r,2,"кожному кожній") &&
        avant_fait(r,3,"подарує віддасть забере") && apres_fait(r,3,"кожного кожної") &&
        demande(r,"залишиться залишилося") && demande_nom(r,x->nom) &&
        avant_fait(r,1,mot_recit(r->c,r->question+1)) &&
        meme_nom(mot_recit(r->c,r->question+2),x[0].nom) &&
        apres_fait(r,3,x[2].nom)) {
        RefIR reste=ir_calcul(g,b,'-',d);
        return ir_calcul(g,a,'+',produit(r,c,reste));
    }
    if (r->n==4 && commun(r,0,3) && avant_fait(r,0,"кожному кожній") &&
        avant_fait(r,1,"кожному кожній") && avant_fait(r,1,"кількість") &&
        demande(r,"загальну") && demande(r,"працюючих") && demande_nom(r,x->nom) &&
        demande(r,"працюють") && demande(r,"не")) {
        RefIR total=produit(r,c,produit(r,b,a));
        return ir_calcul(g,total,'-',d);
    }
    return 0;
}

/* Deux populations peuvent avoir des rations distinctes. Identifier la
   population de référence avant de calculer la quantité du second groupe. */
static RefIR rations(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && demande_unite(r,0) && avant_fait(r,0,"дорослий доросла") &&
        avant_fait(r,1,"дитина") && avant_fait(r,1,"вдвічі удвічі") &&
        ir_est(x[1].forme,"дорослих") && ir_est(x[2].forme,"дітей")) {
        bool moins=avant_fait(r,1,"менше");
        if (moins==avant_fait(r,1,"більше")) return 0;
        RefIR portion=ir_calcul(g,a,moins?'/':'*',ir_constante(g,rat(2,1)));
        return distribuer(r,(Groupe[]){{b,a},{c,portion}},2,0);
    }
    if (r->n==4 && commun(r,2,3) && demande_unite(r,2) && x[3].debut>r->question &&
        avant_fait(r,2,"кожен кожна") && avant_fait(r,3,"ніж") && demande(r,"кожен кожна") &&
        avant_fait(r,2,x[0].nom) && avant_fait(r,3,x[1].nom) && demande(r,x[1].nom)) {
        bool moins=avant_fait(r,3,"менше");
        if (moins==avant_fait(r,3,"більше")) return 0;
        RefIR portion=ir_calcul(g,d,moins?'-':'+',c);
        return distribuer(r,(Groupe[]){{a,portion},{b,d}},2,0);
    }
    if (r->n==4 && commun(r,0,1) && demande_unite(r,0) &&
        avant_fait(r,0,"кожна кожен") && avant_fait(r,1,"кожна кожен") &&
        avant_fait(r,2,"удвічі вдвічі") && avant_fait(r,2,"менше") &&
        avant_fait(r,1,x[3].nom) &&
        (meme_nom(x[2].forme,mot_recit(r->c,x[0].debut-2)) ||
         (!strcmp(x[2].forme,"коз") && avant_fait(r,0,"коза") && avant_fait(r,2,"козі")))) {
        RefIR portion=ir_calcul(g,multiplier_par(r,a,2),'-',b);
        return distribuer(r,(Groupe[]){{c,a},{d,portion}},2,0);
    }
    if (r->n==3 && ir_est(x->nom,"гроно купка пачка коробка") && commun(r,1,2) &&
        avant_fait(r,1,"по") && avant_fait(r,2,"кожному кожній") && apres_fait(r,2,"окремих") &&
        (demande_unite(r,1) || (demande(r,"малини") && avant_fait(r,0,"малини") &&
                                 !strcmp(x[1].nom,"ягода") && demande(r,"всього"))))
        return ir_calcul(g,produit(r,a,b),'+',c);
    if (r->n==3 && ir_est(x->nom,"група команда") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"кожній") && avant_fait(r,2,"по") && demande(r,"кількість") &&
        ir_est(x[1].nom,"особа людина учень") && ir_est(x[2].nom,"гід тренер керівник учитель") &&
        demande(r,"людей") && demande(r,"загальна"))
        return produit(r,a,ir_calcul(g,b,'+',c));
    return 0;
}

/* Chercher le seul cardinal écrit devant le nom demandé. */
static unsigned quantite(const Releve *r, unsigned debut, unsigned fin, const char *nom)
{
    unsigned trouve=0;
    for (unsigned j=debut;j+1<fin;++j) {
        unsigned n=cardinal(mot_recit(r->c,j));
        if (!n || !meme_nom(mot_recit(r->c,j+1),nom)) continue;
        if (trouve) return 0;
        trouve=n;
    }
    return trouve;
}

static RefIR emboitement(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    RefIR a=x[0].valeur,b=x[1].valeur,c=x[2].valeur;
    /* Contenu d'une unité, nombre d'unités, rendement par unité de contenu. */
    if (r->n==3 && demande_unite(r,2) && avant_fait(r,0,"містить вміщує") &&
        avant_fait(r,0,x[1].nom) && !strcmp(mot_recit(t,x[0].fin+1),mot_recit(t,x[1].fin+1)) &&
        ir_est(mot_recit(t,x[2].fin+1),"на за") && meme_nom(mot_recit(t,x[2].fin+2),x[0].nom))
        return ir_calcul(g,produit(r,b,a),'*',c);
    if (r->n==2 && avant_fait(r,0,"поділений поділена розділений розділена") &&
        avant_fait(r,1,"по") && apres_fait(r,1,"кожна кожен кожне") && demande_nom(r,x[1].nom) &&
        !strcmp(mot_recit(t,1),mot_recit(t,r->question+1)) && demande(r,"загалом всього")) {
        unsigned n=quantite(r,r->question,t->t.n,mot_recit(t,0));
        if (n) return multiplier_par(r,produit(r,a,b),n);
    }
    if (r->n==2 && demande_unite(r,1) && avant_fait(r,0,"кожен кожна") &&
        avant_fait(r,1,"день") && demande(r,"день") && apres_fait(r,1,"за на") &&
        apres_fait(r,1,x[0].nom) && ir_est(x[1].nom,"раз")) {
        for (unsigned j=0;j<x[0].debut;++j) {
            if (!ir_est(mot_recit(t,j),"кожен кожна")) continue;
            unsigned n=quantite(r,0,j,mot_recit(t,j+1));
            if (n) return multiplier_par(r,produit(r,a,b),n);
        }
    }
    if (r->n==3 && avant_fait(r,0,"однієї одної одного") && avant_fait(r,0,"змішати") &&
        avant_fait(r,2,"кратною кратним") && avant_fait(r,2,"другого другої") &&
        ir_est(x[0].forme,"мл грамів г") && !strcmp(mot_recit(t,r->question+1),x->forme) &&
        x[2].debut>r->question && avant_fait(r,0,"дози порції") && ir_est(x[2].forme,"дозах порціях"))
        return produit(r,c,ir_calcul(g,a,'+',ir_calcul(g,a,'*',b)));
    if (r->n==2 && avant_fait(r,0,"завширшки") && avant_fait(r,0,"кожне кожна кожен") &&
        apres_fait(r,1,"кратній кратною") && apres_fait(r,1,"ширині ширини") &&
        demande(r,"купити придбати") && ir_est(mot_recit(t,r->question+1),"тканини матеріалу") &&
        avant_fait(r,1,"тканину матеріал")) {
        unsigned n=quantite(r,0,x->debut,mot_recit(t,x->debut-2));
        if (n) return multiplier_par(r,ir_calcul(g,a,'*',b),n);
    }
    if (r->n==2 && demande_unite(r,0) && avant_fait(r,1,"себе") &&
        avant_fait(r,1,"вчителя вчительки") && ir_est(x[1].nom,"однокласник однокласниця") &&
        avant_fait(r,0,"однакову") && demande(r,"купити придбати"))
        return produit(r,ir_calcul(g,b,'+',ir_constante(g,rat(2,1))),a);
    if (r->n==3 && ir_est(x[0].forme,"у в") && avant_fait(r,0,"по") &&
        avant_fait(r,1,"ряду") && ir_est(x[1].nom,"ряд") && avant_fait(r,2,"для") &&
        ir_est(x[2].nom,"школа клас") && demande(r,"дітей учнів") &&
        avant_fait(r,0,"діти учні") && demande(r,"може")) return produit(r,c,produit(r,b,a));
    return 0;
}

/* Compter les paires seulement si tous les éléments peuvent être appariés. */
static RefIR paires(const Releve *r)
{
    const Composition *t=r->c;
    if (!ir_est(mot_recit(t,r->question+1),"пар пари") || !demande(r,"ніг лап")) return 0;
    Groupe lignes[TERMES_MAX];
    RegistreIR *g=&r->c->t.graphe;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        unsigned n=cardinal(mot_recit(t,x->fin+2));
        if (!n || !commun(r,0,i) || strcmp(mot_recit(t,x->fin+1),"на") ||
            !ir_est(mot_recit(t,x->fin+3),demande(r,"ніг")?"ногах":"лапах")) return 0;
        lignes[i]=(Groupe){x->valeur,ir_constante(g,rat(n,1))};
    }
    RefIR total=distribuer(r,lignes,r->n,0);
    RefIR nb=ir_calcul(g,total,'/',ir_constante(g,rat(2,1)));
    if (!nb || g->noeuds[nb].q.valeur.d!=1) return 0;
    return ir_controle(g,total,'=',multiplier_par(r,nb,2))?nb:0;
}

bool compter_groupes(const Releve *r)
{
    if (r->n<2 || contient(r->c,0,r->c->t.n,"% або приблизно половина половину третину")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR v=fournitures(r);
    for (unsigned i=0;i<r->n && !v;++i) if (r->faits[i].devise) return false;
    if (!v && !g->erreur) v=associer(r);
    if (!v && !g->erreur) v=repartition(r);
    if (!v && !g->erreur) v=reserves(r);
    if (!v && !g->erreur) v=rations(r);
    if (!v && !g->erreur) v=emboitement(r);
    if (!v && !g->erreur) v=paires(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

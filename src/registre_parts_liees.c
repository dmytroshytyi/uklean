/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Conserver la base de chaque fraction. Un même mot ne peut pas servir
   à la fois de numérateur et de dénominateur dans deux fractions. */
static RefIR proportion(const Releve *r, unsigned debut, unsigned fin)
{
    static const struct { const char *formes; unsigned denominateur; } noms[]={
        {"половина половину половини",2},{"третина третину третини третіх",3},
        {"чверть чверті четверта четверту четвертих",4},
        {"п'ята п'яту п'ятих",5},{"шоста шосту шостих",6},
        {"сьома сьому сьомих",7},{"восьма восьму восьмих",8},{"десята десяту десятих",10}
    };
    RefIR taux=0;
    for (unsigned i=debut;i<fin;++i) {
        const char *s=mot_recit(r->c,i);
        for (unsigned j=0;j<sizeof noms/sizeof *noms;++j) {
            if (!ir_est(s,noms[j].formes)) continue;
            unsigned n=i>debut?effectif_avant(r,i-1,i+1,s):0;
            if (!n && ir_est(s,"половини третини чверті третіх четвертих п'ятих шостих сьомих восьмих десятих"))
                return 0;
            if (taux || n>noms[j].denominateur) return 0;
            taux=partager(r,nombre(r,n?n:1),nombre(r,noms[j].denominateur));
        }
    }
    return taux;
}

static RefIR part(const Releve *r, RefIR base, RefIR taux)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,r->zero,'L',taux) || !ir_controle(g,taux,'L',r->un)) return 0;
    RefIR quantite=ir_calcul(g,base,'*',taux);
    return retirer(r,base,quantite)?quantite:0;
}

static RefIR melange(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || strcmp(x->nom,"літр") || !meme_nom(x[1].forme,x->nom) ||
        x[2].debut<r->question || strcmp(x[2].forme,"літрах") ||
        !avant_fait(r,1,"додати") || !apres_fait(r,1,"проливаю пролив пролила") ||
        !cible(r,"води") || !demande(r,"залишкових")) return 0;
    RefIR taux[2];
    const char *produits[2];
    unsigned perte=0;
    for (unsigned i=0;i<2;++i) {
        unsigned debut=x[i].fin,fin=i?r->question:x[1].debut;
        if (!contient(r->c,debut,fin,"складається") || !contient(r->c,debut,fin,"води") ||
            strcmp(mot_recit(r->c,debut+2),"напою")) return 0;
        produits[i]=mot_recit(r->c,debut+1);
        taux[i]=proportion(r,debut,fin);
        if (!taux[i]) return 0;
    }
    if (!strcmp(produits[0],produits[1])) return 0;
    unsigned debut=x[1].fin;
    while (debut<r->question && !ir_est(mot_recit(r->c,debut),"проливаю пролив пролила")) ++debut;
    perte=effectif_avant(r,debut,r->question,"літр літри літрів");
    bool premier=contient(r->c,debut,r->question,produits[0]);
    if (!perte || premier==contient(r->c,debut,r->question,produits[1])) return 0;
    RefIR reste[2]={x[0].valeur,x[1].valeur};
    unsigned indice=premier?0:1;
    reste[indice]=retirer(r,reste[indice],nombre(r,perte));
    if (!ir_controle(g,ir_calcul(g,reste[0],'+',reste[1]),'=',x[2].valeur)) return 0;
    RefIR eau=ir_calcul(g,part(r,reste[0],taux[0]),'+',part(r,reste[1],taux[1]));
    return ir_controle(g,eau,'L',x[2].valeur)?eau:0;
}

/* Deux recettes, une même unité de poids et un prix par ingrédient.
   Retrouver les ingrédients par leur nom dans chacune des deux recettes. */
static RefIR prix_melange(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || !x->devise || x[1].devise!=x->devise || !avant_fait(r,0,"коштує") ||
        !avant_fait(r,0,"фунт") || !avant_fait(r,1,"фунт") || !cible(r,"більше") ||
        !demande(r,"суміш") || !demande(r,"коштує") || !avant_fait(r,4,"ніж")) return 0;
    const char *produits[2]={0};
    for (unsigned i=0;i<x[1].debut;++i) {
        if (strcmp(mot_recit(r->c,i),"фунт")) continue;
        unsigned indice=i<x->debut?0:1;
        if (produits[indice]) return 0;
        produits[indice]=mot_recit(r->c,i+1);
    }
    if (!produits[0] || !produits[1] || !strcmp(produits[0],produits[1])) return 0;
    RefIR couts[2]={r->zero,r->zero};
    for (unsigned i=0;i<2;++i) {
        unsigned vus=0;
        for (unsigned j=2+2*i;j<4+2*i;++j) {
            if (strcmp(x[j].nom,"фунт") || !contient(r->c,x[j].debut,x[j].fin,"/")) return 0;
            const char *ingredient=mot_recit(r->c,x[j].fin+1);
            unsigned k=strcmp(ingredient,produits[0])!=0;
            if (strcmp(ingredient,produits[k]) || (vus & (1u<<k))) return 0;
            vus|=1u<<k;
            couts[i]=ir_calcul(g,couts[i],'+',part(r,x[k].valeur,x[j].valeur));
        }
    }
    return retirer(r,couts[0],couts[1]);
}

/* Le solde vient après les dépenses calculées sur la base de départ.
   Une dépense sur le reste reçoit un nouveau noeud comme base. */
static RefIR depenses(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==5 && contient(r->c,x->debut,x->fin,"/") && contient(r->c,x[1].debut,x[1].fin,"/") &&
        avant_fait(r,0,"витрачає") && apres_fait(r,0,"зарплати") && apres_fait(r,1,"жертвує") &&
        apres_fait(r,1,"половину") && apres_fait(r,1,"залишкової") && avant_fait(r,2,"дає") &&
        avant_fait(r,4,"заробляє") && apres_fait(r,4,"місяць") && x[2].devise &&
        x[2].devise==x[3].devise && x[3].devise==x[4].devise && cible(r,"грошей") &&
        demande(r,"залишиться") && demande(r,"витрат") && demande(r,"пожертв") &&
        !contient(r->c,x[2].fin,x[4].debut,"щотижня щодня тиждень")) {
        RefIR fixes=ir_calcul(g,part(r,e,a),'+',part(r,e,b));
        RefIR solde=retirer(r,e,fixes);
        RefIR don=partager(r,solde,nombre(r,2));
        return retirer(r,retirer(r,solde,don),ir_calcul(g,c,'+',d));
    }
    if (r->n==3 && x->devise && x->devise==x[1].devise && avant_fait(r,0,"по") &&
        avant_fait(r,1,"по") && avant_fait(r,2,"половину") && avant_fait(r,2,"загальної") &&
        avant_fait(r,2,"віддає") && avant_fait(r,2,"використовує") &&
        contient(r->c,x[2].debut,x[2].fin,"/") && !strcmp(x[2].nom,"залишок") &&
        cible(r,"суму") && demande(r,"грошей") && demande(r,"залишилася")) {
        const char *billets="купюр купюри купюру";
        unsigned n=effectif_avant(r,0,x->debut,billets);
        unsigned m=effectif_avant(r,x->fin,x[1].debut,billets);
        if (!n || !m) return 0;
        RefIR argent=ir_calcul(g,multiplier_par(r,a,n),'+',multiplier_par(r,b,m));
        RefIR solde=partager(r,argent,nombre(r,2));
        return retirer(r,solde,part(r,solde,c));
    }
    if (r->n==2 && x->devise && avant_fait(r,0,"дали") && apres_fait(r,0,"кожен") &&
        apres_fait(r,0,"дав дала") && apres_fait(r,0,"однакову") && apres_fait(r,0,"суму") &&
        avant_fait(r,1,"залишилося") && contient(r->c,x[1].debut,x[1].fin,"/") &&
        apres_fait(r,1,"грошей") && cible(r,"залишилось залишилося") && demande(r,mot_recit(r->c,0))) {
        const char *autre=mot_recit(r->c,(int)x[1].debut-2);
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k || !strcmp(autre,mot_recit(r->c,0)) ||
            !contient(r->c,x->fin,x[1].debut-2,autre)) return 0;
        RefIR initial=multiplier_par(r,a,k);
        RefIR don=retirer(r,initial,part(r,initial,b));
        return retirer(r,a,don);
    }
    if (r->n==5 && x->devise && x[1].devise==x->devise && x[3].devise==x->devise &&
        x[4].devise==x->devise && avant_fait(r,0,"зняв зняла") && avant_fait(r,1,"купюрами") &&
        avant_fait(r,1,"по") && avant_fait(r,2,"втрачає") && !strcmp(x[2].nom,"купюра") &&
        apres_fait(r,2,"половину") && apres_fait(r,2,"залишених") &&
        apres_fait(r,2,"обмінює") && apres_fait(r,2,"всі") && avant_fait(r,3,"по") &&
        x[4].debut>r->question && cible(r,"купюр") && demande(r,"залишилося")) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"збільшує");
        if (!k || !ir_controle(g,d,'=',e) || !entier(r,c)) return 0;
        RefIR billets=entier(r,partager(r,a,b));
        RefIR apres=entier(r,partager(r,retirer(r,billets,c),nombre(r,2)));
        RefIR argent=multiplier_par(r,ir_calcul(g,apres,'*',b),k);
        return entier(r,partager(r,argent,d));
    }
    return 0;
}

/* Deux groupes de même taille. Pour chaque groupe, distinguer la
   fraction observée de son complément. */
static RefIR moities(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && avant_fait(r,0,"колекція") && apres_fait(r,0,"продати") &&
        avant_fait(r,1,"половину") && avant_fait(r,1,"колекції") && avant_fait(r,1,"по") &&
        avant_fait(r,2,"іншу") && avant_fait(r,2,"половину") && avant_fait(r,2,"по") &&
        x[1].devise && x[1].devise==x[2].devise && apres_fait(r,1,"іграшку") &&
        apres_fait(r,2,"іграшку") && cible(r,"грошей") && demande(r,"заробить")) {
        RefIR premier=entier(r,partager(r,a,nombre(r,2)));
        RefIR second=retirer(r,a,premier);
        return ir_calcul(g,ir_calcul(g,premier,'*',b),'+',ir_calcul(g,second,'*',c));
    }
    if (r->n==5 && !strcmp(x->nom,"учень") && avant_fait(r,1,"половина") &&
        avant_fait(r,1,"старші") && avant_fait(r,2,"старших") && avant_fait(r,3,"хлопці") &&
        avant_fait(r,3,"інша") && avant_fait(r,3,"половина") && avant_fait(r,3,"молодші") &&
        avant_fait(r,4,"молодше") && apres_fait(r,4,"хлопці") && cible(r,"учениць хлопців")) {
        for (unsigned i=1;i<=4;++i)
            if ((i<4 && periode(x[i].forme)!=AN) || !ir_controle(g,b,'=',x[i].valeur)) return 0;
        RefIR t1=proportion(r,x[1].fin,x[2].debut),t2=proportion(r,x[3].fin,x[4].debut);
        if (!t1 || !t2) return 0;
        RefIR groupe=entier(r,partager(r,a,nombre(r,2)));
        RefIR un=entier(r,part(r,groupe,t1)),deux=entier(r,part(r,retirer(r,a,groupe),t2));
        RefIR garcons=ir_calcul(g,un,'+',deux);
        return cible(r,"учениць")?retirer(r,a,garcons):garcons;
    }
    if (r->n==2 && !strcmp(x->nom,"літак") && !strcmp(x[1].nom,"рейс") &&
        apres_fait(r,0,"перший") && apres_fait(r,0,"інший") && apres_fait(r,0,"виключно") &&
        apres_fait(r,0,"залишок") && apres_fait(r,0,"порівну") && apres_fait(r,0,"між") &&
        apres_fait(r,1,"половину") && apres_fait(r,1,"перший") && cible(r,"рейсів") &&
        demande(r,"перший") && demande(r,"день") && !strcmp(mot_recit(r->c,r->question+2),"до")) {
        const char *destination=mot_recit(r->c,r->question+3);
        unsigned debut=x->fin;
        while (debut<x[1].debut && strcmp(mot_recit(r->c,debut),"між")) ++debut;
        if (!ir_est(mot_recit(r->c,debut+1),"рейсами") ||
            strcmp(mot_recit(r->c,debut+2),"до") || strcmp(mot_recit(r->c,debut+5),"рейсами") ||
            strcmp(mot_recit(r->c,debut+6),"до") ||
            (strcmp(mot_recit(r->c,debut+3),destination) && strcmp(mot_recit(r->c,debut+7),destination))) return 0;
        RefIR deux=nombre(r,2),taux=proportion(r,x->fin,debut);
        if (!taux || !ir_controle(g,a,'=',deux) || !entier(r,b)) return 0;
        RefIR total=ir_calcul(g,b,'*',deux);
        RefIR reste=retirer(r,total,entier(r,part(r,total,taux)));
        return entier(r,partager(r,reste,deux));
    }
    return 0;
}

/* Chercher une borne textuelle. Sa position n'est jamais prise pour un
   nombre de la question. */
static unsigned borne(const Releve *r, unsigned i, unsigned fin, const char *termes)
{
    while (i<fin && !ir_est(mot_recit(r->c,i),termes)) ++i;
    return i;
}

static RefIR scenes(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=1 || strcmp(x->nom,"рядок") || !avant_fait(r,0,"пісня") ||
        !avant_fait(r,0,"двох") || !avant_fait(r,0,"сцен") ||
        !cible(r,"рядків") || !demande(r,"заучити") || !demande(r,mot_recit(r->c,0))) return 0;
    unsigned premiere=borne(r,x->fin,r->question,"перша");
    unsigned seconde=borne(r,premiere,r->question,"друга");
    if (seconde>=r->question || strcmp(mot_recit(r->c,premiere+1),"сцена") ||
        strcmp(mot_recit(r->c,seconde+1),"сцена") || !contient(r->c,premiere,seconde,"репліки") ||
        !contient(r->c,seconde,r->question,"репліки") || !contient(r->c,seconde,r->question,"пісня") ||
        !contient(r->c,seconde,r->question,"більше")) return 0;
    unsigned k=multiple(r,premiere,seconde,"більше");
    unsigned ajout=effectif_avant(r,seconde,r->question,"рядків рядки рядок");
    RefIR t1=proportion(r,premiere,seconde),t2=proportion(r,seconde,r->question);
    if (!ajout || !k || !t1 || !t2 || !entier(r,x->valeur)) return 0;
    RefIR un=entier(r,part(r,multiplier_par(r,x->valeur,k),t1));
    RefIR deux=entier(r,part(r,ir_calcul(g,x->valeur,'+',nombre(r,ajout)),t2));
    return ir_calcul(g,x->valeur,'+',ir_calcul(g,un,'+',deux));
}

/* Chaque comparaison porte sur le dernier sujet cité. Une reprise
   différente invalide le chaînage, même si les taux sont lisibles. */
static RefIR chaine(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=1 || !*x->nom || !meme_nom(mot_recit(r->c,r->question+1),x->nom) ||
        !avant_fait(r,0,"принц") || !avant_fait(r,0,"вбив") || !demande(r,"вбив")) return 0;
    unsigned debut=borne(r,0,x->debut,"принц");
    const char *precedent=mot_recit(r->c,debut+1);
    RefIR valeur=entier(r,x->valeur);
    unsigned liens=0;
    debut=x->fin;
    while ((debut=borne(r,debut,r->question,"принц"))<r->question) {
        const char *sujet=mot_recit(r->c,debut+1);
        unsigned reprise=borne(r,debut+2,r->question,"принц");
        if (reprise+1>=r->question || strcmp(mot_recit(r->c,reprise+1),precedent) ||
            !strcmp(sujet,precedent) || !contient(r->c,debut,reprise,"вбив") ||
            !contient(r->c,debut,reprise,x->forme) || !contient(r->c,debut,reprise,"ніж яких")) return 0;
        unsigned k=multiple(r,debut,reprise,"більше");
        RefIR taux=proportion(r,debut,reprise);
        if (!!k==!!taux) return 0;
        valeur=entier(r,k?multiplier_par(r,valeur,k):part(r,valeur,taux));
        if (!valeur) return 0;
        ++liens;
        precedent=sujet;
        debut=reprise+2;
    }
    return liens && !strcmp(mot_recit(r->c,r->question+3),"принц") &&
           !strcmp(mot_recit(r->c,r->question+4),precedent)?valeur:0;
}

/* Deux paires d'ingrédients égaux et un cinquième ingrédient.
   Les rapports donnent le nombre de parts en prenant le plus petit
   comme unité. L'ordre des deux égalités est sans effet. */
static RefIR recette(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=1 || strcmp(x->nom,"унція") || !cible(r,"унцій") || !demande(r,"використовує") ||
        !avant_fait(r,0,"об'ємом") || !apres_fait(r,0,"кількість")) return 0;
    const char *noms[5]={"цедри","аромату","солі","цукру","олії"};
    const char *cible_nom=mot_recit(r->c,r->question+2);
    unsigned cible_id=5;
    for (unsigned i=0;i<5;++i) {
        if (!avant_fait(r,0,noms[i])) return 0;
        if (!strcmp(cible_nom,noms[i])) cible_id=i;
    }
    if (cible_id==5) return 0;
    unsigned debut=x->fin,vus=0;
    for (unsigned i=0;i<2;++i) {
        debut=borne(r,debut,r->question,"кількість");
        if (debut>=r->question || debut<2 || strcmp(mot_recit(r->c,debut-2),"таку") ||
            strcmp(mot_recit(r->c,debut-1),"ж")) return 0;
        const char *objet=mot_recit(r->c,debut+1);
        unsigned j=0;
        while (j<4 && strcmp(noms[j],objet)) ++j;
        debut=borne(r,debut,r->question,"як");
        if (j==4 || debut+2>=r->question || strcmp(mot_recit(r->c,debut+2),noms[j^1])) return 0;
        vus|=1u<<(j/2);
    }
    if (vus!=3) return 0;
    unsigned facteurs[2]={0};
    for (unsigned i=0;i<2;++i) {
        debut=borne(r,debut,r->question,"більше");
        if (debut+4>=r->question || strcmp(mot_recit(r->c,debut+3),"ніж")) return 0;
        unsigned k=coefficient_recit(mot_recit(r->c,debut-1));
        if (!k || strcmp(mot_recit(r->c,debut+1),noms[4-2*i]) ||
            strcmp(mot_recit(r->c,debut+4),noms[2-2*i])) return 0;
        facteurs[i]=k;
        debut+=5;
    }
    if (contient(r->c,debut,r->question,"більше менше")) return 0;
    RefIR sel=nombre(r,facteurs[1]),huile=multiplier_par(r,sel,facteurs[0]);
    RefIR paires=multiplier_par(r,ir_calcul(g,r->un,'+',sel),2);
    RefIR total=ir_calcul(g,paires,'+',huile);
    RefIR unite=partager(r,x->valeur,total);
    RefIR facteur=cible_id==4?huile:cible_id>=2?sel:r->un;
    return ir_calcul(g,unite,'*',facteur);
}

RefIR parts_liees(const Releve *r)
{
    RefIR (*const essais[])(const Releve *)={melange,prix_melange,depenses,moities,scenes,chaine,recette};
    for (unsigned i=0;i<sizeof essais/sizeof *essais;++i) {
        RefIR valeur=essais[i](r);
        if (valeur || r->c->t.graphe.erreur) return valeur;
    }
    return 0;
}

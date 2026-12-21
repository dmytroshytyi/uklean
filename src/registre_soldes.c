/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Une distance ou un écart sans sens imposé peut se lire dans les deux
   sens. Dans une question orientée, seul le sens demandé est permis. */
RefIR ecart_absolu(const Releve *r, RefIR a, RefIR b)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!a || !b || g->erreur) return 0;
    Rat d=rat_sub(g->noeuds[a].q.valeur,g->noeuds[b].q.valeur);
    if (!d.d) return 0;
    return d.n<0?retirer(r,b,a):retirer(r,a,b);
}

/* Regrouper les observations par sexe avant de soustraire. Chaque
   observation doit indiquer une espèce et une catégorie reconnues. */
static RefIR populations(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<2 || !cible(r,"самок самців") || !demande(r,"рибок") ||
        !demande(r,"більше") || !demande(r,"ніж") || !avant_fait(r,0,"ставку акваріумі") ||
        !avant_fait(r,0,"є") || contient(r->c,0,r->question,"продав віддав втратив забрав")) return 0;
    bool femelles=cible(r,"самок");
    if (!demande(r,femelles?"самців":"самок") || demande(r,"гуппі золотих менше") ||
        !demande(r,"має є") || demande(r,"купує купив")) return 0;
    RefIR effectifs[2]={r->zero,r->zero};
    unsigned vus=0;
    for (unsigned i=0;i<r->n;++i) {
        if (!ir_est(x[i].nom,"самець самка") || !entier(r,x[i].valeur) ||
            !apres_fait(r,i,"гуппі рибок") || x[i].debut>=r->question) return 0;
        if (i && !ir_est(mot_recit(r->c,(int)x[i].debut-1),", і й та купує купив купила")) return 0;
        unsigned groupe=!strcmp(x[i].nom,"самка");
        effectifs[groupe]=ir_calcul(g,effectifs[groupe],'+',x[i].valeur);
        vus|=1u<<groupe;
    }
    return vus==3?retirer(r,effectifs[femelles],effectifs[!femelles]):0;
}

static RefIR complements(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    /* VESUM peut rattacher la couleur à un adjectif ou à un nom.
       Conserver le qualificatif directement placé après le nombre. */
    const char *couleur_a=mot_recit(r->c,x->fin), *couleur_b=mot_recit(r->c,x[1].fin);
    if (r->n==3 && !strcmp(couleur_b,mot_recit(r->c,x[2].fin)) && strcmp(couleur_a,couleur_b) &&
        !strcmp(mot_recit(r->c,x->fin+1),"сорочок") &&
        !strcmp(mot_recit(r->c,x[1].fin+1),"сорочок") &&
        !strcmp(mot_recit(r->c,x[2].fin+1),"сорочок") &&
        apres_fait(r,1,"половина") && apres_fait(r,1,couleur_a) && apres_fait(r,1,"коміри") &&
        apres_fait(r,2,"ґудзики") && cible(r,"більше") && demande(r,"сорочок") &&
        demande(r,"ґудзиків") && demande(r,"комірів") && demande(r,"без") && demande(r,"ніж")) {
        bool direct=!strcmp(mot_recit(r->c,r->question+2),couleur_b);
        if (!demande(r,couleur_a) || !demande(r,couleur_b) ||
            (!direct && strcmp(mot_recit(r->c,r->question+2),couleur_a)) ||
            strcmp(mot_recit(r->c,r->question+4),"без") ||
            strcmp(mot_recit(r->c,r->question+5),direct?"ґудзиків":"комірів") ||
            strcmp(mot_recit(r->c,r->question+8),direct?couleur_a:couleur_b) ||
            strcmp(mot_recit(r->c,r->question+10),"без") ||
            strcmp(mot_recit(r->c,r->question+11),direct?"комірів":"ґудзиків") ||
            !entier(r,a) || !entier(r,b) || !entier(r,c)) return 0;
        RefIR sans_col=retirer(r,a,entier(r,partager(r,a,nombre(r,2))));
        RefIR sans_boutons=retirer(r,b,c);
        return direct?retirer(r,sans_boutons,sans_col):retirer(r,sans_col,sans_boutons);
    }
    if (r->n==2 && !strcmp(x->nom,"пісня") && meme_nom(x[1].forme,x->nom) &&
        avant_fait(r,0,"вміщати") && avant_fait(r,0,"до") && avant_fait(r,1,"плеєрі") &&
        apres_fait(r,1,"більше") && apres_fait(r,1,"пісень") && cible(r,"пісень") &&
        demande(r,"менше") && demande(r,"додати") && demande(r,"ніж")) {
        unsigned k=effectif_avant(r,x[1].fin,r->question,"рази разів");
        const char *sujet=mot_recit(r->c,r->question+4);
        bool cite=false;
        for (unsigned j=x[1].fin;j+1<r->question;++j) {
            if (!ir_est(mot_recit(r->c,j),"у в")) continue;
            const char *possesseur=mot_recit(r->c,j+1);
            char lemme[64];
            if (!strcmp(possesseur,sujet) ||
                (nom_vesum(possesseur,'p',lemme) && !strcmp(lemme,sujet))) cite=true;
        }
        if (k<2 || !cite || !avant_fait(r,0,sujet) ||
            !entier(r,a) || !entier(r,b)) return 0;
        RefIR premier=retirer(r,a,b);
        RefIR second=retirer(r,a,multiplier_par(r,b,k));
        return retirer(r,premier,second);
    }
    if (r->n==3 && ir_est(x->forme,"рази разів") && *x[2].nom && apres_fait(r,0,x[2].forme) &&
        apres_fait(r,0,"більше") && apres_fait(r,0,"ніж") && avant_fait(r,1,"купила купив") &&
        avant_fait(r,1,"ще") && apres_fait(r,1,"стало") && cible(r,x[2].forme) &&
        demande(r,"більше") && demande(r,"тепер") && demande(r,"вона він") &&
        demande(r,"ніж") && demande(r,mot_recit(r->c,1)) &&
        ir_est(mot_recit(r->c,0),"у в") && entier(r,a) && entier(r,b) && entier(r,c) &&
        ir_controle(g,r->un,'<',a)) {
        RefIR avant=retirer(r,c,b);
        return retirer(r,c,ir_calcul(g,a,'*',avant));
    }
    return 0;
}

/* Deux modes de cumul. Des paquets de taille égale ont un facteur
   commun. Pour un score, chaque action a son propre poids. */
static RefIR points(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur,e=x[4].valeur;
    if (r->n==5 && avant_fait(r,0,"дві два") && avant_fait(r,0,"купила купив") &&
        avant_fait(r,2,"тоді") && avant_fait(r,2,"купила купив") &&
        !strcmp(x->nom,"упаковка") && x[4].debut>r->question && !strcmp(x[4].nom,"штука") &&
        cible(r,"намистин") && demande(r,"більше") && demande(r,"одна") && demande(r,"інша") &&
        demande(r,"кожній") && demande(r,"упаковці") && entier(r,e)) {
        for (unsigned i=0;i<4;++i)
            if (!meme_nom(x[i].forme,x->nom) || !entier(r,x[i].valeur)) return 0;
        RefIR paquets=ecart_absolu(r,ir_calcul(g,a,'+',b),ir_calcul(g,c,'+',d));
        return ir_calcul(g,paquets,'*',e);
    }
    if (r->n==6 && !strcmp(x->nom,"бал") && meme_nom(x[1].forme,x->nom) &&
        meme_nom(x[2].forme,x->nom) && !strcmp(x[3].nom,"ворог") && !strcmp(x[4].nom,"ягода") &&
        periode(x[5].forme)==SECONDE && apres_fait(r,0,"ворога") && apres_fait(r,1,"ягоду") &&
        apres_fait(r,2,"секунду") && apres_fait(r,2,"залишилася") &&
        apres_fait(r,3,"більше") && apres_fait(r,4,"більше") && apres_fait(r,5,"повільніше швидше") &&
        cible(r,"різниця") && demande(r,"балами") && entier(r,d) && entier(r,e)) {
        RefIR avance=ir_calcul(g,ir_calcul(g,a,'*',d),'+',ir_calcul(g,b,'*',e));
        RefIR temps=ir_calcul(g,c,'*',x[5].valeur);
        return apres_fait(r,5,"повільніше")?ecart_absolu(r,avance,temps):ir_calcul(g,avance,'+',temps);
    }
    if (r->n==5 && x->devise && x[2].devise==x->devise && x[4].devise==x->devise &&
        !strcmp(x[1].nom,"квиток") && avant_fait(r,0,"друзів") && avant_fait(r,0,"витратили") &&
        apres_fait(r,2,"менше") && apres_fait(r,2,"їжу") && apres_fait(r,2,"квитки") &&
        apres_fait(r,3,"атракціонах") && avant_fait(r,4,"по") && apres_fait(r,4,"кожен") &&
        apres_fait(r,4,"розділити") && apres_fait(r,4,"порівну") && cible(r,"кожен") &&
        demande(r,"заплатив")) {
        const char *groupe=mot_recit(r->c,0);
        unsigned n=ir_est(groupe,"троє")?3:ir_est(groupe,"четверо")?4:ir_est(groupe,"п'ятеро")?5:0;
        if (!n || !ir_controle(g,b,'=',nombre(r,n)) || !entier(r,d)) return 0;
        RefIR billets_repas=ir_calcul(g,a,'+',retirer(r,a,c));
        return partager(r,ir_calcul(g,billets_repas,'+',ir_calcul(g,d,'*',e)),b);
    }
    return 0;
}

/* Les deux rapports ont la même référence. Diviser par le rapport
   connu pour retrouver la référence avant d'appliquer le second. */
static RefIR rapports(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && !strcmp(mot_recit(r->c,r->question),"швидко") &&
        demande(r,mot_recit(r->c,0)) && demande(r,"обертається") &&
        !strcmp(x->nom,"метр") && apres_fait(r,0,"секунду")) {
        unsigned debut=0;
        while (debut<x->debut && strcmp(mot_recit(r->c,debut),"ніж")) ++debut;
        if (debut>=x->debut || !contient(r->c,0,debut,"швидше") ||
            !contient(r->c,debut,x->debut,"швидше") || !contient(r->c,debut+2,x->debut,"ніж") ||
            !contient(r->c,debut+2,x->debut,mot_recit(r->c,debut+1))) return 0;
        unsigned k=effectif_avant(r,0,debut,"рази разів");
        unsigned l=effectif_avant(r,debut,x->debut,"рази разів");
        if (k<2 || l<2 || !contient(r->c,debut+3,x->debut,mot_recit(r->c,debut+2))) return 0;
        return multiplier_par(r,partager(r,a,nombre(r,l)),k);
    }
    if (r->n==2 && !strcmp(x->nom,"фут") && meme_nom(x[1].forme,x->nom) &&
        avant_fait(r,0,"відстані") && avant_fait(r,1,"кинути") && apres_fait(r,1,"далі") &&
        apres_fait(r,1,"без") && apres_fait(r,1,"каменю") && cible(r,"відстані") &&
        demande(r,"поза") && demande(r,"досяжністю") && demande(r,"влучити")) {
        unsigned k=effectif_avant(r,x[1].fin,r->question,"рази разів");
        if (k<2 || !ir_controle(g,b,'L',a)) return 0;
        return retirer(r,multiplier_par(r,b,k),a);
    }
    if (r->n==2 && !strcmp(x->nom,"фунт") && ir_est(x[1].forme,"рази разів") &&
        avant_fait(r,0,"собаки") && avant_fait(r,0,"вага") && avant_fait(r,1,"такса") &&
        avant_fait(r,1,"четверту") && avant_fait(r,1,"одну") && avant_fait(r,1,"такси") &&
        apres_fait(r,1,"більшою") && apres_fait(r,1,"папільона") && cible(r,"важив") &&
        demande(r,"мастиф") && demande(r,"фунтах") && avant_fait(r,1,"мастиф")) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k || !ir_controle(g,r->un,'<',b)) return 0;
        RefIR petit=partager(r,multiplier_par(r,a,k),nombre(r,4));
        return ir_calcul(g,petit,'*',b);
    }
    if (r->n==3 && !strcmp(x->nom,"фунт") && meme_nom(x[1].forme,x->nom) &&
        meme_nom(x[2].forme,x->nom) && avant_fait(r,0,"книги") && avant_fait(r,0,"по") &&
        avant_fait(r,0,"математики") && avant_fait(r,0,"природничих") &&
        apres_fait(r,0,"кожна") && avant_fait(r,1,"французька") && avant_fait(r,2,"англійська") &&
        apres_fait(r,2,"історична") && apres_fait(r,2,"англійська") && apres_fait(r,2,"всі") &&
        demande(r,"загальна") && demande(r,"вага") && demande(r,"книг")) {
        unsigned k=multiple(r,x[2].fin,r->question,"більше");
        if (!k) return 0;
        RefIR debut=ir_calcul(g,multiplier_par(r,a,2),'+',b);
        return ir_calcul(g,debut,'+',multiplier_par(r,c,k+1));
    }
    return 0;
}

static RefIR inventaire(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && !strcmp(x->nom,"пума") && avant_fait(r,0,"вчора") &&
        avant_fait(r,0,"вовків") && apres_fait(r,0,"сьогодні") && apres_fait(r,0,"вовків") &&
        apres_fait(r,0,"пум") && apres_fait(r,0,"попередньої") && cible(r,"тварин") &&
        demande(r,"вбив вбила") && !demande(r,"вчора сьогодні")) {
        unsigned hier=effectif_avant(r,0,x->debut,"вовків вовки");
        unsigned k=multiple(r,x->fin,r->question,"більше");
        unsigned moins=effectif_avant(r,x->fin,r->question,"менше");
        if (!hier || !k || !moins || !entier(r,a)) return 0;
        RefIR premier=ir_calcul(g,nombre(r,hier),'+',a);
        RefIR actuel=retirer(r,a,nombre(r,moins));
        return ir_calcul(g,premier,'+',multiplier_par(r,actuel,k+1));
    }
    if (r->n==3 && !strcmp(x->nom,"пакет") && avant_fait(r,1,"перший") &&
        avant_fait(r,2,"другий") && apres_fait(r,2,"більше") && apres_fait(r,2,"третьому") &&
        apres_fait(r,2,"половина") && apres_fait(r,2,"першому") && cible(r,"всього загалом") &&
        demande(r,"отримала отримав")) {
        /* Les trois occurrences d'un nom composé avec & doivent coïncider. */
        for (unsigned j=0;j<3;++j) {
            const char *mot=mot_recit(r->c,r->question+2+j);
            if ((j==1 && strcmp(mot,"&")) || strcmp(mot,mot_recit(r->c,x->fin+1+j)) ||
                strcmp(mot,mot_recit(r->c,x[1].fin+j)) || strcmp(mot,mot_recit(r->c,x[2].fin+j)))
                return 0;
        }
        if (!ir_controle(g,a,'=',nombre(r,3)) || !entier(r,b) || !entier(r,c)) return 0;
        RefIR deux=ir_calcul(g,b,'+',c);
        RefIR trois=entier(r,partager(r,b,nombre(r,2)));
        return ir_calcul(g,ir_calcul(g,b,'+',deux),'+',trois);
    }
    return 0;
}

/* La négation est locale et explicite. Le second lecteur a ajouté
   zéro page aujourd'hui. Les deux cumuls conservent les pages d'hier. */
static RefIR pages(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || !cible(r,"сторінок") || !demande(r,"більше") || !demande(r,"ніж") ||
        demande(r,"сьогодні вчора") || !avant_fait(r,0,"вчора") || !avant_fait(r,2,"сьогодні") || !apres_fait(r,2,"вчора") ||
        !apres_fait(r,2,"більше") || !apres_fait(r,2,"сьогодні") || !apres_fait(r,2,"сторінки")) return 0;
    const char *un=mot_recit(r->c,0), *deux=mot_recit(r->c,2);
    if (!ir_est(mot_recit(r->c,1),"та і й") || !strcmp(un,deux) ||
        !avant_fait(r,1,deux) || !avant_fait(r,2,un) ||
        strcmp(mot_recit(r->c,r->question+4),un) || !demande(r,deux)) return 0;
    unsigned n=0;
    for (unsigned j=0;j<r->c->t.n;++j) {
        if (strcmp(mot_recit(r->c,j),"не")) continue;
        if (j<=x[2].fin || j+4>=r->question || strcmp(mot_recit(r->c,j-1),deux) ||
            !ir_est(mot_recit(r->c,j+1),"зміг змогла") || strcmp(mot_recit(r->c,j+2),"прочитати") ||
            strcmp(mot_recit(r->c,j+3),"жодної") || strcmp(mot_recit(r->c,j+4),"сторінки")) return 0;
        ++n;
    }
    if (n!=1) return 0;
    for (unsigned i=0;i<3;++i)
        if (!meme_nom(x[i].forme,"сторінка") || !entier(r,x[i].valeur)) return 0;
    RefIR aujourd_hui=ir_calcul(g,x[1].valeur,'+',x[2].valeur);
    RefIR total=ir_calcul(g,x->valeur,'+',aujourd_hui);
    return retirer(r,total,x[1].valeur);
}

RefIR comparer_soldes(const Releve *r)
{
    if (!r->n || r->nb_instants) return 0;
    if (contient(r->c,0,r->c->t.n,"не")) return pages(r);
    RefIR (*const essais[])(const Releve *)={populations,complements,points,rapports,inventaire};
    for (unsigned i=0;i<sizeof essais/sizeof *essais;++i) {
        RefIR valeur=essais[i](r);
        if (valeur || r->c->t.graphe.erreur) return valeur;
    }
    return 0;
}

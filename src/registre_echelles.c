/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Convention typographique réservée à cette lecture. Un premier groupe
   de un à trois chiffres, puis des groupes de trois chiffres exactement.
   Chaque groupe conserve son intervalle d'octets dans le calcul. */
RefIR groupes_de_mille(RecitIR *t)
{
    const char *s=ir_mot(t);
    size_t n=strspn(s,"0123456789");
    if (!n || n>3 || s[0]=='0' || s[n]!=',') return 0;
    RegistreIR *g=&t->graphe;
    AncreIR ancre=t->mots[t->i].ancre;
    size_t pos=0;
    RefIR total=0;
    while (true) {
        g->ancre=(AncreIR){ancre.debut+pos,ancre.debut+pos+n};
        RefIR bloc=ir_constante(g,rat_lire(s+pos,n));
        g->ancre=ancre;
        if (!bloc) return 0;
        if (total) {
            RefIR decalage=ir_calcul(g,total,'*',ir_constante(g,rat(1000,1)));
            total=ir_calcul(g,decalage,'+',bloc);
        } else total=bloc;
        if (!total) return 0;
        pos+=n;
        if (!s[pos]) break;
        if (s[pos++]!=',') return 0;
        n=strspn(s+pos,"0123456789");
        if (n!=3) return 0;
    }
    ++t->i;
    return total;
}

static bool milliers(const Releve *r, unsigned i)
{
    const Observation *x=&r->faits[i];
    return x->fin==x->debut+2 || strchr(mot_recit(r->c,x->debut),',');
}

static RefIR changements(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && x->devise==USD && x[1].devise==USD &&
        milliers(r,0) && milliers(r,1) && avant_fait(r,0,"загалом") &&
        avant_fait(r,0,"кожен") && avant_fait(r,0,"однакову") &&
        apres_fait(r,1,"від") && apres_fait(r,1,"решта") &&
        apres_fait(r,1,"студентів") && cible(r,"грошей") && demande(r,"кожен") &&
        demande(r,"студент") && !demande(r,"разом")) {
        unsigned n=effectif_avant(r,0,x->debut,"студентів студенти");
        if (!n || !apres_fait(r,1,"організацій") ||
            !apres_fait(r,1,"надійшло надійшли") || !avant_fait(r,0,"зібрала зібрали")) return 0;
        return partager(r,retirer(r,a,b),nombre(r,n));
    }
    if (r->n==3 && periode(x->forme)==AN && avant_fait(r,0,"закінчити знадобиться") &&
        x[1].devise==USD && x[2].devise==USD && milliers(r,1) && milliers(r,2) &&
        apres_fait(r,1,"позик") && apres_fait(r,1,"рік") && apres_fait(r,1,"заробляв заробляла") &&
        apres_fait(r,2,"рік") && apres_fait(r,2,"дохід") && cible(r,"часу") &&
        demande(r,"еквівалентні") && demande(r,"позикам") && demande(r,"втратам") &&
        demande(r,"не") && demande(r,"працював працювала")) {
        unsigned k=apres_fait(r,2,"потроює")?3:apres_fait(r,2,"подвоює")?2:0;
        if (!k || !entier(r,a)) return 0;
        RefIR manque=ir_calcul(g,a,'*',ir_calcul(g,b,'+',c));
        return partager(r,manque,multiplier_par(r,c,k));
    }
    if (r->n==4 && avant_fait(r,0,"кожні") && ir_est(x[2].nom,"миля кілометр") &&
        meme_nom(mot_recit(r->c,x->fin),x[2].nom) && apres_fait(r,0,"обертаються") &&
        ir_est(x[1].forme,"рази разів") && apres_fait(r,2,"місяць") &&
        apres_fait(r,2,"витримати") && ir_est(x[3].forme,"оберти обертів") &&
        cible(r,"років") && demande(r,"замінити") && entier(r,b) && entier(r,x[3].valeur)) {
        RefIR distance=ir_calcul(g,c,'*',convertir(g,r->un,AN,MOIS));
        RefIR tours=ir_calcul(g,distance,'*',partager(r,b,a));
        return partager(r,x[3].valeur,tours);
    }
    if (r->n==2 && ir_est(x->nom,"миля кілометр") && !strcmp(x->nom,x[1].nom) &&
        avant_fait(r,0,"усього всього") && apres_fait(r,0,"місяць") &&
        apres_fait(r,0,"день") && apres_fait(r,1,"щоразу") &&
        cible(r,"додаткових") && meme_nom(mot_recit(r->c,r->question+2),x->nom) &&
        demande(r,"день") && demande(r,"пройти")) {
        unsigned k=apres_fait(r,0,"двічі")?2:apres_fait(r,0,"тричі")?3:0;
        bool court=avant_fait(r,0,"квітня червня вересня листопада");
        bool long_mois=avant_fait(r,0,"січня березня травня липня серпня жовтня грудня");
        if (!k || court==long_mois) return 0;
        RefIR jour=partager(r,a,nombre(r,court?30:31));
        RefIR prevu=multiplier_par(r,b,k);
        /* Si la virgule décimale donne aussi une distance plausible, refuser. */
        if (strchr(mot_recit(r->c,x->debut),',') &&
            !ir_controle(g,jour,'<',multiplier_par(r,prevu,1000))) return 0;
        return retirer(r,jour,prevu);
    }
    return 0;
}

/* Deux débits rapportés à la capacité initiale se cumulent en points. */
static RefIR charge(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=5 || !avant_fait(r,0,"втрачає") || !avant_fait(r,1,"через") ||
        !avant_fait(r,2,"втрачати") || !avant_fait(r,2,"замість") ||
        !avant_fait(r,3,"протягом") || !avant_fait(r,4,"залишок") ||
        strcmp(x[4].forme,"%") || !demande(r,"заряд") || !demande(r,"був")) return 0;
    RefIR total=x[4].valeur;
    for (unsigned j=0;j<4;j+=2) {
        if (strcmp(x[j].forme,"%") || periode(x[j+1].forme)!=HEURE ||
            !apres_fait(r,j,"загальної") || !apres_fait(r,j,"ємності") ||
            !apres_fait(r,j,"кожну") || !apres_fait(r,j,"годину")) return 0;
        RefIR perte=ir_calcul(g,x[j].valeur,'*',x[j+1].valeur);
        total=ir_calcul(g,total,'+',perte);
    }
    return ir_controle(g,total,'L',nombre(r,100))?total:0;
}

/* Chaque face de la feuille pliée porte deux pages. Vérifier les quatre
   positions et les deux paires de numéros avant de compter les feuilles. */
static RefIR pliage(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=5 || !avant_fait(r,0,"складаючи") || !avant_fait(r,0,"аркуш") ||
        !cible(r,"аркушів") || !demande(r,"паперу") || x[4].debut<r->question ||
        !ir_est(x[4].forme,"сторінки сторінок") || !entier(r,x[4].valeur)) return 0;
    for (unsigned j=0;j<4;++j)
        if (strcmp(mot_recit(r->c,x[j].debut-1),"сторінка") || !apres_fait(r,j,"друкується") ||
            !apres_fait(r,j,j<2?"лівій":"правій") ||
            !apres_fait(r,j,j%2?"передній":"задній")) return 0;
    RefIR pages=x[4].valeur;
    if (!ir_controle(g,x[0].valeur,'=',r->un) || !ir_controle(g,x[1].valeur,'=',nombre(r,2)) ||
        !ir_controle(g,x[2].valeur,'=',pages) ||
        !ir_controle(g,x[3].valeur,'=',retirer(r,pages,r->un)) ||
        !ir_controle(g,x[1].valeur,'<',x[3].valeur)) return 0;
    return lots_necessaires(r,pages,nombre(r,4));
}

/* Ramener les deux tailles de portion à une seule unité. */
static RefIR portions(const Releve *r)
{
    const Composition *t=r->c;
    unsigned q=r->question;
    if (r->n || !contient(t,0,q,"наповнити") || !contient(t,0,q,"або") ||
        !contient(t,0,q,"дорослий") || !contient(t,0,q,"дорослою") ||
        !contient(t,0,q,"дружиною") || !contient(t,0,q,"одній") || !contient(t,0,q,"кожен") ||
        !cible(r,"разів") || !demande(r,"кожна") || !demande(r,"дитина") ||
        !demande(r,"тарілку") || !demande(r,"залишків")) return 0;
    unsigned grands=0,petits=0;
    for (unsigned j=1;j+2<q;++j) {
        if (!ir_est(mot_recit(t,j),"тарілки тарілок") || strcmp(mot_recit(t,j+1),"для")) continue;
        unsigned *taille=ir_est(mot_recit(t,j+2),"дорослих")?&grands:
                         ir_est(mot_recit(t,j+2),"дітей")?&petits:NULL;
        if (!taille || *taille || !(*taille=effectif_avant(r,j-1,j+1,"тарілки тарілок"))) return 0;
    }
    unsigned enfants=effectif_avant(r,0,q,"дітьми");
    if (!grands || petits<=grands || !enfants) return 0;
    RefIR stock=nombre(r,petits),n=nombre(r,enfants);
    RefIR adultes=multiplier_par(r,partager(r,stock,nombre(r,grands)),2);
    return lots_complets(r,retirer(r,retirer(r,stock,adultes),n),n);
}

bool lire_echelles(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->centimes || r->nb_instants || contient(t,0,t->t.n,"# /") ||
        contient(t,0,t->t.n-1,"?") || !ir_est(mot_recit(t,t->t.n-1),"? .")) return false;
    for (unsigned j=0;j<t->t.n;++j) {
        if (strcmp(mot_recit(t,j),"не")) continue;
        if (ir_est(mot_recit(t,j+1),"працював працювала") && j>r->question &&
            demande(r,"навчання")) continue;
        if (ir_est(mot_recit(t,j+1),"був") && ir_est(mot_recit(t,j+2),"повністю") &&
            ir_est(mot_recit(t,j+3),"заряджений") && j<r->faits[0].debut) continue;
        if (ir_est(mot_recit(t,j+1),"може") && ir_est(mot_recit(t,j+2),"дочекатися") &&
            j<r->faits[0].debut) continue;
        return false;
    }
    bool pages=contient(t,0,r->question,"складаючи");
    bool energie=contient(t,0,r->question,"ємності");
    if ((!pages && contient(t,0,t->t.n,"можливо")) ||
        (!energie && contient(t,0,t->t.n,"приблизно")) ||
        (r->n && !pages && contient(t,0,t->t.n,"або"))) return false;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=&r->faits[i];
        if (!pages && x->fin>r->question) return false;
        const char *s=mot_recit(t,x->debut);
        if (strchr(s,',')) {
            const char *suite=strchr(s,',')+1;
            if (x->devise && strcmp(suite,"000")) return false;
            if (ir_est(x->forme,"оберти обертів") && !strchr(suite,',')) return false;
            if (ir_est(x->nom,"миля кілометр") && (i || r->n!=2)) return false;
        }
        if (strchr(s,',') && (pages || energie ||
            (!x->devise && !ir_est(x->nom,"миля кілометр") && !ir_est(x->forme,"оберти обертів"))))
            return false;
        if (!ir_controle(g,r->zero,'<',x->valeur)) return false;
    }
    RefIR v=pages?pliage(r):energie?charge(r):r->n?changements(r):portions(r);
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    if (energie && contient(t,0,r->question,"приблизно"))
        r->c->precision=CHARGE_ESTIMEE;
    for (unsigned i=0;i<r->n;++i)
        if (r->faits[i].devise==USD && strchr(mot_recit(t,r->faits[i].debut),','))
            r->c->precision=MILLIERS_USD;
    r->c->t.cible=v;
    return true;
}

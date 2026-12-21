/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Convertir le changement de quantité en différence de facture.
   Le même prix s'applique avant et après le changement. */
static RefIR facture(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && !strcmp(x->nom,"кіловат") && meme_nom(x[1].forme,x->nom) &&
        meme_nom(x[2].forme,x->nom) && x[3].devise && avant_fait(r,0,"щоденне") &&
        avant_fait(r,1,"додати") && apres_fait(r,1,"день") && avant_fait(r,3,"коштує") &&
        cible(r,"різниця") && demande(r,"щотижневим") && demande(r,"рахунком") &&
        demande(r,"до") && demande(r,"після")) {
        for (unsigned i=0;i<3;++i) if (!apres_fait(r,i,"годину")) return 0;
        RefIR jours=convertir(g,r->un,SEMAINE,JOUR);
        RefIR tarif=ir_calcul(g,partager(r,d,c),'*',jours);
        RefIR ancien=ir_calcul(g,a,'*',tarif);
        RefIR nouveau=ir_calcul(g,ir_calcul(g,a,'+',b),'*',tarif);
        return retirer(r,nouveau,ancien);
    }
    if (r->n==4 && !strcmp(x->nom,"тюк") && x[1].devise==USD && periode(x[2].forme)==MINUTE &&
        avant_fait(r,0,"кожну") && avant_fait(r,0,"милю") && avant_fait(r,1,"сіна") &&
        avant_fait(r,1,"один") && avant_fait(r,1,"коштує") && avant_fait(r,3,"швидкістю") &&
        ir_est(mot_recit(r->c,x[3].fin),"милі миль милю") && apres_fait(r,3,"годину") &&
        apres_fait(r,3,"купюр купюри") && cible(r,"здачі") && demande(r,"сіна")) {
        static const struct { const char *forme; unsigned valeur; } billets[]={
            {"однодоларових однодоларові",1},{"дводоларових дводоларові",2},
            {"п'ятидоларових п'ятидоларові",5},{"десятидоларових десятидоларові",10},
            {"двадцятидоларових двадцятидоларові",20}
        };
        RefIR argent=0;
        for (unsigned i=0;i<sizeof billets/sizeof *billets;++i) {
            unsigned n=effectif_avant(r,x[3].fin,r->question,billets[i].forme);
            if (!n) continue;
            if (argent) return 0;
            argent=multiplier_par(r,nombre(r,n),billets[i].valeur);
        }
        if (!argent) return 0;
        RefIR trajet=partager(r,ir_calcul(g,c,'*',d),convertir(g,r->un,HEURE,MINUTE));
        RefIR lots=lots_necessaires(r,ir_calcul(g,trajet,'*',a),r->un);
        return retirer(r,argent,ir_calcul(g,lots,'*',b));
    }
    return 0;
}

/* Deux durées, deux multiplicateurs, un salaire horaire commun.
   Retrouver les deux journées dans le même ordre après le comparatif. */
static RefIR heures(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=3 || !x->devise || periode(x[1].forme)!=HEURE || periode(x[2].forme)!=HEURE ||
        !avant_fait(r,0,"платити") || !avant_fait(r,0,"по") || !apres_fait(r,0,"годину") ||
        !avant_fait(r,1,"працювала працював") || !apres_fait(r,2,"працювала працював") ||
        !cible(r,"більше") || !demande(r,"грошей") || !demande(r,"порівняно")) return 0;
    const char *j1=mot_recit(r->c,x[1].fin+2),*j2=mot_recit(r->c,x[2].fin+2);
    const char *jours="понеділок вівторок середу четвер п'ятницю суботу неділю";
    if (!ir_est(j1,jours) || !ir_est(j2,jours) || !strcmp(j1,j2)) return 0;
    unsigned debut=x[2].fin+3,milieu=debut;
    while (milieu<r->question && strcmp(mot_recit(r->c,milieu),j1)) ++milieu;
    if (milieu>=r->question || !contient(r->c,milieu,r->question,j2)) return 0;
    unsigned k=multiple(r,debut,milieu,"довше"),l=multiple(r,milieu,r->question,"довше");
    const char *base=mot_recit(r->c,(int)x[1].debut-2);
    const char *autre=mot_recit(r->c,debut+1);
    if (!k || !l || !strcmp(base,autre) || !contient(r->c,debut,milieu,base) ||
        !contient(r->c,milieu,r->question,base) ||
        strcmp(mot_recit(r->c,r->question+4),autre) || !demande(r,base)) return 0;
    RefIR b=x[1].valeur,c=x[2].valeur;
    RefIR temps=ir_calcul(g,multiplier_par(r,b,k),'+',multiplier_par(r,c,l));
    return ir_calcul(g,retirer(r,temps,ir_calcul(g,b,'+',c)),'*',x->valeur);
}

static RefIR hausses(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || periode(x[1].forme)!=MOIS || periode(x[5].forme)!=HEURE ||
        !avant_fait(r,0,"платили") || !avant_fait(r,2,"підвищили") || !avant_fait(r,3,"підвищили") ||
        !avant_fait(r,3,"першу") || !avant_fait(r,3,"річницю") || !avant_fait(r,4,"початкова") ||
        !apres_fait(r,4,"більше") || !apres_fait(r,4,"початкова") || !avant_fait(r,5,"працюють") ||
        !cible(r,"більше") || !demande(r,"грошей") || !demande(r,"доларах")) return 0;
    for (unsigned i=0;i<5;++i)
        if (i!=1 && (x[i].devise!=USD || !apres_fait(r,i,"годину"))) return 0;
    const char *premier=mot_recit(r->c,r->question+4), *second=mot_recit(r->c,r->question+7);
    if (!avant_fait(r,0,premier) || !avant_fait(r,4,second) || !avant_fait(r,5,premier) ||
        !avant_fait(r,5,second) || !strcmp(premier,second) || !entier(r,x[1].valeur) ||
        !ir_controle(g,x[1].valeur,'<',convertir(g,r->un,AN,MOIS))) return 0;
    RefIR actuel=ir_calcul(g,ir_calcul(g,x->valeur,'+',x[2].valeur),'+',x[3].valeur);
    RefIR autre=ir_calcul(g,x->valeur,'+',x[4].valeur);
    return ir_calcul(g,retirer(r,actuel,autre),'*',x[5].valeur);
}

/* Une durée par type de travail. Les tarifs peuvent être énumérés dans
   un ordre différent des lots. Comparer les adjectifs au pluriel ou à
   l'instrumental en conservant le radical entier. */
static bool meme_type(const char *lot, const char *tarif)
{
    if (!strcmp(lot,tarif)) return true;
    const char *fins[]={"им","ою"};
    for (unsigned i=0;i<2;++i) {
        size_t n=strlen(lot),k=strlen(fins[i]);
        if (n>k && !strcmp(lot+n-k,fins[i]) && !strncmp(lot,tarif,n-k) &&
            !strcmp(tarif+n-k,"і")) return true;
    }
    return false;
}

static RefIR atelier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<5 || r->n%2==0 || !cible(r,"часу хвилин") || !demande(r,"всі усі") ||
        !demande_nom(r,x->nom) || !demande(r,"перешнурити") || !avant_fait(r,1,"перешнурити")) return 0;
    unsigned n=(r->n-1)/2;
    if (x[n].debut>=r->question || x[n+1].debut<=r->question) return 0;
    const char *types[TERMES_MAX]={0};
    RefIR somme=r->zero;
    for (unsigned i=1;i<=n;++i) {
        unsigned debut=x[i].fin,fin=i==n?r->question:x[i+1].debut;
        if (strcmp(mot_recit(r->c,debut),"з") || strcmp(mot_recit(r->c,debut+1),"них") ||
            !entier(r,x[i].valeur)) return 0;
        while (debut<fin && strcmp(mot_recit(r->c,debut),"перешнурені")) ++debut;
        if (debut+1>=fin) return 0;
        types[i]=mot_recit(r->c,debut+1);
        somme=ir_calcul(g,somme,'+',x[i].valeur);
    }
    if (!ir_controle(g,somme,'=',x->valeur)) return 0;
    RefIR total=r->zero;
    for (unsigned i=n+1;i<r->n;++i) {
        if (periode(x[i].forme)!=MINUTE) return 0;
        unsigned debut=i==n+1?r->question:x[i-1].fin,fin=x[i].debut;
        while (debut<fin && strcmp(mot_recit(r->c,debut),"на")) ++debut;
        ++debut;
        if (!strcmp(mot_recit(r->c,debut),"перешнурювання")) ++debut;
        if (debut>=fin) return 0;
        unsigned choisi=0;
        for (unsigned k=1;k<=n;++k) {
            if (!types[k] || !meme_type(types[k],mot_recit(r->c,debut))) continue;
            if (choisi) return 0;
            choisi=k;
        }
        if (!choisi) return 0;
        types[choisi]=NULL;
        RefIR duree=ir_calcul(g,x[choisi].valeur,'*',x[i].valeur);
        total=ir_calcul(g,total,'+',duree);
    }
    return total;
}

RefIR tarifs_etapes(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR resultat=facture(r);
    if (!resultat && !g->erreur) resultat=heures(r);
    if (!resultat && !g->erreur) resultat=hausses(r);
    if (!resultat && !g->erreur) resultat=atelier(r);
    return resultat;
}

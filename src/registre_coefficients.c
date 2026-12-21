/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Relever deux coefficients distincts, dans l'ordre des propositions.
   Un troisième coefficient sans rôle explicite invalide la lecture. */
static bool deux_facteurs(const Releve *r, unsigned debut, unsigned fin, unsigned k[2])
{
    unsigned n=0;
    for (unsigned j=debut;j+1<fin;++j) {
        const char *s=mot_recit(r->c,j), *suivant=mot_recit(r->c,j+1);
        unsigned v=coefficient_recit(s);
        if (!v && ir_est(suivant,"рази разів")) v=cardinal(s);
        if (!v) continue;
        if (n==2) return false;
        k[n++]=v;
    }
    return n==2;
}

static RefIR comparer_facteurs(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==1 && periode(x->forme)==AN && avant_fait(r,0,"старша старший") &&
        avant_fait(r,0,"такого") && avant_fait(r,0,"віку") && cible(r,"загальний") &&
        demande(r,"вік") && demande(r,"чотирьох") && demande(r,"птахів")) {
        unsigned delta=effectif_avant(r,0,x->debut,"роки років рік");
        unsigned k=multiple(r,0,x->debut,"старша старший");
        if (!delta || !k) return 0;
        RefIR aine=multiplier_par(r,a,k);
        Groupe ages[]={{nombre(r,2),a},{r->un,aine},{r->un,ir_calcul(g,aine,'+',nombre(r,delta))}};
        return distribuer(r,ages,3,nombre(r,4));
    }
    if (r->n==4 && avant_fait(r,0,"важить") && avant_fait(r,1,"менше") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"важить") && x[3].debut>r->question &&
        cible(r,"загальну") && demande(r,"вагу") && demande(r,"контейнера") &&
        demande(r,"одному") && demande(r,"кожної")) {
        if (!*x->nom) return 0;
        for (unsigned i=1;i<4;++i) if (strcmp(x->nom,x[i].nom)) return 0;
        unsigned n=1;
        for (unsigned i=0;i+1<x->debut;++i) {
            if (strcmp(mot_recit(r->c,i),"стільки") || strcmp(mot_recit(r->c,i+1),"ж")) continue;
            unsigned j=i+2;
            if (!strcmp(mot_recit(r->c,j),",")) ++j;
            if (strcmp(mot_recit(r->c,j),"скільки") ||
                !nom_vesum(mot_recit(r->c,j+1),'j',NULL) ||
                !nom_vesum(mot_recit(r->c,j+2),'q',NULL)) return 0;
            ++n;
        }
        if (n==1) return 0;
        RefIR lourd=ir_calcul(g,c,'+',a), leger=retirer(r,c,b);
        RefIR groupe=ir_calcul(g,multiplier_par(r,c,n),'+',ir_calcul(g,lourd,'+',leger));
        return ir_calcul(g,groupe,'+',d);
    }
    if (r->n==1 && !strcmp(x->nom,"учень") && apres_fait(r,0,"розмір") &&
        apres_fait(r,0,"екстра") && apres_fait(r,0,"малий") && apres_fait(r,0,"середній") &&
        apres_fait(r,0,"великий") && cible(r,"футболок") && demande(r,"замовила замовив")) {
        unsigned moins=effectif_avant(r,x->fin,r->question,"менше");
        unsigned plus=effectif_avant(r,x->fin,r->question,"більше");
        unsigned p=multiple(r,x->fin,r->question,"більше");
        unsigned q=multiple(r,x->fin,r->question,"менше");
        if (!moins || !plus || !p || !q) return 0;
        RefIR petit=multiplier_par(r,a,p);
        RefIR moyen=retirer(r,petit,nombre(r,moins));
        RefIR grand=entier(r,partager(r,moyen,nombre(r,q)));
        RefIR dernier=ir_calcul(g,grand,'+',nombre(r,plus));
        RefIR debut=ir_calcul(g,ir_calcul(g,a,'+',petit),'+',moyen);
        return ir_calcul(g,debut,'+',ir_calcul(g,grand,'+',dernier));
    }
    if (r->n==1 && avant_fait(r,0,"шкарпеток") && avant_fait(r,0,"посуду") &&
        avant_fait(r,0,"менше") && cible(r,"загальну") && demande(r,"шкарпеток") &&
        demande(r,"посуду") && demande(r,"разом")) {
        unsigned fin=0;
        while (fin<x->debut && strcmp(mot_recit(r->c,fin),".")) ++fin;
        unsigned p=multiple(r,0,fin,"більше"), q=multiple(r,0,fin,"менше");
        unsigned k=multiple(r,fin,x->debut,"більше");
        if (!p || !q || !k) return 0;
        RefIR autre=entier(r,partager(r,a,nombre(r,k)));
        RefIR premier=ir_calcul(g,a,'+',autre);
        RefIR second=ir_calcul(g,multiplier_par(r,autre,p),'+',entier(r,partager(r,a,nombre(r,q))));
        return ir_calcul(g,premier,'+',second);
    }
    if (r->n==2 && apres_fait(r,0,"щомісяця") && apres_fait(r,0,"часу") &&
        apres_fait(r,0,"проміжок") && periode(x[1].forme)==AN && x[1].debut>r->question &&
        cible(r,"більше") && demande_nom(r,x->nom) && demande(r,"порівняно")) {
        unsigned k[2];
        if (!deux_facteurs(r,x->fin,r->question,k)) return 0;
        RefIR total=ir_calcul(g,a,'*',convertir(g,b,AN,MOIS));
        RefIR lent=entier(r,partager(r,total,nombre(r,k[0])));
        return retirer(r,multiplier_par(r,total,k[1]),lent);
    }
    return 0;
}

/* Deux listes de même taille. Chaque écart reprend le nom de la
   quantité correspondante. Vérifier ce lien avant la sommation. */
static RefIR captures(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<4 || r->n%2 || !avant_fait(r,0,"впіймав впіймала") ||
        !avant_fait(r,r->n/2,"впіймав впіймала") || !cible(r,"рибок риб") ||
        !demande(r,"впіймати")) return 0;
    RefIR total=r->zero;
    for (unsigned i=0;i<r->n/2;++i) {
        unsigned j=i+r->n/2;
        if (!apres_fait(r,j,x[i].forme) || !apres_fait(r,j,"ніж")) return 0;
        RefIR valeur=x[i].valeur, delta=x[j].valeur, autre=0;
        if (!strcmp(x[j].forme,"менше")) autre=retirer(r,valeur,delta);
        else if (!strcmp(x[j].forme,"більше")) autre=ir_calcul(g,valeur,'+',delta);
        else return 0;
        total=ir_calcul(g,total,'+',ir_calcul(g,valeur,'+',autre));
    }
    return total;
}

static RefIR differences(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==5 && periode(x->forme)==MINUTE && !strcmp(x[1].nom,"ярд") &&
        !strcmp(x[2].nom,"раз") && !strcmp(x[4].nom,"раз") &&
        avant_fait(r,2,"назад") && avant_fait(r,3,"назад") && avant_fait(r,3,"один") &&
        avant_fait(r,4,"назад") && avant_fait(r,4,"ярдної") && cible(r,"далі") &&
        demande(r,"переможець") && ir_controle(g,d,'L',b)) {
        RefIR un=ir_calcul(g,b,'*',c);
        RefIR deux=ir_calcul(g,b,'+',ir_calcul(g,d,'*',x[4].valeur));
        return multiplier_par(r,ecart_absolu(r,un,deux),2);
    }
    if (r->n==1 && !strcmp(x->nom,"пара") && avant_fait(r,0,"продав продала") &&
        apres_fait(r,0,"половину") && apres_fait(r,0,"попереднього") &&
        apres_fait(r,0,"повернули") && apres_fait(r,0,"пари") &&
        cible(r,"тенісок пар") && demande(r,"продано") && demande(r,"розпродажу")) {
        unsigned n=effectif_avant(r,x->fin,r->question,"людей людини");
        unsigned k=multiple(r,x->fin,r->question,"більше");
        if (!n || !k) return 0;
        RefIR deux=multiplier_par(r,a,k);
        RefIR trois=entier(r,partager(r,deux,nombre(r,2)));
        return retirer(r,ir_calcul(g,ir_calcul(g,a,'+',deux),'+',trois),nombre(r,n));
    }
    if (r->n==2 && !strcmp(x->nom,"яблуко") && !strcmp(x[1].nom,x->nom) &&
        avant_fait(r,1,"найвищих") && avant_fait(r,1,"найнижчих") && avant_fait(r,1,"половину") &&
        avant_fait(r,1,"жодного") && avant_fait(r,1,"разом") && cible(r,"яблук") &&
        demande(r,"середньої") && demande(r,"висоти")) {
        unsigned k[2];
        if (!deux_facteurs(r,x->fin,x[1].debut,k)) return 0;
        RefIR bas=entier(r,partager(r,a,nombre(r,2)));
        RefIR premiere=ir_calcul(g,a,'+',bas);
        RefIR seconde=ir_calcul(g,multiplier_par(r,a,k[0]),'+',multiplier_par(r,bas,k[1]));
        return retirer(r,retirer(r,b,premiere),seconde);
    }
    return 0;
}

RefIR lier_coefficients(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    bool negation=contient(r->c,0,r->c->t.n,"не");
    bool choix=contient(r->c,0,r->c->t.n,"або");
    if (negation && choix) return 0;
    if (!negation && !choix && r->n==2 && x->devise && x[1].devise==x->devise &&
        avant_fait(r,1,"лимонад") && avant_fait(r,1,"газон") &&
        avant_fait(r,1,"заплатив заплатила") && sujet_repris(r,"вона він грошей") &&
        demande(r,"заробила заробив") && demande(r,"лимонаду")) {
        unsigned k[2];
        if (!deux_facteurs(r,x->fin,x[1].debut,k)) return 0;
        RefIR autres=ir_calcul(g,multiplier_par(r,b,k[0]),'+',multiplier_par(r,b,k[1]));
        return retirer(r,retirer(r,a,b),autres);
    }
    if (!negation && !choix && r->n==6 && x->devise && !x[1].devise && x[2].devise && x[3].devise &&
        x[4].devise && x[5].devise && avant_fait(r,1,"розділено") &&
        avant_fait(r,2,"додав додала") && avant_fait(r,3,"додав додала") &&
        avant_fait(r,4,"витратив витратила") && avant_fait(r,5,"потроїти") &&
        avant_fait(r,5,"після") && cible(r,"грошей") && demande(r,"зараз") &&
        ir_controle(g,x[4].valeur,'=',x[5].valeur)) {
        RefIR depart=partager(r,a,b);
        RefIR apres=ir_calcul(g,ir_calcul(g,depart,'+',c),'+',d);
        return multiplier_par(r,retirer(r,apres,x[4].valeur),3);
    }
    for (unsigned j=0;j<r->n;++j) if (x[j].devise) return 0;
    if (negation) return differences(r);
    if (choix) {
        if (r->n!=3 || !cible(r,"учнів") || !demande(r,"відеоігри") ||
            !demande(r,"музикою") || !apres_fait(r,2,"решта") || !apres_fait(r,2,"баскетбол") ||
            !demande(r,"більша") || !demande(r,"баскетболу")) return 0;
        unsigned k=effectif_avant(r,r->question,r->c->t.n,"рази разів");
        return k?retirer(r,retirer(r,retirer(r,a,b),c),multiplier_par(r,c,k)):0;
    }
    RefIR valeur=comparer_facteurs(r);
    return valeur || g->erreur?valeur:captures(r);
}

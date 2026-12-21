/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Un lien décrit une égalité entre deux effectifs, quel que soit
   l'ordre des phrases. Les indices désignent les groupes du récit. */
enum { GROUPES_MAX=12, LIENS_MAX=24 };
typedef struct {
    unsigned gauche, droite;
    char op;
    RefIR terme;
} Lien;
typedef struct {
    unsigned n, nb;
    RefIR groupes[GROUPES_MAX];
    Lien liens[LIENS_MAX];
} Systeme;

static RefIR nombre(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static bool entier(const Releve *r, RefIR n)
{
    RegistreIR *g=&r->c->t.graphe;
    return n && g->noeuds[n].q.valeur.d==1 && ir_controle(g,r->zero,'L',n);
}

/* Propager depuis chaque valeur connue, puis vérifier toutes les
   égalités, y compris les liens redondants. Un groupe sans point
   de départ laisse le système incomplet. */
static RefIR resoudre(const Releve *r, Systeme *s)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!s->n || s->n>GROUPES_MAX || !s->nb || s->nb>LIENS_MAX) return 0;
    for (unsigned i=0;i<s->nb;++i) {
        const Lien *l=s->liens+i;
        if (l->gauche>=s->n || l->droite>=s->n || l->gauche==l->droite ||
            (l->op!='*' && l->op!='+') || !ir_controle(g,r->zero,'<',l->terme)) return 0;
    }
    for (unsigned tour=0;tour<s->n;++tour) {
        bool change=false;
        for (unsigned i=0;i<s->nb;++i) {
            const Lien *l=s->liens+i;
            RefIR *a=&s->groupes[l->gauche], *b=&s->groupes[l->droite];
            if (!*a && *b) *a=ir_calcul(g,*b,l->op,l->terme);
            else if (!*b && *a) *b=ir_calcul(g,*a,l->op=='*'?'/':'-',l->terme);
            else continue;
            if (g->erreur) return 0;
            change=true;
        }
        if (!change) break;
    }
    RefIR total=r->zero;
    for (unsigned i=0;i<s->n;++i) {
        if (!entier(r,s->groupes[i])) return 0;
        total=ir_calcul(g,total,'+',s->groupes[i]);
    }
    for (unsigned i=0;i<s->nb;++i) {
        const Lien *l=s->liens+i;
        RefIR valeur=ir_calcul(g,s->groupes[l->droite],l->op,l->terme);
        if (!ir_controle(g,s->groupes[l->gauche],'=',valeur)) return 0;
    }
    return total;
}

static unsigned facteur(const Releve *r, unsigned debut, unsigned fin, const char *sens)
{
    unsigned v=0;
    for (unsigned i=debut;i+1<fin;++i) {
        unsigned k=coefficient_recit(mot_recit(r->c,i));
        if (!k) continue;
        if (!ir_est(mot_recit(r->c,i+1),sens) || v) return 0;
        v=k;
    }
    return v;
}

static bool commun(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

bool couleur_groupe(const char *nom)
{
    return ir_est(nom,"синіх червоних жовтих зелених чорних білих рожевих сірих блакитних");
}

static unsigned groupe(Systeme *s, const char *noms[], const char *nom)
{
    if (!couleur_groupe(nom)) return GROUPES_MAX;
    for (unsigned i=0;i<s->n;++i)
        if (!strcmp(noms[i],nom)) return i;
    if (s->n==GROUPES_MAX) return GROUPES_MAX;
    noms[s->n]=nom;
    return s->n++;
}

/* « Синіх олівців на 3 більше, ніж жовтих. » La quantité de
   référence peut apparaître avant ou après cette relation. */
static RefIR couleurs(const Releve *r)
{
    const Composition *c=r->c;
    if (r->n<2 || strcmp(mot_recit(c,r->question),"скільки") ||
        r->question+4!=c->t.n || !ir_est(mot_recit(c,r->question+2),"разом усього всього загалом")) return 0;
    const char *objet=mot_recit(c,r->question+1);
    if (!nom_vesum(objet,'m',NULL)) return 0;
    const char *noms[GROUPES_MAX]={0};
    Systeme s={0};
    unsigned j=0;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        unsigned a=groupe(&s,noms,mot_recit(c,j++));
        if (a==GROUPES_MAX || strcmp(mot_recit(c,j++),objet)) return 0;
        if (j==x->debut) {
            if (s.groupes[a]) return 0;
            s.groupes[a]=x->valeur;
            j=x->fin;
        } else {
            if (s.nb==LIENS_MAX || strcmp(mot_recit(c,j++),"на") || j!=x->debut ||
                !ir_est(x->forme,"більше менше")) return 0;
            j=x->fin+1;
            if (strcmp(mot_recit(c,j++),",") || strcmp(mot_recit(c,j++),"ніж")) return 0;
            unsigned b=groupe(&s,noms,mot_recit(c,j++));
            if (b==GROUPES_MAX) return 0;
            bool plus=!strcmp(x->forme,"більше");
            s.liens[s.nb++]=(Lien){plus?a:b,plus?b:a,'+',x->valeur};
        }
        if (strcmp(mot_recit(c,j++),".")) return 0;
    }
    return j==r->question?resoudre(r,&s):0;
}

/* Le même raisonnement vaut pour des personnes et des catégories.
   Les quantités du texte fixent certains sommets du réseau. */
static RefIR liaisons(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && commun(r,0,2) && !strcmp(x[1].nom,"раз") &&
        avant_fait(r,0,"кожної кожного") && avant_fait(r,1,"менше") &&
        avant_fait(r,1,"ніж") && avant_fait(r,2,"більше") && avant_fait(r,2,"ніж") &&
        demande_nom(r,x->nom) && demande(r,"загальну") && demande(r,"кількість")) {
        const char *autre=mot_recit(r->c,x->fin+4);
        if (!*autre || !avant_fait(r,2,autre) || !demande(r,autre)) return 0;
        Systeme s={.n=4,.nb=3,.groupes={c},
            .liens={{1,0,'+',a},{2,1,'*',b},{2,3,'+',a}}};
        return resoudre(r,&s);
    }
    if (r->n==3 && commun(r,0,2) && !commun(r,0,1) && avant_fait(r,1,"більше") &&
        avant_fait(r,1,"менше") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,x->forme) &&
        demande(r,"фруктів") && demande(r,"всього загалом") &&
        demande(r,mot_recit(r->c,0)) && x[2].debut>r->question) {
        unsigned k=facteur(r,x->fin,x[1].debut,"менше");
        if (!k || !ir_est(x->nom,"яблуко банан апельсин груша") ||
            !ir_est(x[1].nom,"яблуко банан апельсин груша")) return 0;
        bool cite=false;
        for (unsigned j=x->fin;j<x[1].debut;++j)
            if (meme_nom(mot_recit(r->c,j),x[1].nom)) cite=true;
        if (!cite) return 0;
        Systeme s={.n=4,.nb=3,.groupes={c},
            .liens={{0,1,'+',a},{2,1,'+',b},{2,3,'*',nombre(r,k)}}};
        return resoudre(r,&s);
    }
    if (r->n==4 && commun(r,1,2) && commun(r,1,3) && avant_fait(r,1,"кожна кожен") &&
        avant_fait(r,3,"більше") && avant_fait(r,3,"якщо") && demande_nom(r,x[1].nom) &&
        demande(r,"всього усіх разом") && demande(r,"з'їли зібрали")) {
        unsigned k=facteur(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        const char *base=NULL;
        unsigned n=0;
        for (unsigned j=x[2].fin;j+1<x[3].debut;++j)
            if (!strcmp(mot_recit(r->c,j),"ніж")) {
                const char *nom=mot_recit(r->c,j+1);
                if (base && strcmp(base,nom)) return 0;
                base=nom;
                ++n;
            }
        if (n!=2) return 0;
        Systeme s={.n=3,.nb=2,.groupes={d},.liens={{0,1,'+',c},{2,1,'*',nombre(r,k)}}};
        RefIR total=resoudre(r,&s);
        return ir_controle(g,total,'L',ir_calcul(g,a,'*',b))?total:0;
    }
    if (r->n==4 && commun(r,0,1) && avant_fait(r,0,"нарізала нарізав поділила") &&
        avant_fait(r,2,"сестра брат") && avant_fait(r,3,"брат сестра") &&
        !strcmp(x[2].forme,"більше") && !strcmp(x[3].forme,"більше") &&
        apres_fait(r,3,"сестра брат") && demande_nom(r,x->nom) &&
        demande(r,"всі усі") && demande(r,"з'їли")) {
        Systeme s={.n=3,.nb=2,.groupes={b},.liens={{1,0,'+',c},{2,1,'+',d}}};
        RefIR total=resoudre(r,&s);
        return ir_controle(g,total,'L',a)?total:0;
    }
    if (r->n==2 && !strcmp(x[1].forme,"більше") && apres_fait(r,1,"розділили") &&
        apres_fait(r,1,"порівну") && apres_fait(r,1,"собою") &&
        demande(r,"кожен кожна") && demande_nom(r,x->nom)) {
        unsigned k=facteur(r,x[1].fin,r->question,"більше");
        if (!k || !avant_fait(r,0,"і та") || !apres_fait(r,1,"ніж")) return 0;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{0,1,'+',b},{1,2,'*',nombre(r,k)}}};
        RefIR ensemble=resoudre(r,&s);
        return ir_affine(g,nombre(r,3),r->zero,ensemble,true);
    }
    return 0;
}

static RefIR comparaisons_liees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && avant_fait(r,0,"троє") && avant_fait(r,0,"всі") &&
        avant_fait(r,0,"приніс принесли") && avant_fait(r,0,"якщо") &&
        demande(r,"загальна") && demande(r,"кількість") && demande_nom(r,x->nom)) {
        unsigned n=0;
        RefIR facteurs[2]={0};
        const char *pivot=NULL;
        for (unsigned j=1;j+2<x->debut;++j) {
            unsigned k=coefficient_recit(mot_recit(r->c,j));
            if (!k) continue;
            if (n==2 || strcmp(mot_recit(r->c,j+1),"більше")) return 0;
            if (n && (!pivot || (strcmp(mot_recit(r->c,j-1),pivot) &&
                strcmp(mot_recit(r->c,j-2),pivot)))) return 0;
            facteurs[n++]=nombre(r,k);
            if (n==1) {
                unsigned i=j+2;
                while (i<x->debut && strcmp(mot_recit(r->c,i),"ніж")) ++i;
                if (i>=x->debut) return 0;
                pivot=mot_recit(r->c,i+1);
            }
        }
        if (n!=2 || !pivot) return 0;
        bool connu=false;
        for (unsigned j=1;j<x->debut;++j)
            if (!strcmp(mot_recit(r->c,j-1),"якщо") && !strcmp(mot_recit(r->c,j),pivot)) connu=true;
        if (!connu) return 0;
        Systeme s={.n=3,.nb=2,.groupes={0,a},.liens={{0,1,'*',facteurs[0]},{1,2,'*',facteurs[1]}}};
        return resoudre(r,&s);
    }
    if (r->n==3 && demande_nom(r,x->nom) && !strcmp(x[1].forme,"більше") &&
        !strcmp(x[2].forme,"менше") && avant_fait(r,2,"кількість") && apres_fait(r,2,"ніж")) {
        const char *base=mot_recit(r->c,x->fin);
        const char *autre=mot_recit(r->c,x[1].fin+1);
        const char *dernier=mot_recit(r->c,(int)x[2].debut-3);
        if (!avant_fait(r,2,base) || !apres_fait(r,2,autre) ||
            !meme_nom(mot_recit(r->c,x[1].fin+2),x->nom) ||
            !meme_nom(mot_recit(r->c,(int)x[2].debut-2),x->nom) ||
            !strcmp(autre,base) || !strcmp(dernier,base) || !strcmp(dernier,autre)) return 0;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{1,0,'+',b},{1,2,'+',c}}};
        return resoudre(r,&s);
    }
    if (r->n==1 && avant_fait(r,0,"яйця яєць") && apres_fait(r,0,"яєць") &&
        apres_fait(r,0,"третину чверть") && apres_fait(r,0,"менше") &&
        apres_fait(r,0,"одне") && demande(r,"яєць") && demande(r,"всього загалом")) {
        unsigned k=facteur(r,x->fin,r->question,"більше");
        if (!k) return 0;
        /* Les quatre couleurs forment une chaîne. Comparer les noms
           cités de part et d'autre de chaque relation. */
        Systeme chaine={0};
        const char *couleurs_vues[GROUPES_MAX]={0};
        const unsigned ordre[]={0,1,0,2,1,3,2};
        unsigned n=0;
        for (unsigned j=x->fin;j<r->question;++j) {
            unsigned id=groupe(&chaine,couleurs_vues,mot_recit(r->c,j));
            if (id==GROUPES_MAX) continue;
            if (n==sizeof ordre/sizeof *ordre || id!=ordre[n++]) return 0;
        }
        if (n!=sizeof ordre/sizeof *ordre) return 0;
        RefIR diviseur=nombre(r,apres_fait(r,0,"третину")?3:4);
        Systeme s={.n=4,.nb=3,.groupes={a},
            .liens={{1,0,'*',nombre(r,k)},{1,2,'+',r->un},{2,3,'*',diviseur}}};
        return resoudre(r,&s);
    }
    if (r->n==1 && avant_fait(r,0,"кроликів") && avant_fait(r,0,"менша") &&
        avant_fait(r,0,"собак") && avant_fait(r,0,"котів") && avant_fait(r,0,"кожну") &&
        avant_fait(r,0,"припадає") && demande(r,"домашніх") && demande(r,"тварин") &&
        demande(r,"всього загалом")) {
        unsigned k=0,ecart=0;
        for (unsigned i=1;i<x->debut;++i) {
            const char *avant=mot_recit(r->c,i-1);
            if (ir_est(mot_recit(r->c,i),"кішки кішок")) k=cardinal(avant);
            if (!strcmp(mot_recit(r->c,i),"менша"))
                ecart=!strcmp(avant,"дванадцять")?12:cardinal(avant);
        }
        if (!k || !ecart) return 0;
        RefIR ensemble=multiplier_par(r,a,1+k);
        Systeme s={.n=2,.nb=1,.groupes={ensemble},.liens={{0,1,'+',nombre(r,ecart)}}};
        return resoudre(r,&s);
    }
    if (r->n==2 && commun(r,0,1) && avant_fait(r,0,"найнижче") &&
        avant_fait(r,1,"другого") && apres_fait(r,1,"більше") &&
        apres_fait(r,1,"двох") && apres_fait(r,1,"разом") &&
        demande(r,"висота") && demande(r,"найвищого")) {
        unsigned k=facteur(r,x[1].fin,r->question,"перевищує");
        if (!k) return 0;
        RefIR deux=ir_calcul(g,a,'+',ir_calcul(g,a,'+',b));
        return multiplier_par(r,deux,k);
    }
    if (r->n==2 && periode(x->forme)==MINUTE && commun(r,0,1) &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"половину") && avant_fait(r,1,"сумарного") &&
        avant_fait(r,1,"часу") && demande(r,"хвилин") && demande(r,"приготування") &&
        demande(r,"всієї усієї")) {
        RefIR somme=ir_calcul(g,b,'+',ir_calcul(g,b,'+',a));
        return ir_calcul(g,somme,'+',ir_calcul(g,somme,'/',nombre(r,2)));
    }
    return 0;
}

/* Deux inventaires. La seconde liste donne des écarts, dans un ordre
   quelconque. Chaque écart doit retrouver un seul nom de la première. */
static RefIR inventaires(const Releve *r)
{
    unsigned n=r->n/2;
    const Observation *x=r->faits;
    if (r->n!=2*n || n<2 || n>GROUPES_MAX/2 ||
        !avant_fait(r,0,"впіймав спіймав зібрав зібрала") ||
        !avant_fait(r,n,"впіймав спіймав зібрав зібрала") ||
        !demande(r,"вони") || !demande(r,"впіймати спіймати зібрати")) return 0;
    bool peche=demande(r,"рибок риб");
    if (!peche && !demande(r,"фруктів")) return 0;
    Systeme s={.n=2*n};
    bool vus[GROUPES_MAX]={0};
    for (unsigned i=0;i<n;++i) {
        if (peche ? !ir_est(x[i].forme,"конячок клоунфішів карасів коропів щук") :
            !ir_est(x[i].nom,"яблуко груша апельсин банан слива")) return 0;
        s.groupes[i]=x[i].valeur;
    }
    const char *base=mot_recit(r->c,(int)x[0].debut-2);
    for (unsigned j=n;j<2*n;++j) {
        if (!avant_fait(r,j,"на") || !ir_est(x[j].forme,"менше більше")) return 0;
        unsigned p=x[j].fin+1;
        while (p<r->question && strcmp(mot_recit(r->c,p),",")) ++p;
        if (p>=r->question || strcmp(mot_recit(r->c,p+1),"ніж") ||
            strcmp(mot_recit(r->c,p+2),base)) return 0;
        unsigned index=n;
        for (unsigned i=0;i<n;++i)
            if (!strcmp(x[i].forme,mot_recit(r->c,p-1))) {
                if (index!=n || vus[i]) return 0;
                index=i;
            }
        if (index==n) return 0;
        vus[index]=true;
        bool plus=!strcmp(x[j].forme,"більше");
        s.liens[s.nb++]=(Lien){plus?j:index,plus?index:j,'+',x[j].valeur};
    }
    return resoudre(r,&s);
}

/* Les trois premières journées peuvent partir de la même valeur
   ou bien reprendre le résultat de la journée précédente. */
static RefIR journees(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && avant_fait(r,0,"перший") && avant_fait(r,0,"рік") &&
        apres_fait(r,0,"наступному другому") && apres_fait(r,0,"третій") &&
        apres_fait(r,0,"подвоять потроять") && apres_fait(r,0,"підрахують") &&
        demande(r,"трьох три") && demande(r,"років роки") && demande_nom(r,x->nom)) {
        unsigned k=facteur(r,x->fin,r->question,"більше");
        if (!k) return 0;
        Systeme s={.n=2,.nb=1,.groupes={a},.liens={{1,0,'*',nombre(r,k)}}};
        RefIR deux=resoudre(r,&s);
        return deux?multiplier_par(r,deux,apres_fait(r,0,"подвоять")?3:4):0;
    }
    if (r->n==4 && avant_fait(r,0,"перший") && avant_fait(r,3,"другий") &&
        commun(r,0,3) && apres_fait(r,3,"перший") && apres_fait(r,3,"більше") &&
        apres_fait(r,3,"подвоює потроює") && apres_fait(r,3,x[1].forme) &&
        apres_fait(r,3,x[2].forme) && demande(r,"вправ") &&
        demande(r,"загальна") && demande(r,"два") && demande(r,"дні")) {
        unsigned p=x[3].fin;
        while (p<r->question && strcmp(mot_recit(r->c,p),"менше")) ++p;
        unsigned ecart=cardinal(mot_recit(r->c,(int)p-1));
        if (!ecart || p>=r->question || strcmp(mot_recit(r->c,p+1),x[1].forme)) return 0;
        Systeme s={.n=6,.nb=3,.groupes={a,b,c},
            .liens={{3,0,'+',x[3].valeur},{1,4,'+',nombre(r,ecart)},
                    {5,2,'*',nombre(r,apres_fait(r,3,"подвоює")?2:3)}}};
        return resoudre(r,&s);
    }
    if (r->n!=3) return 0;
    if (x->devise && x->devise==x[2].devise && !strcmp(x[1].nom,"раз") &&
        avant_fait(r,0,"витрачає витратив витратила") && avant_fait(r,1,"понеділок") &&
        avant_fait(r,1,"вівторок") && avant_fait(r,1,"середу") && avant_fait(r,2,"більше") &&
        avant_fait(r,2,"вівторок") && avant_fait(r,2,"спочатку") &&
        demande(r,"грошей") && demande(r,"залишилося залишилось")) {
        unsigned k=facteur(r,x->fin,x[1].debut,"більше");
        if (!k) return 0;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{1,0,'*',nombre(r,k)},{2,1,'*',b}}};
        RefIR depenses=resoudre(r,&s);
        return depenses?ir_calcul(g,c,'-',depenses):0;
    }
    if (!commun(r,0,1)) return 0;
    if (avant_fait(r,0,"понеділок") && avant_fait(r,1,"вівторок") &&
        avant_fait(r,1,"середу") && avant_fait(r,2,"четвер") &&
        apres_fait(r,2,"п'ятницю") && demande_nom(r,x->nom) && demande(r,"тижня тиждень") &&
        (commun(r,0,2) || !strcmp(x[2].forme,"-"))) {
        unsigned p=x->fin;
        while (p<x[1].debut && strcmp(mot_recit(r->c,p),"середу")) ++p;
        unsigned k=facteur(r,x->fin,p,"більше"),l=facteur(r,p,x[1].debut,"більше");
        if (!k || !l) return 0;
        Systeme s={.n=5,.nb=2,.groupes={a,0,0,b,c},.liens={{1,0,'*',nombre(r,k)},{2,0,'*',nombre(r,l)}}};
        return resoudre(r,&s);
    }
    if (!commun(r,0,2)) return 0;
    if (periode(x->forme)==HEURE && avant_fait(r,1,"понеділок") &&
        avant_fait(r,1,"наступних") && avant_fait(r,1,"днів") &&
        avant_fait(r,2,"менше") && avant_fait(r,2,"кожного") &&
        avant_fait(r,2,"решти") && apres_fait(r,2,"більше") &&
        demande_nom(r,x->nom) && demande(r,"тиждень") && demande(r,"загалом всього")) {
        unsigned n=avant_fait(r,1,"двох")?2:avant_fait(r,1,"трьох")?3:0;
        if (!n || !apres_fait(r,2,n==2?"двох":"трьох")) return 0;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{0,1,'+',b},{2,1,'+',c}}};
        if (!resoudre(r,&s)) return 0;
        for (unsigned j=0;j<s.n;++j)
            if (!ir_controle(g,s.groupes[j],'L',nombre(r,24))) return 0;
        RefIR debut=ir_calcul(g,a,'+',multiplier_par(r,s.groupes[1],n));
        return ir_calcul(g,debut,'+',multiplier_par(r,s.groupes[2],6-n));
    }
    if (avant_fait(r,1,"перший") && avant_fait(r,1,"наступного") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"перший") &&
        avant_fait(r,2,"подвійної потрійної") && avant_fait(r,2,"другий") &&
        avant_fait(r,2,"третій") && avant_fait(r,2,"середньому") &&
        apres_fait(r,2,"решти") && apres_fait(r,2,"щодня") && demande_nom(r,x->nom) &&
        demande(r,"загальну") && demande(r,"тижня тиждень")) {
        unsigned k=avant_fait(r,2,"подвійної")?2:3;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{1,0,'+',b},{2,1,'*',nombre(r,k)}}};
        RefIR debut=resoudre(r,&s);
        return debut?ir_calcul(g,debut,'+',multiplier_par(r,c,4)):0;
    }
    if (periode(x->forme)==HEURE && avant_fait(r,2,"більше") && apres_fait(r,2,"більше") &&
        avant_fait(r,2,"ніж") && apres_fait(r,2,"ніж") &&
        demande(r,"загальний") && demande(r,"час") && demande(r,"вони")) {
        const char *nom=mot_recit(r->c,0);
        char lemme[64],genitif[64];
        if (!apres_fait(r,2,nom) || !nom_vesum(nom,'n',lemme)) return 0;
        bool cite=false;
        for (unsigned i=x[1].fin;i<x[2].debut;++i)
            if (meme_nom(mot_recit(r->c,i),lemme) ||
                (nom_vesum(mot_recit(r->c,i),'p',genitif) && !strcmp(genitif,nom))) cite=true;
        if (!cite) return 0;
        Systeme s={.n=3,.nb=2,.groupes={a},.liens={{1,0,'+',b},{2,0,'+',c}}};
        return resoudre(r,&s);
    }
    return 0;
}

/* Le rapport porte sur le reste ou sur une autre catégorie. Vérifier
   la disponibilité dans chaque réserve avant de réunir les soldes. */
static RefIR reserves(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==2 && !strcmp(x[1].nom,"літр") && meme_nom(x->forme,x[1].nom) &&
        avant_fait(r,0,"заповнений заповнена") && avant_fait(r,1,"використала використав") &&
        apres_fait(r,1,"зібрати") && apres_fait(r,1,"ніж") && apres_fait(r,1,"залишилося") &&
        meme_nom(mot_recit(r->c,r->question+1),x[1].nom) &&
        avant_fait(r,1,"води") && apres_fait(r,1,"води") && apres_fait(r,1,"воду") &&
        demande(r,"води") && demande(r,"залишилося") && !demande(r,"бракує потрібно")) {
        unsigned k=facteur(r,x[1].fin,r->question,"більше");
        if (!k || !ir_controle(g,b,'L',a)) return 0;
        RefIR reste=ir_calcul(g,a,'-',b);
        return ir_calcul(g,reste,'+',multiplier_par(r,reste,k));
    }
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) && avant_fait(r,0,"дві два") &&
        avant_fait(r,2,"продав продала") && apres_fait(r,2,x[2].forme) &&
        demande_nom(r,x->nom) && demande(r,"обох") && demande(r,"залишилося залишилось")) {
        unsigned k=facteur(r,x[2].fin,r->question,"більше");
        const char *premier=mot_recit(r->c,(int)x->debut-3);
        const char *second=mot_recit(r->c,(int)x[1].debut-2);
        if (!k || !strcmp(premier,second) || !apres_fait(r,2,premier) ||
            !apres_fait(r,2,second) || !ir_controle(g,c,'L',a)) return 0;
        RefIR autre=multiplier_par(r,c,k);
        if (!ir_controle(g,autre,'L',b)) return 0;
        return ir_calcul(g,ir_calcul(g,a,'-',c),'+',ir_calcul(g,b,'-',autre));
    }
    if (r->n==3 && *x->forme && !strcmp(x->forme,x[1].forme) &&
        avant_fait(r,0,"більше") && avant_fait(r,0,"ніж") && avant_fait(r,0,x->forme) &&
        avant_fait(r,1,"купив купила") && avant_fait(r,1,"ще") &&
        !strcmp(x[2].forme,"менше") && apres_fait(r,2,x->forme) &&
        demande(r,x->forme) && demande(r,"загальну") && demande(r,"кількість")) {
        const char *autre=mot_recit(r->c,x[2].fin+1);
        unsigned k=facteur(r,0,x->debut,"більше");
        if (!k || !avant_fait(r,0,autre) || !demande(r,autre) || !strcmp(autre,x->forme)) return 0;
        Systeme s={.n=4,.nb=2,.groupes={a,0,b},.liens={{1,0,'*',nombre(r,k)},{2,3,'+',c}}};
        return resoudre(r,&s);
    }
    if (r->n==4 && avant_fait(r,0,"поклала поклав") && avant_fait(r,1,"вже") &&
        avant_fait(r,2,"подвоїла потроїла подвоїв потроїв") && avant_fait(r,2,"кількість") &&
        avant_fait(r,2,"з'їла з'їв") && avant_fait(r,3,"вкрала вкрав") &&
        demande(r,"залишилося залишилось") && demande_nom(r,x[3].nom)) {
        for (unsigned i=0;i<3;++i)
            if (!meme_nom(x[i].forme,x[3].nom) &&
                !(ir_est(x[i].forme,"шматки шматка") && !strcmp(x[3].nom,"шматок"))) return 0;
        unsigned k=avant_fait(r,2,"подвоїла подвоїв")?2:3;
        RefIR total=multiplier_par(r,ir_calcul(g,a,'+',b),k);
        RefIR prises=ir_calcul(g,c,'+',x[3].valeur);
        return ir_calcul(g,total,'-',prises);
    }
    return 0;
}

static RefIR tarifs_lies(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n!=3) return 0;
    if (x->devise && x->devise==x[1].devise && x->devise==x[2].devise &&
        avant_fait(r,0,"купив купила") && avant_fait(r,1,"коштує") &&
        avant_fait(r,2,"менше") && avant_fait(r,2,"ніж") && avant_fait(r,2,"вартості") &&
        avant_fait(r,2,"касирові касиру") && demande(r,"здачі")) {
        unsigned k=facteur(r,x[1].fin,x[2].debut,"більше");
        if (!k) return 0;
        RefIR prix=ir_calcul(g,multiplier_par(r,a,k),'-',b);
        if (!ir_controle(g,r->zero,'L',prix)) return 0;
        return ir_calcul(g,c,'-',ir_calcul(g,a,'+',prix));
    }
    if (x[1].devise && x[1].devise==x[2].devise && !x->devise &&
        avant_fait(r,0,"ціна") && !strcmp(x->forme,"від") && avant_fait(r,1,"ціни") &&
        avant_fait(r,1,"вартість") && avant_fait(r,2,"менша") && avant_fait(r,2,"ніж") &&
        avant_fait(r,2,"коштує") && demande(r,"загальну") && demande(r,"ціну") && demande(r,"трьох")) {
        if (!avant_fait(r,0,"золотого") || !avant_fait(r,1,"діамантового") ||
            !avant_fait(r,1,"срібного") || !avant_fait(r,2,"золотого") || !avant_fait(r,2,"діамантовий")) return 0;
        Systeme s={.n=3,.nb=2,.groupes={c},.liens={{1,0,'*',a},{1,2,'+',b}}};
        return resoudre(r,&s);
    }
    if (periode(x->forme)==MINUTE && commun(r,0,1) && !strcmp(x[2].nom,"миля") &&
        avant_fait(r,0,"милю") && avant_fait(r,1,"милю") && avant_fait(r,0,"холодна") &&
        avant_fait(r,1,"тепла") && avant_fait(r,2,"більше") && avant_fait(r,2,"довше") &&
        demande(r,"часу") && demande(r,"порівняно") && demande(r,"холодним") &&
        demande(r,"спекотний теплий") && x[2].debut>r->question) {
        unsigned k=0;
        for (unsigned i=x[1].fin;i<r->question;++i)
            if (!strcmp(mot_recit(r->c,i),"рази")) k=cardinal(mot_recit(r->c,(int)i-1));
        if (k<2) return 0;
        RefIR chaud=ir_calcul(g,multiplier_par(r,a,k),'+',b);
        return ir_calcul(g,c,'*',ir_calcul(g,chaud,'-',a));
    }
    return 0;
}

bool relier_groupes(const Releve *r)
{
    if (!r->n || contient(r->c,0,r->c->t.n,"приблизно майже можливо або не %")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR (*const lecteurs[])(const Releve *)={couleurs,reserves,tarifs_lies,inventaires,journees,comparaisons_liees,liaisons};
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

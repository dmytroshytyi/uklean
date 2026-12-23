/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_continu.h"
#include <stdlib.h>
#include <string.h>

static bool accepte(const ConditionPareto *c, const Rat *q)
{
    int k=comparer_rat(q[c->a],q[c->b]);
    switch (c->op) {
        case '<': return k<0;
        case '>': return k>0;
        case 'L': return k<=0;
        case 'G': return k>=0;
        case '!': return k!=0;
        default: return k==0;
    }
}

static Rat calcul(const ProgrammePareto *p, CalculPareto e, const Rat *q, unsigned i)
{
    if (e.op=='#') return e.k;
    if (e.op=='t') return p->tables[e.a][i];
    if (e.op=='x') {
        AxePareto x=p->axes[e.a];
        return rat_add(x.origine,rat_mul(x.pas,rat(i/x.rang%x.taille,1)));
    }
    Rat a=q[e.a];
    if (e.op=='^') {
        Rat y=rat(1,1);
        for (unsigned j=0;j<e.b;++j) y=rat_mul(y,a);
        return y;
    }
    Rat b=q[e.b];
    switch (e.op) {
        case '+': return rat_add(a,b);
        case '-': return rat_sub(a,b);
        case '*': return rat_mul(a,b);
        case '/': return rat_div(a,b);
        case '~': return rat_sub(rat(0,1),a);
        case 'a': return a.n<0?rat_sub(rat(0,1),a):a;
        case 'm': return comparer_rat(a,b)<0?a:b;
        case 'M': return comparer_rat(a,b)>0?a:b;
        default: return (Rat){0};
    }
}

/* Une égalité sur tous les critères conserve les deux décisions.
   Les objectifs sont ordonnés individuellement, sans poids implicites. */
static bool domine(const ProgrammePareto *p, const PointPareto *a, const PointPareto *b)
{
    bool strict=false;
    for (unsigned j=0;j<p->nb;++j) {
        int c=comparer_rat(a->y[j],b->y[j]);
        if (p->sens[j]=='-') c=-c;
        if (c<0) return false;
        if (c>0) strict=true;
    }
    return strict;
}

static void retenir(const ProgrammePareto *p, FrontPareto *f, const PointPareto *x)
{
    if (!p->enumerer) {
        for (unsigned i=0;i<f->n;++i)
            if (domine(p,f->points+i,x)) return;
        unsigned n=0;
        for (unsigned i=0;i<f->n;++i)
            if (!domine(p,x,f->points+i)) f->points[n++]=f->points[i];
        f->n=n;
    }
    f->points[f->n++]=*x;
}

static int resoudre(const ProgrammePareto *p, FrontPareto *f)
{
    unsigned admissibles=0;
    for (unsigned i=0;i<p->taille;++i) {
        Rat q[IR_MOTS+1]={0};
        unsigned k=0;
        for (unsigned j=1;j<=p->n;++j) {
            q[j]=calcul(p,p->calculs[j],q,i);
            if (!q[j].d) {
                fputs("Pareto. Division par zéro ou capacité arithmétique dépassée. Aucun résultat.\n",stderr);
                return 3;
            }
            /* Une garde fausse écarte le point avant la suite du calcul. */
            while (k<p->nc && p->conditions[k].fin==j)
                if (!accepte(p->conditions+k++,q)) goto suivant;
        }
        PointPareto x={0};
        for (unsigned j=0;j<p->na;++j) x.x[j]=q[p->axes[j].ref];
        for (unsigned j=0;j<p->nb;++j) x.y[j]=q[p->cibles[j]];
        ++admissibles;
        retenir(p,f,&x);
        suivant: ;
    }
    /* La vérification compare les points admissibles au front proposé.
       Ne jamais tronquer la grille, la liste des critères ou le front. */
    if ((!p->enumerer && admissibles*f->n*p->nb>4096) || p->taille*p->n>8192) {
        fputs("Pareto. Limite de vérification dépassée. Réduire la grille ou le nombre de critères.\n",stderr);
        return 3;
    }
    return 0;
}

static bool commence(const char *texte, size_t taille, const char *liste)
{
    while (*liste) {
        size_t n=strcspn(liste," ");
        if (taille>n && !memcmp(texte,liste,n) && strchr(".: \t\r\n",texte[n])) return true;
        liste+=n+(liste[n]!=0);
    }
    return false;
}

/* « Нехай » et « Обчисли » appartiennent aussi au lecteur historique
   des définitions. Chercher des constructions complètes ou des opérateurs
   propres au modèle, jamais un fragment de verbe dans le texte. */
static bool indices(const RecitIR *t)
{
    bool question=ir_est(ir_mot(t),"знайди знайдіть знайти обчисли обчисліть обчислити");
    for (unsigned j=1;j<t->n;++j) {
        const char *s=t->mots[j].texte;
        if (ir_est(s,"^ глобальний точністю максимізуй максимізувати мінімізуй мінімізувати максимум мінімум")) return true;
        if (j+1<t->n && ir_est(s,"модуль abs мін min макс max") &&
            ir_est(t->mots[j+1].texte,"(")) return true;
        if (question && ir_est(s,"для при") && j+2<t->n &&
            ir_est(t->mots[j+2].texte,"від = дорівнює")) return true;
        if (!question && j>=2 && ir_est(t->mots[j-2].texte,"нехай змінна функція") &&
            ir_est(s,"від (")) return true;
        if (!question && ir_est(t->mots[j-1].texte,". ;") &&
            ir_est(s,"таблиця умова обмеження функція")) return true;
    }
    return false;
}

bool est_pareto(const char *texte, size_t taille)
{
    while (taille && strchr(" \t\r\n",*texte)) { ++texte; --taille; }
    if (commence(texte,taille,"Оптимізація оптимізація Змінна змінна Функція функція "
                              "Неперервна неперервна Глобальна глобальна")) return true;
    if (!commence(texte,taille,"Нехай нехай Знайди знайди Знайдіть знайдіть Знайти знайти "
                             "Обчисли обчисли Обчисліть обчисліть Обчислити обчислити")) return false;
    RecitIR *t=calloc(1,sizeof *t);
    bool trouve=t && ir_tokeniser(t,texte,taille) && indices(t);
    free(t);
    return trouve;
}

int compiler_pareto(FILE *sortie, const char *texte, size_t taille)
{
    RecitIR *t=calloc(1,sizeof *t);
    ProgrammePareto *p=calloc(1,sizeof *p);
    FrontPareto *f=calloc(1,sizeof *f);
    int code=5;
    if (t && p && f) {
        if (!ir_tokeniser(t,texte,taille) || !lire_pareto(t,p)) {
            if (p->continu) fputs("Continu. Préciser un domaine fermé, une seule cible et une tolérance positive, sans pas ni table.\n",stderr);
            else fputs("Pareto. Vérifier les noms, les bornes, le pas et les expressions. Grille limitée à 256 points.\n",stderr);
            code=3;
        } else if (p->continu) {
            code=optimiser_continu(sortie,p);
        } else {
            code=resoudre(p,f);
            if (!code) code=preuve_pareto(sortie,p,f);
        }
    }
    free(t);
    free(p);
    free(f);
    return code;
}

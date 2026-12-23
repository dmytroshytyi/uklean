/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_continu.h"
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les noms sont locaux au problème. Une définition ne peut référencer
   que les déclarations précédentes. Aucun fragment de code n'est lu. */
typedef struct { const char *nom, *parametre; unsigned debut,fin; } Fonction;
typedef struct {
    RecitIR *t;
    ProgrammePareto *p;
    const char *noms[IR_MOTS];
    unsigned refs[IR_MOTS],n,profondeur;
    Fonction fonctions[16];
    unsigned nf,appels,argument;
    const char *parametre;
} Analyse;

static const Fonction *fonction(const Analyse *a, const char *nom)
{
    for (unsigned j=0;j<a->nf;++j)
        if (!strcmp(a->fonctions[j].nom,nom)) return a->fonctions+j;
    return NULL;
}

static unsigned symbole(const Analyse *a, const char *nom)
{
    if (a->parametre && !strcmp(nom,a->parametre)) return a->argument;
    for (unsigned j=0;j<a->n;++j)
        if (!strcmp(a->noms[j],nom)) return a->refs[j];
    return 0;
}

static unsigned ajouter(Analyse *a, char op, unsigned g, unsigned d, Rat k)
{
    ProgrammePareto *p=a->p;
    if (p->n>=IR_MOTS) return 0;
    p->calculs[++p->n]=(CalculPareto){op,g,d,k};
    return p->n;
}

static unsigned operation(Analyse *a, char op, unsigned g, unsigned d)
{
    return g && d?ajouter(a,op,g,d,(Rat){0}):0;
}

static Rat litteral(RecitIR *t)
{
    bool negatif=ir_prendre(t,"- −");
    const char *s=ir_mot(t);
    Rat v=rat_lire(s,strlen(s));
    if (v.d) ++t->i;
    return negatif?rat_sub(rat(0,1),v):v;
}

static unsigned somme(Analyse *a);
/* Réutiliser la référence de l'argument à chaque occurrence du paramètre.
   Le corps a déjà été lu avant d'enregistrer le nom de la fonction. */
static unsigned appliquer(Analyse *a, const Fonction *f)
{
    RecitIR *t=a->t;
    if (++a->appels>512 || !ir_prendre(t,"(")) return 0;
    unsigned x=somme(a);
    if (!x || !ir_prendre(t,")")) return 0;
    unsigned i=t->i,fin=t->fin,argument=a->argument;
    const char *parametre=a->parametre;
    a->parametre=f->parametre;
    a->argument=x;
    t->i=f->debut;
    t->fin=f->fin;
    unsigned y=somme(a);
    if (t->i!=t->fin) y=0;
    t->i=i;
    t->fin=fin;
    a->parametre=parametre;
    a->argument=argument;
    return y;
}

static unsigned atome(Analyse *a)
{
    RecitIR *t=a->t;
    if (ir_prendre(t,"(")) {
        unsigned x=somme(a);
        return ir_prendre(t,")")?x:0;
    }
    const char *s=ir_mot(t);
    if (*s>='0' && *s<='9') {
        Rat x=litteral(t);
        return x.d?ajouter(a,'#',0,0,x):0;
    }
    unsigned ref=symbole(a,s);
    if (ref) { ++t->i; return ref; }
    const Fonction *f=fonction(a,s);
    if (f) { ++t->i; return appliquer(a,f); }
    char op=ir_prendre(t,"модуль abs")?'a':ir_prendre(t,"мін min")?'m':
            ir_prendre(t,"макс max")?'M':0;
    if (!op || !ir_prendre(t,"(")) return 0;
    unsigned x=somme(a),y=x;
    if (op!='a') {
        if (!ir_prendre(t,";")) return 0;
        y=somme(a);
    }
    return ir_prendre(t,")")?operation(a,op,x,y):0;
}

/* La puissance précède le signe unaire. Un exposant négatif crée une
   division explicite, soumise au même contrôle que les autres divisions. */
static unsigned facteur(Analyse *a)
{
    RecitIR *t=a->t;
    bool negatif=ir_prendre(t,"- −");
    unsigned x=atome(a);
    if (!x) return 0;
    if (ir_prendre(t,"^")) {
        Rat k=litteral(t);
        if (k.d!=1 || k.n < -32 || k.n>32) return 0;
        x=ajouter(a,'^',x,(unsigned)(k.n<0?-k.n:k.n),(Rat){0});
        if (k.n<0) x=operation(a,'/',ajouter(a,'#',0,0,rat(1,1)),x);
    }
    return negatif?operation(a,'~',x,x):x;
}

static unsigned produit(Analyse *a)
{
    unsigned x=facteur(a);
    while (x) {
        char op=ir_prendre(a->t,"* × ·")?'*':ir_prendre(a->t,"/ ÷")?'/':0;
        if (!op) break;
        unsigned y=facteur(a);
        x=operation(a,op,x,y);
    }
    return x;
}

static unsigned somme(Analyse *a)
{
    if (a->profondeur>=24) return 0;
    ++a->profondeur;
    unsigned x=produit(a);
    while (x) {
        char op=ir_prendre(a->t,"+")?'+':ir_prendre(a->t,"- −")?'-':0;
        if (!op) break;
        unsigned y=produit(a);
        x=operation(a,op,x,y);
    }
    --a->profondeur;
    return x;
}

static unsigned segment(Analyse *a, const char *nom, Rat debut, Rat fin)
{
    ProgrammePareto *p=a->p;
    if (!debut.d || !fin.d || comparer_rat(debut,fin)>0 || p->na>=P_AXES) return 0;
    unsigned x=ajouter(a,'x',p->na,0,(Rat){0});
    p->bornes[p->na]=fin;
    p->axes[p->na++]=(AxePareto){nom,debut,rat(1,1),1,1,x};
    return x;
}

static unsigned plage(Analyse *a, const char *nom)
{
    RecitIR *t=a->t;
    ProgrammePareto *p=a->p;
    if (p->na>=P_AXES || p->nt || p->nc) return 0;
    Rat debut=litteral(t);
    if (!debut.d || !ir_prendre(t,"до")) return 0;
    Rat fin=litteral(t),pas=rat(1,1);
    if (p->continu) return segment(a,nom,debut,fin);
    if (ir_prendre(t,"з із")) {
        if (!ir_prendre(t,"кроком")) return 0;
        pas=litteral(t);
    } else if (debut.d!=1 || fin.d!=1) return 0;
    if (!fin.d || !pas.d || pas.n<=0) return 0;
    Rat intervalles=rat_div(rat_sub(fin,debut),pas);
    if (intervalles.d!=1 || intervalles.n<0 || intervalles.n>=P_POINTS) return 0;
    unsigned taille=(unsigned)intervalles.n+1;
    if (p->taille>P_POINTS/taille) return 0;
    unsigned x=ajouter(a,'x',p->na,0,(Rat){0});
    p->axes[p->na++]=(AxePareto){nom,debut,pas,taille,1,x};
    p->taille*=taille;
    return x;
}

/* Une table complète peut exprimer toute fonction rationnelle sur la
   grille. Le dernier axe varie le plus vite. Aucun point n'est interpolé. */
static unsigned table(Analyse *a)
{
    ProgrammePareto *p=a->p;
    if (p->continu || !p->na || p->nt>=P_TABLES || !ir_prendre(a->t,"[")) return 0;
    for (unsigned i=0;i<p->taille;++i) {
        if (i && !ir_prendre(a->t,";")) return 0;
        Rat v=litteral(a->t);
        if (!v.d) return 0;
        p->tables[p->nt][i]=v;
    }
    if (!ir_prendre(a->t,"]")) return 0;
    return ajouter(a,'t',p->nt++,0,(Rat){0});
}

static bool identifiant(const char *nom)
{
    wchar_t lettre;
    mbstate_t etat={0};
    size_t n=mbrtowc(&lettre,nom,strlen(nom),&etat);
    return n && n<=strlen(nom) && iswalpha((wint_t)lettre) && !ir_est(nom,"модуль abs мін min макс max");
}

static bool declaration(Analyse *a, bool tab)
{
    RecitIR *t=a->t;
    const char *nom=ir_mot(t);
    if (!identifiant(nom) || symbole(a,nom) || fonction(a,nom) || a->n>=IR_MOTS) return false;
    ++t->i;
    if (!tab && ir_prendre(t,"(")) {
        const char *parametre=ir_mot(t);
        if (!identifiant(parametre) || !strcmp(parametre,nom) || fonction(a,parametre) ||
            a->nf>=sizeof a->fonctions/sizeof *a->fonctions) return false;
        ++t->i;
        if (!ir_prendre(t,")") || !ir_prendre(t,"=")) return false;
        unsigned debut=t->i, avant=a->p->n;
        a->parametre=parametre;
        a->argument=ajouter(a,'#',0,0,rat(1,1));
        if (!a->argument || !somme(a)) return false;
        a->parametre=NULL;
        a->p->n=avant;
        a->fonctions[a->nf++]=(Fonction){nom,parametre,debut,t->i};
        return true;
    }
    unsigned ref=0;
    if (ir_prendre(t,"= дорівнює")) ref=tab?table(a):somme(a);
    else if (!tab && ir_prendre(t,"від")) ref=plage(a,nom);
    if (!ref) return false;
    a->noms[a->n]=nom;
    a->refs[a->n++]=ref;
    return true;
}

static bool condition(Analyse *a)
{
    RecitIR *t=a->t;
    ProgrammePareto *p=a->p;
    if (p->nc>=P_CONDITIONS) return false;
    unsigned x=somme(a);
    if (!x) return false;
    char op=0;
    if (ir_prendre(t,"<")) op=ir_prendre(t,"=")?'L':'<';
    else if (ir_prendre(t,">")) op=ir_prendre(t,"=")?'G':'>';
    else if (ir_prendre(t,"≤")) op='L';
    else if (ir_prendre(t,"≥")) op='G';
    else if (ir_prendre(t,"=")) op='=';
    else if (ir_prendre(t,"≠") || (ir_prendre(t,"!") && ir_prendre(t,"="))) op='!';
    if (!op) return false;
    unsigned y=somme(a);
    if (!y) return false;
    p->conditions[p->nc++]=(ConditionPareto){x,y,p->n,op};
    return true;
}

static bool instruction(Analyse *a)
{
    RecitIR *t=a->t;
    ProgrammePareto *p=a->p;
    bool tab=ir_prendre(t,"таблиця");
    if (tab || ir_prendre(t,"нехай змінна функція")) return !p->nb && declaration(a,tab);
    bool sous=ir_prendre(t,"за");
    if (sous && !ir_prendre(t,"умови")) return false;
    if (sous || ir_prendre(t,"умова обмеження")) {
        ir_prendre(t,":");
        return !p->nb && condition(a);
    }
    char sens=ir_prendre(t,"максимізувати максимізуй максимум")?'+':
              ir_prendre(t,"мінімізувати мінімізуй мінімум")?'-':
              ir_prendre(t,"обчислити обчисли обчисліть")?'=':0;
    if (!sens || (p->nb && p->enumerer!=(sens=='=')) || p->nb>=P_CIBLES) return false;
    ir_prendre(t,":");
    if (p->continu) ir_prendre(t,"функції функцію");
    unsigned x=somme(a);
    if (!x) return false;
    p->enumerer=sens=='=';
    p->sens[p->nb]=sens;
    p->cibles[p->nb++]=x;
    return true;
}

/* « Знайди максимум ... для x від ... до ... за умови ... ».
   Lire d'abord les domaines, puis les gardes et enfin les objectifs. */
static bool demande(Analyse *a)
{
    RecitIR *t=a->t;
    bool chercher=ir_prendre(t,"знайди знайдіть знайти");
    unsigned debut=t->i;
    while (t->i<t->fin && !ir_est(ir_mot(t),a->p->continu?"для при на":"для при")) ++t->i;
    if (t->i==t->fin) {
        t->i=debut;
        return !chercher;
    }
    unsigned fin=t->i++;
    if (ir_est(t->mots[t->fin-1].texte,". ?")) --t->fin;
    if (t->i>=t->fin) return false;
    if (ir_est(t->mots[fin].texte,"на")) {
        ir_prendre(t,"відрізку проміжку");
        if (!ir_prendre(t,"[")) return false;
        Rat bas=litteral(t);
        if (!ir_prendre(t,";")) return false;
        Rat haut=litteral(t);
        if (!ir_prendre(t,"]")) return false;
        const char *nom="x";
        for (unsigned j=debut;j<fin;++j)
            if (ir_est(t->mots[j].texte,"х")) nom="х";
        unsigned ref=segment(a,nom,bas,haut);
        if (!ref) return false;
        a->noms[a->n]=nom;
        a->refs[a->n++]=ref;
    } else do {
        if (!declaration(a,false)) return false;
    } while (ir_prendre(t,"і та й ,"));
    if (ir_prendre(t,"за")) {
        if (!ir_prendre(t,"умови")) return false;
        do {
            if (!condition(a)) return false;
        } while (ir_prendre(t,"і та й"));
    }
    if (t->i!=t->fin || debut>=fin) return false;
    t->i=debut;
    t->fin=fin;
    return true;
}

bool lire_pareto(RecitIR *t, ProgrammePareto *p)
{
    Analyse a={.t=t,.p=p};
    p->taille=1;
    if (ir_prendre(t,"глобальна неперервна")) {
        p->continu=true;
        if (!ir_prendre(t,"оптимізація")) return false;
        ir_prendre(t,". :");
    } else if (ir_prendre(t,"оптимізація")) ir_prendre(t,". :");
    if (t->i+1<t->fin && ir_est(ir_mot(t),"знайди знайдіть знайти") &&
        ir_est(t->mots[t->i+1].texte,"глобальний")) {
        p->continu=true;
        t->i+=2;
        if (!ir_est(ir_mot(t),"мінімум максимум")) return false;
    }
    p->tolerance=rat(1,1000);
    unsigned fin=t->fin;
    if (fin && ir_est(t->mots[fin-1].texte,". ?")) --fin;
    if (fin>=t->i+3 && ir_est(t->mots[fin-3].texte,"з із") &&
        ir_est(t->mots[fin-2].texte,"точністю")) {
        p->continu=true;
        const char *s=t->mots[fin-1].texte;
        p->tolerance=rat_lire(s,strlen(s));
        if (p->tolerance.n<=0 || !p->tolerance.d) return false;
        t->fin=fin-3;
    }
    if ((ir_est(ir_mot(t),"знайди знайдіть знайти обчисли обчисліть обчислити") ||
         (p->continu && ir_est(ir_mot(t),"максимум мінімум"))) && !demande(&a)) return false;
    while (t->i<t->fin) {
        if (!instruction(&a)) return false;
        if (t->i<t->fin && !ir_prendre(t,". ; ?")) {
            if (!p->nb || !ir_prendre(t,"і та й") || t->i==t->fin) return false;
        }
    }
    if (p->continu) return p->na && p->nb==1 && !p->enumerer && !p->nt && !p->nc;
    unsigned rang=1;
    for (unsigned i=p->na;i>0;--i) {
        p->axes[i-1].rang=rang;
        rang*=p->axes[i-1].taille;
    }
    return p->nb && (p->na || p->enumerer);
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les noms n'ont de sens que dans le texte courant. Un premier passage
   enregistre les définitions, le second résout leurs dépendances. */
enum { NOMS_MAX=32, PROF_MAX=30 };
typedef struct {
    int nom, egal, fin, racine;
    bool en_cours;
} Definition;

typedef struct {
    char op;
    int gauche, droite;
    int32_t n, d;
} Noeud;

typedef struct {
    char texte[2*LIGNE], type[MOTS+1], param[MOTS+1];
    const char *mot[MOTS+1];
    int nb, nombre;
    bool decimal, explicite;
    Definition noms[NOMS_MAX];
    int n, question, fin;
    Noeud arbre[2*MOTS+1];
    int dernier;
} Programme;

static bool est(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (k==n && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

static char operation(const char *s)
{
    if (est(s,"дорівнює це становить рівне рівна рівний")) return '=';
    if (est(s,"плюс додати додай збільшити")) return '+';
    if (est(s,"мінус відняти відніми зменшити")) return '-';
    if (est(s,"помножити помножене помножений помножена множити помнож")) return '*';
    if (est(s,"поділити розділити ділити поділене поділена поділений поділи")) return '/';
    return 'w';
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

/* Chaque nombre en chiffres reçoit son rang avant toute permutation des
   phrases. Les deux écritures de l'apostrophe ont la même lecture. */
static bool decouper(Programme *p, const char *texte, size_t taille)
{
    mbstate_t entree={0}, sortie={0};
    size_t k=0;
    bool mot=false;
    for (size_t i=0;i<taille;) {
        if (k+8>=sizeof p->texte || p->nb>=MOTS) return false;
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc || c==0x2018) c='\'';
        if (iswalpha((wint_t)c) || c=='\'' || c=='_') {
            if (!mot) p->mot[p->nb]=p->texte+k;
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,(wchar_t)towlower((wint_t)c),&sortie);
            if (n>4) return false;
            memcpy(p->texte+k,octets,n);
            k+=n;
            mot=true;
            continue;
        }
        if (mot) {
            p->texte[k++]=0;
            p->type[p->nb]=operation(p->mot[p->nb]);
            ++p->nb;
            mot=false;
            if (p->nb>=MOTS) return false;
        }
        if (c=='\n' || c=='\r' || c=='.' || c==',' || c=='!') c=';';
        if (iswspace((wint_t)c) || c==0xa0 || c==0x202f) continue;
        if (c==';' && (!p->nb || p->type[p->nb-1]==';')) continue;
        p->mot[p->nb]=p->texte+k;
        if (c>='0' && c<='9') {
            if (p->nombre>=26) return false;
            size_t debut=i-1;
            while (i<taille && chiffre(texte[i])) ++i;
            if (i+1<taille && (texte[i]=='.' || texte[i]==',') && chiffre(texte[i+1])) {
                p->decimal=true;
                ++i;
                while (i<taille && chiffre(texte[i])) ++i;
            }
            if (k+i-debut+1>=sizeof p->texte) return false;
            memcpy(p->texte+k,texte+debut,i-debut);
            k+=i-debut;
            p->type[p->nb]='n';
            p->param[p->nb]=(char)('a'+p->nombre++);
        } else {
            if (c==0x00d7 || c==0x00b7 || c==0x22c5) c='*';
            if (c==0x2212 || c==0x2013) c='-';
            if (c==0x00f7) c='/';
            if (c==':' && i<taille && texte[i]=='=') { c='='; ++i; }
            if (c=='=') p->explicite=true;
            if (c==0x2014) c='=';
            if (!wcschr(L"+-*/:=();?",c)) c='!';
            p->texte[k++]=(char)c;
            p->type[p->nb]=(char)c;
        }
        p->texte[k++]=0;
        ++p->nb;
    }
    if (mot) {
        p->texte[k]=0;
        p->type[p->nb]=operation(p->mot[p->nb]);
        ++p->nb;
    }
    p->mot[p->nb]="";
    return true;
}

/* Une inflexion n'est admise que si les lectures disponibles de la forme
   convergent vers un seul lemme. Un identifiant exact reste utilisable
   même s'il n'appartient pas au dictionnaire. */
static bool lemme_unique(const char *s, char lemme[64])
{
    char lecture[64];
    lemme[0]=0;
    for (const char *r="sfmlnp"; *r; ++r) {
        if (!nom_vesum(s,*r,lecture)) continue;
        if (lemme[0] && strcmp(lemme,lecture)) return false;
        strcpy(lemme,lecture);
    }
    return lemme[0]!=0;
}

static bool meme_nom(const Programme *p, int a, int b, const Definition *d)
{
    if (b-a!=d->egal-d->nom) return false;
    for (int j=d->nom;a<b;++a,++j) {
        const char *x=p->mot[a], *y=p->mot[j];
        if (!strcmp(x,y)) continue;
        char u[64],v[64];
        if (!lemme_unique(x,u) || !lemme_unique(y,v) || strcmp(u,v)) return false;
    }
    return true;
}

static bool nom_valide(const Programme *p, int a, int b)
{
    if (a>=b || b-a>4) return false;
    for (int i=a;i<b;++i) {
        unsigned v;
        if (p->type[i]!='w' || lire_numeral(p->mot+i,1,&v)) return false;
    }
    return true;
}

static bool consigne(const char *s)
{
    return est(s,"скільки чому знайди знайдіть обчисли обчисліть визнач визначте порахуй порахуйте");
}

/* « X = 3 і Y = 4 » donne deux déclarations. Une conjonction ne
   sépare les phrases que si elle introduit une nouvelle définition. */
static void separer(Programme *p)
{
    for (int i=0;i+2<p->nb;++i) {
        if (!est(p->mot[i],"і та й а якщо де то")) continue;
        if (est(p->mot[i],"то") && consigne(p->mot[i+1])) {
            p->type[i]=';';
            continue;
        }
        if (p->type[i+1]!='w') continue;
        int j=i+1;
        while (j<p->nb && p->type[j]=='w') ++j;
        if (j<p->nb && p->type[j]=='=' && j+1<p->nb && p->type[j+1]!='?')
            p->type[i]=';';
    }
}

/* Refuser les définitions doubles sans confondre une équation isolée
   avec un programme de définitions. */
static int enregistrer(Programme *p)
{
    bool erreur=false;
    p->question=-1;
    for (int i=0;i<p->nb;) {
        int a=i;
        while (i<p->nb && p->type[i]!=';' && p->type[i]!='?') ++i;
        int b=i;
        bool demande=p->type[i]=='?';
        if (i<p->nb) ++i;
        if (a==b) continue;
        if (a+1<b && p->type[a+1]!='=' && est(p->mot[a],"нехай хай дано задано якщо де")) ++a;
        if (a<b && p->type[a]==':') ++a;
        if (a>=b) continue;
        bool question=consigne(p->mot[a]);
        if (question) {
            ++a;
            if (a<b && est(p->mot[a],"дорівнює буде дорівнюватиме")) ++a;
            if (a<b && p->type[a]==':') ++a;
            if (a+1<b && est(p->mot[a],"значення")) {
                ++a;
                if (est(p->mot[a],"виразу")) ++a;
            }
        }
        int egal=a;
        while (egal<b && p->type[egal]!='=') ++egal;
        if (demande && egal==b-1) { --b; question=true; }
        if (question || (demande && egal==b)) {
            if (p->question>=0 || a>=b) erreur=true;
            p->question=a;
            p->fin=b;
        } else if (egal<b && nom_valide(p,a,egal)) {
            /* « La longueur vaut 20 cm » relève du lecteur de mesures.
               Les définitions verbales nomment une grandeur sans unité. */
            if (!p->explicite) {
                if (egal!=a+1) return 2;
                for (int j=egal+1;j<b;++j)
                    if (p->type[j]=='!' || (j>egal+1 && p->type[j-1]=='n' && p->type[j]=='w')) return 2;
            }
            if (p->n>=NOMS_MAX) return 3;
            for (int j=0;j<p->n;++j)
                if (meme_nom(p,a,egal,&p->noms[j])) erreur=true;
            p->noms[p->n++]=(Definition){a,egal,b,0,false};
        } else if (!p->explicite || (a+1<b && p->type[a+1]==':')) return 2;
        else erreur=true;
    }
    if (p->question<0) return 2;
    if (!p->n) return p->question==0 && p->fin+2==p->nb && p->type[p->fin]=='=' &&
                      nom_valide(p,0,p->fin) ? 3 : 2;
    return erreur ? 3 : 0;
}

/* Le zéro est un indice d'erreur. Le calcul exact vérifie aussi les
   définitions qui ne sont pas utilisées dans la question finale. */
static int noeud(Programme *p, char op, int g, int d, int64_t n, int64_t den)
{
    if (!den || p->dernier>=2*MOTS) return 0;
    if (den<0) { den=-den; n=-n; }
    int64_t a=llabs(n), b=den;
    while (b) { int64_t r=a%b; a=b; b=r; }
    if (llabs(n)/a>INT32_MAX || den/a>INT32_MAX) return 0;
    p->arbre[++p->dernier]=(Noeud){op,g,d,(int32_t)(n/a),(int32_t)(den/a)};
    return p->dernier;
}

static int calcul(Programme *p, char op, int g, int d)
{
    int64_t a=p->arbre[g].n, b=p->arbre[g].d, c=p->arbre[d].n, e=p->arbre[d].d;
    if (op=='*') return noeud(p,op,g,d,a*c,b*e);
    if (op=='/') return noeud(p,op,g,d,a*e,b*c);
    return noeud(p,op,g,d,a*e+(op=='+' ? b*c : -b*c),b*e);
}

static int chiffre_lu(Programme *p, int i)
{
    const char *s=p->mot[i];
    int64_t n=0, den=1;
    bool fraction=false;
    for (;*s;++s) {
        if (*s=='.' || *s==',') { fraction=true; continue; }
        n=n*10+(*s-'0');
        if (fraction) den*=10;
        if (n>INT32_MAX || den>1000000000) return 0;
    }
    return noeud(p,p->param[i],0,0,n,den);
}

static int expression(Programme *p, int *i, int fin, int priorite, int profondeur);

/* Un nom déjà en cours d'expansion indique un cycle, même indirect.
   Après résolution, les autres utilisations partagent sa racine. */
static int resoudre(Programme *p, Definition *d, int profondeur)
{
    if (d->en_cours) return 0;
    if (d->racine) return d->racine;
    d->en_cours=true;
    int pos=d->egal+1;
    if (pos<d->fin && est(p->mot[pos],"це") && !est(p->mot[d->egal],"це")) ++pos;
    int racine=expression(p,&pos,d->fin,1,profondeur+1);
    d->en_cours=false;
    if (pos!=d->fin) return 0;
    d->racine=racine;
    return racine;
}

static int terme(Programme *p, int *i, int fin, int profondeur)
{
    int a=*i;
    char t=p->type[a];
    if (t=='n') return chiffre_lu(p,(*i)++);
    if (t=='(') {
        ++*i;
        int g=expression(p,i,fin,1,profondeur+1);
        if (!g || *i>=fin || p->type[*i]!=')') return 0;
        ++*i;
        return g;
    }
    if (t=='-' || t=='+') {
        ++*i;
        int g=expression(p,i,fin,3,profondeur+1);
        if (!g || t=='+') return g;
        return noeud(p,'~',g,0,-p->arbre[g].n,p->arbre[g].d);
    }
    if (t!='w') return 0;
    unsigned valeur;
    unsigned lus=lire_numeral(p->mot+a,(unsigned)(fin-a),&valeur);
    if (lus) {
        *i+=(int)lus;
        return noeud(p,'#',0,0,valeur,1);
    }
    while (*i<fin && p->type[*i]=='w') ++*i;
    Definition *d=NULL;
    for (int j=0;j<p->n;++j) {
        if (!meme_nom(p,a,*i,&p->noms[j])) continue;
        if (d) return 0;
        d=&p->noms[j];
    }
    return d ? resoudre(p,d,profondeur) : 0;
}

static int rang(char op)
{
    if (op=='+' || op=='-') return 1;
    if (op=='*' || op=='/' || op==':') return 2;
    return 0;
}

static int expression(Programme *p, int *i, int fin, int priorite, int profondeur)
{
    if (*i>=fin || profondeur>PROF_MAX) return 0;
    int g=terme(p,i,fin,profondeur);
    while (g && *i<fin && rang(p->type[*i])>=priorite) {
        int position=(*i)++;
        char op=p->type[position];
        if (op==':') op='/';
        if (*i<fin && est(p->mot[*i],"на") && strlen(p->mot[position])>1) ++*i;
        int d=expression(p,i,fin,rang(op)+1,profondeur+1);
        if (!d) return 0;
        g=calcul(p,op,g,d);
    }
    return g;
}

/* Seuls des paramètres, des nombres et des opérateurs fixes atteignent
   le compilateur. Les identifiants du texte ne sont jamais du code Lean. */
static bool emettre(const Programme *p, int racine, Ligne *f, size_t *n, int profondeur)
{
    if (*n+16>=sizeof f->texte || profondeur>=PROF_MAX) return false;
    Noeud x=p->arbre[racine];
    if (x.op=='#') *n+=(size_t)snprintf(f->texte+*n,sizeof f->texte-*n,"%d",x.n);
    else if (!x.gauche) f->texte[(*n)++]=x.op;
    else if (x.op=='~') {
        f->texte[(*n)++]='-';
        if (!emettre(p,x.gauche,f,n,profondeur+1)) return false;
    } else {
        f->texte[(*n)++]='(';
        if (!emettre(p,x.gauche,f,n,profondeur+1) || *n+2>=sizeof f->texte) return false;
        f->texte[(*n)++]=x.op;
        if (!emettre(p,x.droite,f,n,profondeur+1) || *n+2>=sizeof f->texte) return false;
        f->texte[(*n)++]=')';
    }
    f->texte[*n]=0;
    return true;
}

int definitions(const char *texte, size_t taille, Ligne *formule)
{
    if (!texte || !formule || !taille || taille>=LIGNE) return 2;
    Programme p={0};
    if (!decouper(&p,texte,taille)) return p.explicite ? 3 : 2;
    separer(&p);
    int code=enregistrer(&p);
    if (code) return code;
    for (int i=0;i<p.n;++i)
        if (!resoudre(&p,&p.noms[i],0)) return 3;
    int pos=p.question;
    int racine=expression(&p,&pos,p.fin,1,0);
    if (!racine || pos!=p.fin) return 3;
    size_t n=p.decimal ? 9 : 0;
    if (n) memcpy(formule->texte,"?decimal ",n);
    return emettre(&p,racine,formule,&n,0) ? 0 : 3;
}

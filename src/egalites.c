/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Une seule occurrence de x. Les autres lettres représentent les nombres
   du texte, en ordre de lecture, comme dans le compilateur de fractions. */
enum { NOMBRES = 'x'-'a', PROFONDEUR = 20 };
typedef struct {
    int debut, fin, gauche, droite;
    char op;
    bool inconnu, nul;
} TermeEgalite;
typedef struct {
    char chaine[MOTS];
    bool zero[NOMBRES];
    int position, n;
    TermeEgalite arbre[MOTS];
} Equation;

static bool normaliser_equation(const char *texte, size_t taille, Ligne *ligne)
{
    mbstate_t entree={0}, sortie={0};
    size_t i=0, k=0;
    while (i<taille) {
        wchar_t w;
        size_t lu=mbrtowc(&w,texte+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (iswspace(w) || w==0xa0 || w==0x202f) {
            if (k && ligne->texte[k-1]!=' ') ligne->texte[k++]=' ';
            continue;
        }
        w=(wchar_t)towlower(w);
        if (w==0x2019 || w==0x02bc) w=L'\'';
        if (w==0x2212 || w==0x2013) w=L'-';
        if (w==0x00d7 || w==0x00b7 || w==0x22c5) w=L'*';
        if (w==0x00f7) w=L'/';
        if (w==L'х') w=L'x';
        char octets[MB_LEN_MAX];
        size_t z=wcrtomb(octets,w,&sortie);
        if (z>4 || k+z+1>=sizeof ligne->texte) return false;
        memcpy(ligne->texte+k,octets,z);
        k+=z;
    }
    if (k && ligne->texte[k-1]==' ') --k;
    if (k && strchr(".!?",ligne->texte[k-1])) --k;
    ligne->texte[k]=0;
    return k>0;
}

/* Le deux-points qui suit la consigne est distinct du signe de division. */
static const char *expression(const char *s)
{
    static const char *const consignes[] = {
        "чому дорівнює x, якщо", "знайдіть x, якщо", "знайди x, якщо",
        "знайдіть значення x", "знайди значення x", "знайди x у рівнянні",
        "знайдіть x у рівнянні", "знайти корінь рівняння", "знайдіть корінь рівняння",
        "знайди корінь рівняння", "знайди невідоме число", "знайдіть невідоме число",
        "розв'яжіть рівняння", "розв'яжи рівняння", "розв'язати рівняння",
        "виріши рівняння", "рівняння", "розв'яжіть", "розв'яжи",
        "знайдіть x:", "знайди x:", "знайти x:", "обчисли x:"
    };
    for (size_t i=0;i<sizeof consignes/sizeof *consignes;++i) {
        size_t n=strlen(consignes[i]);
        if (strncmp(s,consignes[i],n)) continue;
        s+=n;
        if (*s==' ') ++s;
        if (*s==':' && consignes[i][n-1]!=':') ++s;
        break;
    }
    return s;
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

static bool symboles(Equation *e, const char *p)
{
    int nb=0, k=0, inconnues=0;
    while (*p) {
        if (*p==' ') { ++p; continue; }
        if (k+2 >= MOTS) return false;
        char c=*p;
        if (chiffre(c)) {
            if (nb==NOMBRES) return false;
            const char *deb=p;
            while (chiffre(*p)) ++p;
            if ((*p==',' || *p=='.') && chiffre(p[1])) {
                const char *separateur=p++;
                while (chiffre(*p)) ++p;
                /* 1,234 peut désigner 1234 ou 1.234 suivant la convention. */
                if (*separateur==',' && p-separateur==4) return false;
            }
            e->zero[nb]=deb+strspn(deb,"0,.")>=p;
            e->chaine[k++]=(char)('a'+nb++);
            continue;
        }
        ++p;
        if (c=='x') ++inconnues;
        else if (c==':') c='/';
        else if (!strchr("+-*/()=",c)) return false;
        /* Accepter aussi les écritures 2x et 2(x+1). */
        if ((c=='x' || c=='(') && k &&
            e->chaine[k-1]>='a' && e->chaine[k-1]<'x') {
            /* Pour 6/2x, exiger (6/2)*x ou 6/(2x). */
            if (k>=2 && e->chaine[k-2]=='/') return false;
            e->chaine[k++]='*';
        }
        e->chaine[k++]=c;
    }
    return nb>0 && inconnues==1;
}

/* Lecture par priorité croissante. Les indices des termes commencent à 1.
   Le zéro est réservé à une erreur de syntaxe ou de domaine. */
static int lire_terme(Equation *e, int minimum, int profondeur)
{
    if (profondeur>PROFONDEUR) return 0;
    int debut=e->position;
    char c=e->chaine[e->position++];
    int gauche;
    if (c=='(') {
        gauche=lire_terme(e,1,profondeur+1);
        if (!gauche || e->chaine[e->position++]!=')') return 0;
        e->arbre[gauche].debut=debut;
        e->arbre[gauche].fin=e->position;
    } else if (c=='-') {
        int fils=lire_terme(e,3,profondeur+1);
        if (!fils) return 0;
        gauche=++e->n;
        e->arbre[gauche]=(TermeEgalite){debut,e->position,fils,0,'~',
                                        e->arbre[fils].inconnu,e->arbre[fils].nul};
    } else if (c>='a' && c<='x') {
        gauche=++e->n;
        e->arbre[gauche]=(TermeEgalite){debut,e->position,0,0,c,c=='x',c!='x' && e->zero[c-'a']};
    } else return 0;
    for (;;) {
        char op=e->chaine[e->position];
        int priorite=(op=='+' || op=='-') ? 1 : (op=='*' || op=='/') ? 2 : 0;
        if (priorite<minimum) return gauche;
        ++e->position;
        int droite=lire_terme(e,priorite+1,profondeur+1);
        if (!droite) return 0;
        TermeEgalite a=e->arbre[gauche], b=e->arbre[droite];
        if ((op=='/' && b.nul) || (op=='/' && a.nul && b.inconnu) ||
            (op=='*' && ((a.nul && b.inconnu) || (b.nul && a.inconnu)))) return 0;
        bool nul=op=='*' ? a.nul || b.nul : op=='/' ? a.nul : a.nul && b.nul;
        e->arbre[++e->n]=(TermeEgalite){debut,e->position,gauche,droite,op,a.inconnu || b.inconnu,nul};
        gauche=e->n;
    }
}

/* Inverser les opérations de l'extérieur vers x. Pour a-x=b et a/x=b,
   l'ordre des opérandes change. La vérification réutilise les deux membres
   d'origine, y compris les dénominateurs. */
static bool isoler(const Equation *e, int gauche, int droite, Ligne *f)
{
    TermeEgalite t=e->arbre[gauche], connu=e->arbre[droite];
    if (!t.inconnu) { connu=t; t=e->arbre[droite]; }
    char valeur[LONGUEUR];
    int n=connu.fin-connu.debut;
    memcpy(valeur,e->chaine+connu.debut,(size_t)n);
    valeur[n]=0;
    bool nul=connu.nul;
    int etapes=0;
    while (t.op!='x') {
        if (++etapes>PROFONDEUR) return false;
        char suite[LONGUEUR];
        bool premier=e->arbre[t.gauche].inconnu;
        TermeEgalite fixe=e->arbre[premier?t.droite:t.gauche];
        int m=fixe.fin-fixe.debut;
        if (t.op=='~') {
            n=snprintf(suite,sizeof suite,"-(%s)",valeur);
        } else if (!premier && (t.op=='-' || t.op=='/')) {
            if (t.op=='/' && nul) return false;
            n=snprintf(suite,sizeof suite,"(%.*s)%c(%s)",m,e->chaine+fixe.debut,t.op,valeur);
        } else {
            char inverse=t.op=='+'?'-':t.op=='-'?'+':t.op=='*'?'/':'*';
            n=snprintf(suite,sizeof suite,"(%s)%c(%.*s)",valeur,inverse,m,e->chaine+fixe.debut);
        }
        if (n<0 || (size_t)n>=sizeof valeur) return false;
        memcpy(valeur,suite,(size_t)n+1);
        if (t.op=='+' || t.op=='-') nul=nul && fixe.nul;
        t=e->arbre[premier?t.gauche:t.droite];
    }
    int taille=snprintf(f->texte,sizeof f->texte,"?egal %s;%.*s;%s",valeur,
                        e->arbre[gauche].fin,e->chaine,e->chaine+e->arbre[droite].debut);
    return taille>0 && (size_t)taille<sizeof f->texte;
}

int egalites(const char *texte, size_t taille, Ligne *formule)
{
    Ligne ligne;
    Equation e={0};
    if (!texte || !formule || !taille || taille>=LIGNE ||
        !normaliser_equation(texte,taille,&ligne) || !symboles(&e,expression(ligne.texte))) return 2;
    int gauche=lire_terme(&e,1,0);
    if (!gauche || e.chaine[e.position++]!='=') return 2;
    int droite=lire_terme(&e,1,0);
    if (!droite || e.chaine[e.position]) return 2;
    return isoler(&e,gauche,droite,formule) ? 0 : 2;
}

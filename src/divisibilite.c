/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les mots indiquent l'opération et la composante demandée. Les nombres
   restent des paramètres du calcul, dans leur ordre d'apparition. */
typedef enum {
    LIAISON, LISTE, SANS, ARRONDI, JUSQUA, UNITE, DIZAINE, CENTAINE, MILLIER, MILLION,
    MAXIMUM, MINIMUM, COMMUN, DIVISEUR, MULTIPLE, PGCD, PPCM,
    COMBIEN, DIVISIBLE, MULTIPLES, NEGATION, PAR, DIVISION, RESTE, ENTIER, QUOTIENT,
    FRACTION, REDUIRE, MIXTE, IMPROPRE, PARTIE, DECIMALE, NUMERATEUR,
    DENOMINATEUR, NATURES
} Nature;

typedef struct {
    bool lu[NATURES];
    unsigned n, position_par, barre;
    uint32_t valeur[26];
    bool mixte, effectif, liste_apres;
} Donnees;

static Nature nature(const wchar_t *mot)
{
    static const struct { Nature role; const wchar_t *formes; } lexique[] = {
        {LISTE, L"чисел"}, {SANS, L"без"},
        {ARRONDI, L"округли округліть округлити округлення заокругли заокругліть заокруглити"},
        {JUSQUA, L"до"}, {UNITE, L"одиниць одиниці цілих"},
        {DIZAINE, L"десятків десятка"},
        {CENTAINE, L"сотень сотні"},
        {MILLIER, L"тисяч тисячі"},
        {MILLION, L"мільйонів мільйона"},
        {MAXIMUM, L"найбільший найбільше найбільшим найбільшого"},
        {MINIMUM, L"найменше найменший найменшим найменшого"},
        {COMMUN, L"спільний спільне спільним спільного"},
        {DIVISEUR, L"дільник дільником дільника"},
        {MULTIPLE, L"кратне кратним кратного"},
        {PGCD, L"нсд"}, {PPCM, L"нск"},
        {COMBIEN, L"скільки кількість"},
        {DIVISIBLE, L"діляться ділиться подільні подільних"},
        {MULTIPLES, L"кратні кратних"},
        {NEGATION, L"не"}, {PAR, L"на"},
        {DIVISION, L"ділення діленні поділити ділимо поділи поділіть"},
        {RESTE, L"остачу остача остачі залишок залишку решта"},
        {ENTIER, L"неповна неповну ціла цілу цілої цілий"},
        {QUOTIENT, L"частка частку частки"},
        {FRACTION, L"дробу дріб дробом дробі"},
        {REDUIRE, L"скороти скоротіть скоротити скорочується скорочення скороченого скорочений скороченому скороченні"},
        {MIXTE, L"мішане мішаного мішаним мішаному змішане змішаного змішаним"},
        {IMPROPRE, L"неправильний неправильного неправильним неправильному"},
        {PARTIE, L"частина частини частину"},
        {DECIMALE, L"дробова дробової дробову"},
        {NUMERATEUR, L"чисельник чисельника чисельником"},
        {DENOMINATEUR, L"знаменник знаменника знаменником"},
        {LIAISON, L"знайди знайдіть знайти обчисли обчисліть визнач визначте порахуй порахуйте підрахуй підрахуйте"},
        {LIAISON, L"запиши запишіть перетвори перетворіть виділи виділіть вкажи вкажіть скажи скажіть"},
        {LIAISON, L"числа число числом числі числу ці числами натуральних наведених наступних цих них зі серед"},
        {LIAISON, L"яка який яке якому чому чим дорівнює має буде є його нього цього можна повністю повного після"},
        {LIAISON, L"і й та від при за з із у в для будь ласка якщо що розряду найближчої найближчого"}
    };
    size_t n=wcslen(mot);
    for (size_t i=0;i<sizeof lexique/sizeof *lexique;++i) {
        const wchar_t *liste=lexique[i].formes;
        for (const wchar_t *p=wcsstr(liste,mot);p;p=wcsstr(p+1,mot))
            if ((p==liste || p[-1]==' ') && (!p[n] || p[n]==' ')) return lexique[i].role;
    }
    return NATURES;
}

/* Une virgule immédiatement suivie d'un chiffre fait partie d'un nombre
   décimal dans le compilateur. Ces exercices portent sur des entiers. */
static bool analyser(const char *texte, size_t taille, Donnees *d)
{
    mbstate_t etat={0};
    wchar_t mot[32];
    size_t n=0;
    bool precedent=false, dernier_nombre=false, apres_barre=false;
    Nature dernier=LIAISON;
    for (size_t i=0;i<=taille;) {
        wchar_t c=L' ';
        if (i<taille) {
            size_t k=mbrtowc(&c,texte+i,taille-i,&etat);
            if (!k || k>taille-i) return false;
            i+=k;
        } else ++i;
        if (iswalpha((wint_t)c)) {
            if (precedent || apres_barre || n+1>=sizeof mot/sizeof *mot) return false;
            dernier_nombre=false;
            mot[n++]=(wchar_t)towlower((wint_t)c);
            continue;
        }
        if (n) {
            if (c>='0' && c<='9') return false;
            mot[n]=0;
            Nature t=nature(mot);
            if (t==NATURES) return false;
            bool predicat=d->lu[DIVISIBLE] || d->lu[MULTIPLES];
            if (t==LISTE && d->n==1 && d->lu[COMBIEN] && !predicat) d->effectif=true;
            if (t==LISTE && d->n==1 && predicat) d->liste_apres=true;
            if (dernier==SANS) {
                if (t!=RESTE || !predicat) return false;
                t=LIAISON;
            }
            dernier=t;
            if (d->lu[NEGATION] && !predicat && t!=DIVISIBLE && t!=MULTIPLES) return false;
            if ((t==DIVISIBLE || t==MULTIPLES || t==NEGATION) && predicat) return false;
            if (t==PAR || t==MULTIPLES) {
                if (d->lu[PAR] || d->lu[MULTIPLES]) return false;
                d->position_par=d->n;
            }
            d->lu[t]=true;
            n=0;
        }
        if (c>='0' && c<='9') {
            if (d->n>=26 || dernier==SANS) return false;
            uint64_t v=(unsigned)(c-'0');
            while (i<taille && texte[i]>='0' && texte[i]<='9') {
                v=v*10+(unsigned)(texte[i++]-'0');
                if (v>INT32_MAX) return false;
            }
            if (dernier_nombre) {
                if (d->n!=1 || d->barre) return false;
                d->mixte=true;
            }
            d->valeur[d->n++]=(uint32_t)v;
            precedent=dernier_nombre=true;
            apres_barre=false;
            continue;
        }
        if (c=='/' || (c==':' && dernier_nombre && (d->lu[RESTE] || d->lu[QUOTIENT]))) {
            if (!dernier_nombre || d->barre) return false;
            dernier_nombre=false;
            d->barre=d->n;
            apres_barre=true;
        } else if (!iswspace((wint_t)c)) {
            dernier_nombre=false;
            if (d->n==1 && c==':') d->liste_apres=true;
            if (apres_barre || !wcschr(L".,;:?()!«»",c)) return false;
            if ((c==',' || c=='.') && precedent && i<taille &&
                texte[i]>='0' && texte[i]<='9') return false;
        }
        precedent=false;
    }
    return d->n && dernier!=SANS && !apres_barre && (!d->mixte || (d->n==3 && d->barre==2));
}

static bool arrondir(const Donnees *d, Ligne *f)
{
    static const unsigned pas[]={1,10,100,1000,1000000};
    if (!d->lu[JUSQUA] || d->n!=1 || d->barre) return false;
    unsigned p=0;
    for (unsigned i=UNITE;i<=MILLION;++i) {
        if (!d->lu[i]) continue;
        if (p) return false;
        p=pas[i-UNITE];
    }
    if (!p) return false;
    snprintf(f->texte,sizeof f->texte,"round(a/%u)*%u",p,p);
    return true;
}

/* Le PGCD et le PPCM sont associatifs. Le même pli traite deux nombres
   ou une liste de taille quelconque dans la limite des 26 paramètres. */
static bool commun(const Donnees *d, Ligne *f)
{
    const bool *t=d->lu;
    bool pgcd=t[PGCD] || (t[MAXIMUM] && t[COMMUN] && t[DIVISEUR]);
    bool ppcm=t[PPCM] || (t[MINIMUM] && t[COMMUN] && t[MULTIPLE]);
    if (pgcd==ppcm || d->n<2 || d->barre || t[PAR] || t[COMBIEN]) return false;
    /* Le compilateur exige un second argument strictement positif.
       Un zéro éventuel passe donc en tête par commutativité. */
    unsigned premier=0;
    for (unsigned i=1;i<d->n;++i) {
        if (d->valeur[i]) continue;
        if (!d->valeur[premier]) return false;
        premier=i;
    }
    if ((pgcd && (t[MINIMUM] || t[MULTIPLE])) || (ppcm && (t[MAXIMUM] || t[DIVISEUR]))) return false;
    char *p=f->texte;
    for (unsigned i=1;i<d->n;++i) {
        memcpy(p,pgcd ? "pgcd(" : "ppcm(",5);
        p+=5;
    }
    *p++=(char)('a'+premier);
    for (unsigned i=0;i<d->n;++i) {
        if (i==premier) continue;
        *p++=',';
        *p++=(char)('a'+i);
        *p++=')';
    }
    *p=0;
    return true;
}

/* La place du diviseur est fixée par la préposition. Chaque occurrence
   de la liste est comptée une fois, même si deux valeurs sont égales. */
static bool compter(const Donnees *d, Ligne *f)
{
    unsigned k=d->position_par;
    if (d->n<2 || k>=d->n || !d->valeur[k] || d->barre || !d->lu[COMBIEN]) return false;
    if (!d->lu[PAR] && !d->lu[MULTIPLES]) return false;
    if (k!=d->n-1 && !(k==0 && d->liste_apres)) return false;
    unsigned debut=d->effectif ? 1u : 0u;
    if (d->effectif && (d->n<3 || d->valeur[0]!=d->n-2)) return false;
    size_t n=0;
    if (d->lu[NEGATION]) n=(size_t)snprintf(f->texte,sizeof f->texte,"%u-(",d->n-1-debut);
    const char *sep="";
    for (unsigned i=debut;i<d->n;++i) {
        if (i==k) continue;
        n+=(size_t)snprintf(f->texte+n,sizeof f->texte-n,"%sdivise(%c,%c)",
                            sep,'a'+(int)i,'a'+(int)k);
        sep="+";
    }
    if (d->lu[NEGATION]) strcat(f->texte,")");
    return true;
}

static const char *fraction(const Donnees *d)
{
    const bool *t=d->lu;
    if (!d->barre || d->barre+1!=d->n || !d->valeur[d->n-1] ||
        t[NUMERATEUR]+t[DENOMINATEUR]+t[ENTIER]+t[DECIMALE]>1) return NULL;
    if (d->mixte && d->valeur[1]<d->valeur[2] && t[IMPROPRE] && !t[REDUIRE]) {
        if (t[NUMERATEUR]) return "a*c+b";
        if (t[DENOMINATEUR]) return "c";
        if (!t[ENTIER] && !t[DECIMALE]) return "(a*c+b)/c";
    }
    if (d->n!=2) return NULL;
    if (t[REDUIRE]) {
        if (t[ENTIER] || t[DECIMALE] || (t[PAR] && !t[MAXIMUM])) return NULL;
        if (t[MAXIMUM]) return t[NUMERATEUR] || t[DENOMINATEUR] ? NULL : "pgcd(a,b)";
        if (t[NUMERATEUR]) return "a/pgcd(a,b)";
        if (t[DENOMINATEUR]) return "b/pgcd(a,b)";
        return "a/b";
    }
    if (t[PARTIE] && t[ENTIER]) return "floor(a/b)";
    if (t[PARTIE] && t[DECIMALE]) return "reste(a,b)/b";
    return NULL;
}

int divisibilite(const char *texte, size_t taille, Ligne *formule)
{
    Donnees d={0};
    if (!texte || !formule || !taille || taille>=LIGNE || !analyser(texte,taille,&d)) return 2;
    const bool *t=d.lu;
    bool groupe=t[PGCD] || t[PPCM] || t[DIVISEUR] || t[MULTIPLE];
    bool rapport=t[REDUIRE] || t[MIXTE] || t[IMPROPRE] || t[PARTIE];
    bool division=t[RESTE] || t[QUOTIENT];
    bool comptage=t[DIVISIBLE] || t[MULTIPLES];
    if (t[ARRONDI]+comptage+groupe+rapport+division!=1 ||
        (t[NEGATION] && !comptage) || (t[DIVISION] && !division) ||
        ((t[FRACTION] || t[NUMERATEUR] || t[DENOMINATEUR]) && !rapport)) return 2;
    if (t[ARRONDI]) return arrondir(&d,formule) ? 0 : 2;
    if (groupe) return commun(&d,formule) ? 0 : 2;
    if (comptage) return compter(&d,formule) ? 0 : 2;
    const char *expression=NULL;
    if (rapport) expression=fraction(&d);
    if (division && d.n==2 && d.valeur[1] && t[RESTE]!=t[QUOTIENT] &&
        (d.barre==1 || (t[PAR] && d.position_par==1)))
        expression=t[RESTE] ? "reste(a,b)" : (t[ENTIER] ? "floor(a/b)" : "a/b");
    if (!expression) return 2;
    strcpy(formule->texte,expression);
    return 0;
}

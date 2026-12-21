/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les observations et les effectifs sont deux rôles distincts.
   Pour une même série, somme = moyenne * effectif. */
enum { MAX_OBS=20 };
typedef struct {
    char texte[LIGNE], val[MAX_OBS][12];
    const char *mot[MOTS];
    int nb, n, pos[MAX_OBS], moyenne, question;
    int entier[MAX_OBS];
} Serie;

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

static const char *mot(const Serie *s, int i)
{
    return i>=0 && i<s->n ? s->mot[i] : "";
}

static bool contient(const Serie *s, int debut, int fin, const char *critere)
{
    for (int i=debut;i<fin;++i)
        if (est(mot(s,i),critere)) return true;
    return false;
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

/* Les nombres en chiffres gardent leur position dans l'énoncé. Le signe
   appartient à la formule, jamais au paramètre lu par compiler_formule. */
static bool separer(Serie *s, const char *texte, size_t taille)
{
    size_t k=0;
    mbstate_t entree={0}, sortie={0};
    bool actif=false;
    for (size_t i=0;i<taille;) {
        if (k+6>=sizeof s->texte || s->n>=MOTS) return false;
        if (chiffre(texte[i]) || (texte[i]=='-' && i+1<taille && chiffre(texte[i+1]))) {
            if (actif) return false;
            size_t debut=i++;
            while (i<taille && chiffre(texte[i])) ++i;
            if (i+1<taille && (texte[i]==',' || texte[i]=='.') && chiffre(texte[i+1])) {
                ++i;
                while (i<taille && chiffre(texte[i])) ++i;
            }
            if (i-debut>12 || k+i-debut>=sizeof s->texte) return false;
            s->mot[s->n++]=s->texte+k;
            memcpy(s->texte+k,texte+debut,i-debut);
            k+=i-debut;
            s->texte[k++]=0;
            continue;
        }
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc) c='\'';
        if (iswalpha(c) || c=='\'') {
            if (!actif) s->mot[s->n++]=s->texte+k;
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,(wchar_t)towlower(c),&sortie);
            if (n>4) return false;
            memcpy(s->texte+k,octets,n);
            k+=n;
            actif=true;
        } else {
            if (!iswspace(c) && !wcschr(L".,;?!:-–—$°()«»\"",c)) return false;
            if (actif) s->texte[k++]=0;
            actif=false;
        }
    }
    s->texte[k]=0;
    return true;
}

static const char *const effectifs="учень учні учнів учениць жінки жінок чоловіки чоловіків осіб людей студенти студентів гравців дитини дітей спортсменів працівників";
static const char *const essais="тест тести тестів тестах контрольні контрольних іспит іспити іспитів іспитах спроб спроби днів дні чисел числа";
static const char *const notes="бал бали бала балів оцінка оцінки оцінку результат результатів очок";

static bool classer(Serie *s)
{
    int slot=0;
    s->moyenne=s->question=-1;
    for (int i=0;i<s->n;++i) {
        const char *w=s->mot[i];
        if (est(w,"середнє середньому середній середня середню середнього середнім середньою") &&
            !est(mot(s,i+1),"школі школу школи класі розмірі")) s->moyenne=i;
        if (est(w,"скільки знайди знайдіть обчисли обчисліть визнач визначте яка якою яким яке який яку"))
            s->question=i;
        unsigned v=0;
        bool nombre=chiffre(*w) || *w=='-';
        int lus=nombre ? 1 : (int)lire_numeral(s->mot+i,(unsigned)(s->n-i),&v);
        if (!lus) continue;
        if (!nombre && v==1 && !est(mot(s,i+1),notes) &&
            !est(mot(s,i+1),effectifs) && !contient(s,0,s->n,"арифметичне")) continue;
        if (s->nb>=MAX_OBS) return false;
        int j=s->nb++;
        s->pos[j]=i;
        if (nombre) {
            snprintf(s->val[j],sizeof s->val[j],"%s%c",*w=='-' ? "-" : "",'a'+slot++);
            s->entier[j]=strspn(w,"0123456789")==strlen(w) && strlen(w)<=6 ? (int)strtol(w,NULL,10) : -1;
        } else {
            snprintf(s->val[j],sizeof s->val[j],"%u",v);
            s->entier[j]=(int)v;
        }
        i+=lus-1;
    }
    if (s->moyenne<0 || s->nb<2) return false;
    if (s->question<0) {
        if (!contient(s,0,s->n,"арифметичне чисел значень")) return false;
        s->question=0;
    }
    return true;
}

static const char *suite(const Serie *s, int j)
{
    return j>=0 && j<s->nb ? mot(s,s->pos[j]+1) : "";
}

static void somme(const Serie *s, int debut, int fin, char r[256])
{
    r[0]=0;
    for (int i=debut;i<fin;++i) {
        if (i>debut && s->val[i][0]!='-') strcat(r,"+");
        strcat(r,s->val[i]);
    }
}

/* Plusieurs groupes de tailles différentes contribuent par leur effectif.
   Les groupes de taille nulle ne peuvent pas avoir de moyenne définie. */
static bool ponderee(const Serie *s, Ligne *f)
{
    if (s->nb<4 || s->nb%2) return false;
    char somme_poids[128]="", produit[256]="";
    for (int i=0;i<s->nb;i+=2) {
        bool mesure=est(mot(s,s->pos[i+1]-1),"висотою вагою зростом довжиною");
        if ((!est(suite(s,i),effectifs) && !est(suite(s,i),essais) && !(i && mesure && s->pos[i+1]==s->pos[i]+2)) ||
            s->entier[i]<=0) return false;
        if (mesure) {
            if (strcmp(mot(s,s->pos[i+1]-1),mot(s,s->pos[1]-1)) ||
                strcmp(suite(s,i+1),suite(s,1))) return false;
        } else {
            if (!contient(s,s->pos[i],s->pos[i+1],"по середній середньому середня кожен кожна")) return false;
            if (!est(suite(s,i+1),notes) || !est(suite(s,1),notes)) return false;
        }
        if (i) { strcat(somme_poids,"+"); strcat(produit,"+"); }
        strcat(somme_poids,s->val[i]);
        strcat(produit,s->val[i]);
        strcat(produit,"*");
        strcat(produit,s->val[i+1]);
    }
    snprintf(f->texte,sizeof f->texte,"(%s)/(%s)",produit,somme_poids);
    return true;
}

/* Retrouver la note inconnue en retranchant toutes les notes déjà connues.
   Le nombre de notes fourni doit correspondre à la taille annoncée. */
static bool manquante(const Serie *s, Ligne *f)
{
    int n=s->nb;
    char total[256];
    bool dernier=contient(s,0,s->n,"останній останньому останньої останньою останнього бракує невідоме невідомого невідомий інше решти потрібно четвертому третьому п'ятому шостому четверте третє п'яте останнє остання останню четверту третю");
    if (!dernier || n<3) return false;
    if (s->entier[0]==n-2 && est(suite(s,0),essais) &&
        s->moyenne>s->pos[n-2] && s->moyenne<s->pos[n-1] &&
        contient(s,0,s->n,"виключити відкинути вилучити") &&
        contient(s,0,s->n,"найнижчий найменший")) {
        if (n<5 || s->entier[n-2]!=n-3) return false;
        for (int i=1;i<n;++i) if (s->entier[i]<0) return false;
        int somme_notes=0;
        for (int i=1;i<n-2;++i) somme_notes+=s->entier[i];
        if ((n-3)*s->entier[n-1]<=somme_notes) return false;
        somme(s,1,n-2,total);
        /* Le minimum reste une opération visible et vérifiable dans Lean. */
        char minimum[256]="";
        for (int i=1;i<n-3;++i) {
            strcat(minimum,"min(");
            strcat(minimum,s->val[i]);
            strcat(minimum,",");
        }
        strcat(minimum,s->val[n-3]);
        for (int i=1;i<n-3;++i) strcat(minimum,")");
        if (strlen(minimum)+strlen(total)>450) return false;
        snprintf(f->texte,sizeof f->texte,"%.11s*%.11s-(%.180s)+%.255s",s->val[n-2],s->val[n-1],total,minimum);
        return true;
    }
    if (!est(suite(s,0),essais) && !est(suite(s,0),effectifs) &&
        !contient(s,0,s->n,"перша перший перших")) return false;
    if (n>3 && s->entier[0]==n-2 && s->moyenne<s->pos[1] &&
        s->entier[2]==n-3 && est(suite(s,2),"з із відомих") && est(suite(s,0),essais)) {
        somme(s,3,n,total);
        snprintf(f->texte,sizeof f->texte,"%s*%s-(%s)",s->val[0],s->val[1],total);
        return true;
    }
    if (s->entier[0]!=n-1) return false;
    if (s->moyenne>s->pos[n-2] && s->moyenne<s->pos[n-1]) {
        somme(s,1,n-1,total);
        snprintf(f->texte,sizeof f->texte,"%s*%s-(%s)",s->val[0],s->val[n-1],total);
        return true;
    }
    if (s->moyenne<s->pos[1] && est(suite(s,0),essais)) {
        somme(s,2,n,total);
        snprintf(f->texte,sizeof f->texte,"%s*%s-(%s)",s->val[0],s->val[1],total);
        return true;
    }
    return false;
}

/* Une moyenne simple s'applique à des mesures homogènes. Un effectif
   explicite doit être égal au nombre de valeurs qui le suivent. */
static bool directe(const Serie *s, Ligne *f)
{
    int n=s->nb, debut=0;
    bool notes_seules=contient(s,0,s->n,notes);
    bool explicite=contient(s,0,s->n,"арифметичне арифметичну чисел значень");
    bool temperature=contient(s,0,s->n,"температура температури температуру");
    /* Une série de mesures doit employer la même unité à chaque position. */
    bool annonce = n>=3 && !est(suite(s,0),"см кг л") &&
        contient(s,s->pos[0],s->pos[1],"масу довжину об'єм") && est(suite(s,1),"см кг л");
    const char *unite=suite(s,annonce ? 1 : 0);
    bool serie=est(unite,"см кг л") && s->question>s->pos[n-1] &&
        ((est(unite,"см") && contient(s,s->question,s->n,"сантиметрах сантиметрів см")) ||
         (est(unite,"кг") && contient(s,s->question,s->n,"кілограмах кілограмів кг")) ||
         (est(unite,"л") && contient(s,s->question,s->n,"літрах літрів л")));
    if (!notes_seules && !explicite && !temperature && !serie) return false;
    if (s->moyenne>s->pos[0] && explicite && contient(s,0,s->pos[1],"вища вище") &&
        contient(s,s->question,s->n,"поточна")) debut=1;
    if (contient(s,debut ? s->pos[debut] : 0,s->n,"найнижчий відкинути невідоме інше решта останній останнього замість спочатку бракує отримати потрібно більше менше кожен кожна по")) return false;
    if (contient(s,0,s->n,"фаренгейтом") && contient(s,0,s->n,"цельсієм")) return false;
    int effectif=-1;
    if ((serie && annonce) || est(suite(s,debut),essais)) {
        if (s->entier[debut]!=n-debut-1) return false;
        effectif=debut++;
    }
    if (debut>=n-1) return false;
    for (int j=debut;j<n;++j) {
        const char *u=suite(s,j);
        if (est(u,essais) || est(u,effectifs)) return false;
        if (serie && (strcmp(u,unite) || (j+1<n && s->pos[j+1]>s->pos[j]+3))) return false;
        if (temperature && !est(u,"градусів градус градуси c с") && *u && !est(u,"і та а яка")) return false;
        if ((explicite || notes_seules) && *u && !est(u,"і та й а яка яке який знайди знайдіть обчисли обчисліть") &&
            !est(u,notes) && !chiffre(*u) && *u!='-' &&
            !(j+1<n && s->pos[j+1]==s->pos[j]+1)) return false;
        if (explicite && j+1<n && s->pos[j+1]>s->pos[j]+2) return false;
    }
    char total[256];
    somme(s,debut,n,total);
    if (effectif>=0) snprintf(f->texte,sizeof f->texte,"(%s)/%s",total,s->val[effectif]);
    else snprintf(f->texte,sizeof f->texte,"(%s)/%d",total,n-debut);
    return true;
}

/* Deux dimensions décrivent une surface, et un effectif multiplié par
   la mesure unitaire décrit un total. Chaque groupe fournit une observation. */
static bool produits(const Serie *s, Ligne *f)
{
    if (s->nb<4 || s->nb%2 || s->moyenne<s->pos[s->nb-1]) return false;
    bool surface=contient(s,0,s->n,"шириною ширина");
    if (!surface && !contient(s,s->question,s->n,"загальна загальну загальний сумарна")) return false;
    char somme_produits[256]="";
    for (int i=0;i<s->nb;i+=2) {
        if (surface) {
            if (!est(mot(s,s->pos[i]-1),"шириною ширина") ||
                !est(mot(s,s->pos[i+1]-1),"довжиною довжина")) return false;
        } else if (!contient(s,s->pos[i],s->pos[i+1],"кожну кожен кожне по") ||
                   strcmp(suite(s,i),suite(s,0)) || strcmp(suite(s,i+1),suite(s,1))) return false;
        if (i) strcat(somme_produits,"+");
        strcat(somme_produits,s->val[i]);
        strcat(somme_produits,"*");
        strcat(somme_produits,s->val[i+1]);
    }
    snprintf(f->texte,sizeof f->texte,"(%s)/%d",somme_produits,s->nb/2);
    return true;
}

static bool periode(const Serie *s, Ligne *f)
{
    int n=s->nb;
    const char *a=s->val[0], *b=s->val[1];
    const char *jours="дні днів день";
    const char *argent="долар долара доларів долари гривень гривні гривню євро";
    if (n==2 && est(suite(s,1),argent) && contient(s,s->pos[0],s->pos[1],"місяць щомісяця") &&
        contient(s,s->pos[1],s->n,"року рік щороку") &&
        contient(s,s->question,s->n,"кожну кожен кожне одиницю")) {
        snprintf(f->texte,sizeof f->texte,"%s/(12*%s)",b,a);
        return true;
    }
    if (n==2 && est(suite(s,0),argent) && est(suite(s,1),argent) &&
        contient(s,0,s->pos[0],"кожна кожен кожне") &&
        contient(s,s->pos[0],s->pos[1],"тиждень тижня") &&
        contient(s,s->question,s->n,"день щодня") && !contient(s,s->question,s->n,argent)) {
        snprintf(f->texte,sizeof f->texte,"%s/%s/7",b,a);
        return true;
    }
    if (n==3 && est(suite(s,1),"раз рази разів") && est(suite(s,2),argent) &&
        contient(s,s->pos[0],s->pos[1],"кожен кожне кожну") &&
        contient(s,s->moyenne,s->n,"ціна вартість")) {
        snprintf(f->texte,sizeof f->texte,"%s/(%s*%s)",s->val[2],a,b);
        return true;
    }
    if ((n==3 || (n==4 && s->entier[2]==2 && s->pos[2]>s->question)) &&
        est(suite(s,n-1),jours) && contient(s,s->pos[0],s->pos[1],"щодня") &&
        contient(s,s->pos[1],s->question,"щодня") &&
        contient(s,s->question,s->n,"разом загальну загальна")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)*%s",a,b,s->val[n-1]);
        return true;
    }
    if (n>=3 && est(suite(s,n-1),jours) && s->entier[n-1]>0 &&
        contient(s,s->pos[n-2],s->pos[n-1],"залишилося залишилось") &&
        contient(s,0,s->pos[0],"повинен повинна потрібно") &&
        contient(s,s->pos[n-3],s->pos[n-2],"прочитав прочитала виконав виконала")) {
        for (int i=0;i<n-1;++i)
            if (!est(suite(s,i),"сторінки сторінок сторінку завдання завдань")) return false;
        char total[256];
        somme(s,0,n-2,total);
        snprintf(f->texte,sizeof f->texte,"(%s-%s)/%s",total,s->val[n-2],s->val[n-1]);
        return true;
    }
    return false;
}

int moyennes(const char *texte, size_t taille, Ligne *formule)
{
    Serie serie={0}, *s=&serie;
    if (!separer(s,texte,taille) || !classer(s)) return 2;
    int n=s->nb;
    if (contient(s,0,s->n,"відсотків відсотки відсоток медіану медіана")) return 2;
    if (manquante(s,formule) || periode(s,formule)) return 0;
    if (s->moyenne<s->question && s->question>s->pos[n-1] &&
        contient(s,s->question,s->n,"усього всього разом загалом сума суму")) {
        if (n!=2 || s->entier[0]<=0 || (!est(suite(s,0),effectifs) && !est(suite(s,0),essais))) return 2;
        snprintf(formule->texte,sizeof formule->texte,"%.11s*%.11s",s->val[0],s->val[1]);
        return 0;
    }
    if (s->moyenne>s->pos[n-1] && ponderee(s,formule)) return 0;
    if (produits(s,formule)) return 0;
    if (n==4 && est(suite(s,0),notes) && est(suite(s,1),essais) &&
        est(suite(s,2),notes) && est(suite(s,3),essais) &&
        s->entier[1]>0 && s->entier[3]==s->entier[1]+1 &&
        contient(s,s->pos[0],s->pos[1],"перших кожному") && s->moyenne>s->pos[2]) {
        snprintf(formule->texte,sizeof formule->texte,"(%.11s*%.11s+%.11s)/%.11s",
                 s->val[0],s->val[1],s->val[2],s->val[3]);
        return 0;
    }
    if (n==3 && contient(s,s->pos[1],s->pos[2],"ще") && est(mot(s,s->pos[2]-1),"на") &&
        contient(s,s->moyenne,s->n,"вимірювань") && contient(s,s->moyenne,s->n,"трьох")) {
        bool hausse=contient(s,s->pos[1],s->pos[2],"підвищить збільшить зросте");
        bool baisse=contient(s,s->pos[1],s->pos[2],"знизить зменшить знизиться");
        if (hausse==baisse) return 2;
        snprintf(formule->texte,sizeof formule->texte,"(%.11s+%.11s+(%.11s%c%.11s))/3",
                 s->val[0],s->val[1],s->val[1],hausse ? '+' : '-',s->val[2]);
        return 0;
    }
    if (n==2 && contient(s,s->moyenne,s->n,"вік") && contient(s,0,s->pos[0],"різницю різниця") &&
        est(suite(s,0),"років роки рік") && est(suite(s,1),"років роки рік") &&
        est(mot(s,s->pos[1]-1),"має")) {
        bool jeune=contient(s,s->pos[0],s->pos[1],"молодша молодший");
        bool age=contient(s,s->pos[0],s->pos[1],"старша старший");
        if (jeune==age || (age && s->entier[1]<s->entier[0])) return 2;
        snprintf(formule->texte,sizeof formule->texte,"(%.11s+(%.11s%c%.11s))/2",
                 s->val[1],s->val[1],jeune ? '+' : '-',s->val[0]);
        return 0;
    }
    return directe(s,formule) ? 0 : 2;
}

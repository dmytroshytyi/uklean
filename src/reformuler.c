/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les positions donnent le rôle des quantités. Chaque chiffre reste lié
   à sa position dans le texte original, même si la question vient avant. */
enum { QUANTITES = 8 };
typedef struct {
    char texte[LIGNE];
    const char *m[MOTS];
    int n, nb, pos[QUANTITES];
    char ref[QUANTITES][12];
    bool decimal;
} EnonceLibre;

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (k && (liste[k-1]=='*' ? n>=k-1 && !memcmp(s,liste,k-1)
                                   : n==k && !memcmp(s,liste,k))) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static const char *mot(const EnonceLibre *p, int i)
{
    return i>=0 && i<p->n ? p->m[i] : "";
}

static int chercher(const EnonceLibre *p, int debut, int fin, const char *liste)
{
    for (int i=debut; i<fin; ++i)
        if (est(mot(p,i),liste)) return i;
    return -1;
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

static bool decouper(EnonceLibre *p, const char *s, size_t taille)
{
    size_t k=0;
    mbstate_t entree={0}, sortie={0};
    bool actif=false;
    for (size_t i=0; i<taille;) {
        if (p->n>=MOTS || k+8>=sizeof p->texte) return false;
        if (chiffre(s[i])) {
            if (actif) return false;
            p->m[p->n++]="#";
            while (i<taille && chiffre(s[i])) ++i;
            if (i+1<taille && (s[i]==',' || s[i]=='.') && chiffre(s[i+1])) {
                ++i;
                size_t debut=i;
                while (i<taille && chiffre(s[i])) ++i;
                if (i-debut>2) return false;
                p->decimal=true;
            }
            continue;
        }
        wchar_t c;
        size_t lu=mbrtowc(&c,s+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc) c='\'';
        if (iswalpha(c) || c=='\'') {
            if (!actif) p->m[p->n++]=p->texte+k;
            char a[MB_LEN_MAX];
            size_t n=wcrtomb(a,(wchar_t)towlower(c),&sortie);
            if (n>4) return false;
            memcpy(p->texte+k,a,n);
            k+=n;
            actif=true;
        } else {
            if (!iswspace(c) && !wcschr(L".,:;?!«»",c)) return false;
            if (actif) p->texte[k++]=0;
            actif=false;
        }
    }
    p->texte[k]=0;
    return p->n>0;
}

/* Les formes obliques sont normalisées uniquement pour lire un cardinal.
   Le nom et le verbe qui le gouvernent restent disponibles. */
static bool relever(EnonceLibre *p)
{
    static const char *const cas[][2] = {
        {"одного однієї одному одній","один"}, {"двох двом","два"},
        {"трьох трьом","три"}, {"чотирьох чотирьом","чотири"},
        {"п'яти","п'ять"}, {"шести","шість"}, {"семи","сім"},
        {"восьми","вісім"}, {"дев'яти","дев'ять"}, {"десяти","десять"},
        {"одинадцяти","одинадцять"}, {"дванадцяти","дванадцять"},
        {"п'ятнадцяти","п'ятнадцять"}, {"двадцяти","двадцять"},
        {"тридцяти","тридцять"}, {"сорока","сорок"}, {"п'ятдесяти","п'ятдесят"},
        {"ста","сто"}, {"двохсот","двісті"}, {"трьохсот","триста"}
    };
    for (int i=0;i<p->n;++i)
        for (size_t j=0;j<sizeof cas/sizeof *cas;++j)
            if (est(p->m[i],cas[j][0])) { p->m[i]=cas[j][1]; break; }
    int k=0, slot=0;
    for (int i=0;i<p->n;) {
        const char *s=p->m[i];
        unsigned v=0;
        bool numerique=*s=='#';
        int lus=numerique ? 1 : (int)lire_numeral(p->m+i,(unsigned)(p->n-i),&v);
        if (lus) {
            if (p->nb==QUANTITES) return false;
            int j=p->nb++;
            p->pos[j]=k;
            if (numerique) p->ref[j][0]=(char)('a'+slot++);
            else snprintf(p->ref[j],sizeof p->ref[j],"%u",v);
            p->m[k++]="#";
        } else p->m[k++]=s;
        i+=lus?lus:1;
    }
    p->n=k;
    return p->nb>0 && chercher(p,0,k,"не ні або приблизно можливо кілька декілька")<0;
}

static char operation(const char *s)
{
    if (est(s,"додати додаю додал* додав додай* збільш*")) return '+';
    if (est(s,"відняти відніми* відняв віднял* відніма* віднім* зменш*")) return '-';
    if (est(s,"помнож* множ*")) return '*';
    if (est(s,"поділ* розділ* ділю ділити")) return '/';
    return 0;
}

/* Représenter la demande par une équation, y compris si l'inconnue
   est le diviseur ou le terme soustrait. Lean contrôle la substitution. */
static int inverse(const EnonceLibre *p, Ligne *f)
{
    if (p->nb<2 || p->nb>5) return 2;
    int fin=p->pos[p->nb-1], premier=p->pos[0];
    int but=chercher(p,0,fin,"одерж* отрима* вийш* дістал* дістати дорівню* результат* стало");
    bool cherche=chercher(p,0,p->n,"число числа скільки")>=0 &&
        chercher(p,0,p->n,"задум* як* скільки знайд* визнач* відгадай*")>=0;
    if (chercher(p,0,p->n,"число числа")<0 &&
        (chercher(p,0,but,"щоб")<0 || chercher(p,0,premier,"скільки")<0)) return 2;
    if (!cherche || but<0 || chercher(p,0,p->n,"грн грив* відсот* суму різницю разів більше менше")>=0) return 2;
    int pred[QUANTITES], n=0;
    for (int i=0;i<p->n;++i) {
        if (!operation(p->m[i])) continue;
        if (n==QUANTITES || i>=but) return 2;
        pred[n++]=i;
    }
    if (n!=p->nb-1 || but<p->pos[n-1]) return 2;
    char gauche[160]="x", solution[160];
    strcpy(solution,p->ref[n]);
    const char *direct="+-*/", *retour="-+/*";
    bool inverse_initial=false;
    for (int i=0;i<n;++i) {
        int j=pred[i], v=p->pos[i];
        if ((i && j<=p->pos[i-1]) || (i && j>v)) return 2;
        char op=operation(p->m[j]);
        if (op=='-' || op=='/') {
            inverse_initial = inverse_initial || (i==0 &&
                ((op=='-' && est(mot(p,v-1),"від з із зі")) ||
                 (op=='/' && (j>premier || est(mot(p,v+1),"на") ||
                    (est(mot(p,0),"на") && est(mot(p,1),"яке")) ))));
        }
        char tmp[160];
        if (inverse_initial && !i) snprintf(tmp,sizeof tmp,"(%s%cx)",p->ref[i],op);
        else snprintf(tmp,sizeof tmp,"(%.130s%c%s)",gauche,op,p->ref[i]);
        strcpy(gauche,tmp);
    }
    for (int i=n-1;i>=0;--i) {
        char op=operation(p->m[pred[i]]);
        char tmp[160];
        if (inverse_initial && !i) snprintf(tmp,sizeof tmp,"(%s%c%.130s)",p->ref[i],op,solution);
        else snprintf(tmp,sizeof tmp,"(%.130s%c%s)",solution,retour[strchr(direct,op)-direct],p->ref[i]);
        strcpy(solution,tmp);
    }
    snprintf(f->texte,sizeof f->texte,"?egal %s;%s;%s",solution,gauche,p->ref[n]);
    return 0;
}

/* La date de référence est aujourd'hui. Les deux intervalles se
   composent seulement si le texte indique les deux directions. */
static int chronologie(const EnonceLibre *p, Ligne *f)
{
    int a=p->pos[0], b=p->pos[1], c=p->pos[2];
    const char *ans="роки років рік";
    if (p->nb!=3 || !est(mot(p,a+1),ans) || !est(mot(p,b+1),ans) ||
        !est(mot(p,c+1),ans) || !est(mot(p,a+2),"тому назад") ||
        !est(mot(p,c-1),"через за") || chercher(p,a,b,"було мав мала")<0 ||
        chercher(p,b,c,"скільки")<0 || chercher(p,b,p->n,"їй йому мені тобі")<0 ||
        chercher(p,b,p->n,"старш* молодш* більше менше тоді після")>=0) return 2;
    snprintf(f->texte,sizeof f->texte,"%s+%s+%s",p->ref[1],p->ref[0],p->ref[2]);
    return 0;
}

static int arithmetique(const EnonceLibre *p, Ligne *f)
{
    if (p->nb!=2) return 2;
    int a=p->pos[0], b=p->pos[1];
    if (est(mot(p,a-1),"скільки") && est(mot(p,a-2),"на") &&
        b==a+2 && est(mot(p,a+1),"перевищує переважає") && b==p->n-1)
        snprintf(f->texte,sizeof f->texte,"%s-%s",p->ref[0],p->ref[1]);
    else if (est(mot(p,a-1),"від до") && b==a+2 && b==p->n-1 &&
             operation(mot(p,a+1)) && chercher(p,0,a,"якщо коли вийде отримаємо")>=0)
        snprintf(f->texte,sizeof f->texte,"%s%c%s",p->ref[0],operation(mot(p,a+1)),p->ref[1]);
    else return 2;
    return 0;
}

/* Isoler l’unité demandée, où qu’elle se trouve. Chaque quantité
   doit se convertir dans cette unité. Refuser les rapports et les retraits. */
static int composition(const EnonceLibre *p, Ligne *f)
{
    int q=chercher(p,0,p->n,"скільки яку яка який перевед* вираз* подай* запиш*");
    if (q<0 || chercher(p,0,p->n,"на кожн* раз* довш* коротш* менш* більш* різниц* "
        "втрат* забра* взял* залиш* відня* віддал* стал* заваж* половин* "
        "витрат* зріз* відріза* розріза* відстан* ширин* висот* перимет* площ*")>=0) return 2;
    int but=q+1;
    while (but<p->n && est(p->m[but],"у в всього загалом усього її його їх маса вага довжина об'єм")) ++but;
    bool conversion=est(mot(p,q),"перевед* вираз* подай* запиш*");
    if (conversion && est(mot(p,but),"#")) but=p->pos[p->nb-1]+3;
    if (but>=p->n || est(mot(p,but),"#")) return 2;
    if (q>p->pos[0] && chercher(p,0,p->n,"важить важать завдовжки довжин* маса вага об'єм пройш* проїха* пробіг* подола*")<0) return 2;
    if (q<p->pos[0] && !conversion && !est(mot(p,but+1),"в у міститься становить")) return 2;
    if (q<p->pos[0] && p->pos[0]-but>3) return 2;
    char terme[32];
    f->texte[0]=0;
    for (int j=0;j<p->nb;++j) {
        int i=p->pos[j];
        if (j>0 && i-p->pos[j-1]>3 &&
            chercher(p,p->pos[j-1],i,"ще додатково потім")<0) return 2;
        if (!terme_mesure(p->ref[j],mot(p,i+1),mot(p,but),terme)) return 2;
        if (j) strcat(f->texte,"+");
        strcat(f->texte,terme);
    }
    return 0;
}

int implicite(const char *texte, size_t taille, Ligne *f)
{
    EnonceLibre p={0};
    if (!decouper(&p,texte,taille) || !relever(&p)) return 2;
    if (!inverse(&p,f) || !arithmetique(&p,f) || !chronologie(&p,f)) return 0;
    return 2;
}

int reformuler(const char *texte, size_t taille, Ligne *f)
{
    EnonceLibre p={0};
    if (!decouper(&p,texte,taille) || !relever(&p)) return 2;
    return composition(&p,f);
}

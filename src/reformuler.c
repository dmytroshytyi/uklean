/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include "noms.h"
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
const char *cardinal_normalise(const char *mot)
{
    static const char *const cas[][2] = {
        {"одного однієї одному одній","один"}, {"двох двом двоє","два"},
        {"трьох трьом троє","три"}, {"чотирьох чотирьом четверо","чотири"},
        {"п'яти п'ятеро","п'ять"}, {"шести шестеро","шість"}, {"семи","сім"},
        {"восьми","вісім"}, {"дев'яти","дев'ять"}, {"десяти","десять"},
        {"одинадцяти","одинадцять"}, {"дванадцяти","дванадцять"},
        {"шістнадцяти","шістнадцять"}, {"п'ятнадцяти","п'ятнадцять"}, {"двадцяти","двадцять"},
        {"тридцяти","тридцять"}, {"сорока","сорок"}, {"п'ятдесяти","п'ятдесят"},
        {"ста","сто"}, {"двохсот","двісті"}, {"трьохсот","триста"}
    };
    for (size_t j=0;j<sizeof cas/sizeof *cas;++j)
        if (est(mot,cas[j][0])) return cas[j][1];
    return mot;
}

static bool relever(EnonceLibre *p)
{
    for (int i=0;i<p->n;++i) p->m[i]=cardinal_normalise(p->m[i]);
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

/* Une répétition est liée à une action, jamais à un animal précis.
   Les noms d'action servent aussi à vérifier l'unité de la question. */
typedef struct { const char *verbes, *unites; bool sonore; } ActionRepetee;
static const ActionRepetee actions[] = {
    {"кряк* кахк* крек* квак* кумк*","крякан* кахкан* крекан* квакан*",true},
    {"нявк* м'явк* занявк*","нявкан* м'явкан*",true},
    {"гавк* загавк* загавч*","гавкан* гавкот*",true},
    {"ухну* ухал*","ухан*",true},
    {"кукурік* закукурік*","кукурікан*",true},
    {"цвіріньк* цвірінч* цвірк* чирик*","цвірінькан* цвіркан* чирикан*",true},
    {"пискну* запища* пища*","писк* піск*",true},
    {"кува* кукну*","куван*",true},
    {"плесн* плеска* лясн* хлопн* поплеска*","оплеск* плеск* хлопк*",true},
    {"вдари* удари* стук* постука* вдаря*","удар* стук* стусан*",true},
    {"дзвонил* дзвоня* задзвон* продзвен* продзвон* задзвен* дзеленьк* дзеньк*","дзвінк* удар* дзеленч*",true},
    {"свис* засвист* свист*","свист* свистк*",true},
    {"сигналіз* просигнал* засигнал*","сигнал*",true},
    {"підстрибну* підстриба* стрибну* стриба* перестриб* підскоч*","стрибк* підскок*",false},
    {"присіл* присів присідаю* присідал*","присідан*",false},
    {"відтисну* віджали*","віджиман* відтискан*",false},
    {"блим* мигн* спалахну* засвіти*","спалах* блиман*",false},
    {"оберну* поверну*","оберт* поворот*",false},
    {"крокну* ступи*","крок*",false},
    {"зігра* загра* грали","нот* мелоді*",false},
    {"проспіва* заспіва* співал*","рядк* піс* куплет*",false},
    {"вистріли* стріля*","постріл*",true},
    {"надрукува* друкува*","сторін* аркуш*",false},
    {"постави* задал*","запитан* питан*",false},
    {"подал* пода* вида*","сигнал* звук*",false},
    {"зроби* викона*","удар* крок* стрибк* оплеск* присідан* віджиман* повторен* оберт* постріл* спалах*",false}
};

static bool fois(const char *s)
{
    return est(s,"раз рази разів разу");
}

static const char *frequence(const char *s)
{
    if (est(s,"раз разу одноразово одинарно")) return "1";
    if (est(s,"двічі дворазово")) return "2";
    if (est(s,"тричі триразово")) return "3";
    return NULL;
}

static bool lemme_acteur(const char *s, char lemme[64])
{
    return nom_vesum(s,'m',lemme) || nom_vesum(s,'f',lemme) || nom_vesum(s,'s',lemme);
}

static int repetitions(const EnonceLibre *p, Ligne *f)
{
    int q=chercher(p,0,p->n,"скільки");
    if (p->decimal || q<0 || p->nb>3 || chercher(p,q+1,p->n,"скільки")>=0 ||
        chercher(p,0,p->n,"більш* менш* ніж тільки лише деякі частина крім через щодня хвилин* секунд* годин години годину")>=0) return 2;
    int a=0, b=q, fin=p->n;
    if (q<p->pos[0]) {
        a=chercher(p,q+1,p->n,"якщо коли");
        if (a<0) return 2;
        fin=a++;
        b=p->n;
    }
    int verbe=-1;
    const ActionRepetee *act=NULL;
    for (int i=a;i<b;++i) {
        for (size_t j=0;j<sizeof actions/sizeof *actions;++j) {
            if (!est(p->m[i],actions[j].verbes)) continue;
            if (act && act!=&actions[j]) return 2;
            verbe=i;
            act=&actions[j];
            break;
        }
    }
    if (!act) return 2;
    int qui=-1, nb=-1;
    bool un_seul=false;
    const char *taux=NULL, *unite=NULL;
    for (int j=0;j<p->nb;++j) {
        int i=p->pos[j];
        if (i>q && i<fin && !strcmp(p->ref[j],"1")) {
            un_seul=true;
            continue;
        }
        if (i<a || i>=b) return 2;
        const char *suite=mot(p,i+1);
        if (fois(suite) || est(suite,act->unites) || (act->sonore && est(suite,"звук*"))) {
            if (taux) return 2;
            nb=i;
            taux=p->ref[j];
            if (!fois(suite)) unite=suite;
        } else {
            if (qui>=0 || i+1>=b || est(suite,"# разом з із зі і й та дні днів роки років раз*")) return 2;
            qui=j;
        }
    }
    if (qui<0) return 2;
    for (int i=a;i<b;++i) {
        const char *v=frequence(p->m[i]);
        if (!v || (i>0 && est(p->m[i-1],"#"))) continue;
        if (taux) return 2;
        nb=i;
        taux=v;
    }
    if (!taux || (act==&actions[sizeof actions/sizeof *actions-1] && !unite)) return 2;
    int sujet=p->pos[qui];
    bool chacun=chercher(p,a,b,"кожн* кожен по")>=0;
    bool ensemble=chercher(p,a,b,"сумарно загалом усього всього")>=0;
    if (ensemble && chacun) return 2;
    if (!chacun && (sujet>verbe || (nb>verbe && nb-verbe>4))) return 2;
    int u=q+1;
    while (u<fin && est(p->m[u],"всього усього разом загалом було пролунало почули ми")) ++u;
    if (u>=fin) return 2;
    const char *nom=p->m[u];
    bool individuel=un_seul || chercher(p,q+1,fin,"кожн* кожен перш* другий друга друге третій третя третє")>=0;
    bool groupe=chercher(p,a,b,"разом")>=0;
    if (individuel && (ensemble || groupe) && !chacun) return 3;
    if (individuel && chercher(p,q+1,fin,"всього загалом усього")>=0) return 3;
    if (unite && !fois(nom)) {
        char x[64], y[64];
        if (strcmp(nom,unite) && (!lemme_acteur(unite,x) || !lemme_acteur(nom,y) || strcmp(x,y))
            && !(act->sonore && est(nom,"звук*"))) return 3;
    }
    if (fois(nom) && chercher(p,u+1,fin,act->verbes)<0 &&
        chercher(p,u+1,fin,"вони всього загалом разом усього")<0) return 2;
    if (!fois(nom) && !est(nom,act->unites) && !(act->sonore && est(nom,"звук*"))) {
        char x[64], y[64];
        if (strcmp(nom,mot(p,sujet+1)) &&
            (!lemme_acteur(nom,x) || !lemme_acteur(mot(p,sujet+1),y) || strcmp(x,y))) return 2;
        strcpy(f->texte,p->ref[qui]);
        return 0;
    }
    if (individuel && ensemble) return 2;
    if (ensemble || individuel) strcpy(f->texte,taux);
    else snprintf(f->texte,sizeof f->texte,"?chaque %s*%s",p->ref[qui],taux);
    return 0;
}

int implicite(const char *texte, size_t taille, Ligne *f)
{
    EnonceLibre p={0};
    if (!decouper(&p,texte,taille) || !relever(&p)) return 2;
    int code=repetitions(&p,f);
    if (code!=2) return code;
    if (!inverse(&p,f) || !arithmetique(&p,f) || !chronologie(&p,f)) return 0;
    return 2;
}

int reformuler(const char *texte, size_t taille, Ligne *f)
{
    EnonceLibre p={0};
    if (!decouper(&p,texte,taille) || !relever(&p)) return 2;
    return composition(&p,f);
}

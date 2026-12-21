/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include "noms.h"
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Une comparaison relie deux grandeurs. Par exemple, « Петро має на 3
   більше, ніж Іван » impose Petro = Ivan + 3. La quantité connue peut
   appartenir à l'un ou l'autre participant, ou être leur somme. */
enum { MAX_LIENS = 4, MAX_NOMS = MAX_LIENS + 1 };
typedef struct {
    char texte[LIGNE];
    const char *mot[MOTS];
    bool majuscule[MOTS], debut[MOTS], phrase[MOTS];
    int n, question, fin;
} PhraseComparee;
typedef struct { char code[256]; int64_t n, d; } Nombre;
typedef struct {
    int pos, fin, suivant;
    char op;
    Nombre quantite, date;
} Mesure;
typedef struct { int gauche, droite; Nombre facteur, ecart; } Lien;
typedef struct {
    int n, nb, nom[MAX_NOMS];
    Lien liens[MAX_LIENS];
} Comparaison;

static const Nombre zero = {"0",0,1}, un = {"1",1,1};
static const char *const plus = "більше більший більша більшим більшою старша старший старше довший довше дорожче дорожча дорожчий важчий вищий вища";
static const char *const moins = "менше менший менша меншим меншою молодша молодший молодше коротший коротше дешевше дешевша дешевший легший нижчий нижча";
static const char *const somme = "разом всього загалом загальна загальну загальний загальне загальні загальних усього сума суму обидві обидва обох всіх";
static const char *const jours = "понеділок вівторок середу четвер п'ятницю суботу неділю січні лютому березні квітні травні червні липні серпні вересні жовтні листопаді грудні";

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    while (*liste) {
        size_t k = strcspn(liste," ");
        if (k == n && !memcmp(s,liste,k)) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static const char *mot(const PhraseComparee *p, int i)
{
    return i >= 0 && i < p->n ? p->mot[i] : "";
}

static int chercher(const PhraseComparee *p, int debut, int fin, const char *liste)
{
    for (int i=debut; i<fin; ++i)
        if (est(mot(p,i),liste)) return i;
    return -1;
}

static bool decouper(PhraseComparee *p, const char *texte, size_t taille)
{
    size_t k=0;
    mbstate_t entree={0}, sortie={0};
    bool actif=false, debut=true, phrase=true;
    for (size_t i=0; i<taille;) {
        if (k+6 >= sizeof p->texte || p->n >= MOTS) return false;
        wchar_t c;
        size_t lu = mbrtowc(&c,texte+i,taille-i,&entree);
        if (!lu || lu > taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc) c='\'';
        if (c==',' && actif && p->mot[p->n-1][0]>='0' && p->mot[p->n-1][0]<='9' &&
            i+3<=taille && texte[i]>='0' && texte[i]<='9' &&
            texte[i+1]>='0' && texte[i+1]<='9' && texte[i+2]>='0' && texte[i+2]<='9' &&
            (i+3==taille || texte[i+3]<'0' || texte[i+3]>'9')) continue;
        if (iswalnum(c) || c=='\'') {
            if (!actif) {
                p->debut[p->n]=debut;
                p->phrase[p->n]=phrase;
                phrase=false;
                p->majuscule[p->n]=iswupper(c);
                p->mot[p->n++]=p->texte+k;
                debut=false;
            }
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,(wchar_t)towlower(c),&sortie);
            if (n>4) return false;
            memcpy(p->texte+k,octets,n);
            k+=n;
            actif=true;
        } else {
            if (actif) p->texte[k++]=0;
            actif=false;
            if (wcschr(L".,!?;:",c)) {
                if (i<taille && texte[i]>='0' && texte[i]<='9') return false;
                debut=true;
                if (wcschr(L".!?",c)) phrase=true;
            } else if (!iswspace(c) && !wcschr(L"$—–-",c)) return false;
            else if (wcschr(L"-–",c) && i<taille && texte[i]>='0' && texte[i]<='9') return false;
        }
    }
    p->texte[k]=0;
    int q=chercher(p,0,p->n,"скільки обчисліть обчисли визначте знайди знайдіть");
    if (q<0)
        for (int i=0;i<p->n;++i)
            if (p->debut[i] && est(p->mot[i],"яка який яке які")) q=i;
    if (q<0 || chercher(p,q+1,p->n,"скільки")>=0) return false;
    p->question=q;
    p->fin=chercher(p,q+1,p->n,"якщо");
    if (p->fin<0) p->fin=p->n;
    return true;
}

/* Distinguer « на три більше » de « в три рази більше » et conserver
   l'ordre des paramètres que le lecteur de formules retrouvera. */
static bool relever_mesures(const PhraseComparee *p, Mesure *m, int *n, Nombre *quand)
{
    int slot=0;
    Nombre date=zero;
    bool ages=chercher(p,0,p->n,"вік віку віці віків старший старша молодший молодша")>=0 &&
              chercher(p,p->question,p->fin,"вік віку віці віків років")>=0;
    for (int i=0;i<p->n;++i) {
        bool question=i>=p->question && i<p->fin;
        if (p->phrase[i] || i==p->question || i==p->fin) date=zero;
        const char *s=p->mot[i];
        unsigned v=0;
        int lus=(int)lire_numeral(p->mot+i,(unsigned)(p->n-i),&v);
        bool doublement=est(s,"вдвічі удвічі втричі утричі");
        bool moitie=est(s,"половину половина половини");
        if (doublement || moitie) {
            v=est(s,"втричі утричі") ? 3 : 2;
            lus=1;
        }
        if (!lus && *s>='1' && *s<='9' && strlen(s)<=9 && strspn(s,"0123456789")==strlen(s)) {
            v=(unsigned)strtoul(s,NULL,10);
            lus=1;
        }
        if (!lus) {
            if (strpbrk(s,"0123456789")) return false;
            continue;
        }
        Nombre valeur={{0},v,1};
        bool chiffre=*s>='0' && *s<='9';
        if (chiffre) {
            if (slot>=26) return false;
            valeur.code[0]=(char)('a'+slot++);
        } else snprintf(valeur.code,sizeof valeur.code,"%u",v);
        bool futur=est(mot(p,i-1),"через");
        if (futur || est(mot(p,i+lus+1),"тому")) {
            if (!ages || !est(mot(p,i+lus),"рік роки років") || date.n) return false;
            if (futur) date=valeur;
            else {
                date.n=-valeur.n;
                snprintf(date.code,sizeof date.code,"(0-%.16s)",valeur.code);
            }
            if (question) *quand=date;
            i+=lus;
            continue;
        }
        if (question) {
            if (chiffre || doublement || moitie) return false;
            i+=lus-1;
            continue;
        }
        if (*n>=MAX_LIENS+1 || v==0) return false;
        Mesure *a=&m[(*n)++];
        a->pos=i;
        a->suivant=a->fin=i+lus;
        a->quantite=valeur;
        a->date=date;
        bool fois=doublement || est(mot(p,a->fin),"рази разів");
        bool ajout=est(mot(p,i-1),"на");
        if (moitie) a->op='/';
        else if (fois || ajout) {
            int limite=a->fin+4;
            if (limite>p->n) limite=p->n;
            for (int j=a->fin;j<limite;++j) {
                if (j==p->question || p->debut[j]) break;
                if (strpbrk(p->mot[j],"0123456789")) return false;
                if (est(p->mot[j],plus)) a->op=fois ? '*' : '+';
                if (est(p->mot[j],moins)) a->op=fois ? '/' : '-';
                if (a->op) { a->fin=j+1; break; }
            }
            if (!a->op && doublement && est(mot(p,i+1),"вік кількість ціну")) a->op='*';
            if (!a->op) return false;
        }
        i=a->fin-1;
    }
    return *n>=2;
}

/* La casse et la flexion permettent de rattacher une quantité à son nom.
   L'ambiguïté entre deux noms existants interdit toute fusion. */
static bool ressemble(const char *a, const char *b)
{
    if (!strcmp(a,b)) return true;
    size_t n=0;
    while (a[n] && a[n]==b[n]) ++n;
    while (n && ((unsigned char)a[n]&0xc0)==0x80) --n;
    const char *fins="а о и я і ї ю у е ів іх их ому ій ої ою ові еві ого ом ею ий ій";
    return n>=4 && (!a[n] || est(a+n,fins)) && (!b[n] || est(b+n,fins));
}

static int reconnaitre(const Comparaison *g, const PhraseComparee *p, int i)
{
    int trouve=-1;
    for (int j=0;j<g->n;++j) {
        if (!ressemble(p->mot[i],p->mot[g->nom[j]])) continue;
        if (trouve>=0) return -2;
        trouve=j;
    }
    return trouve;
}

static int inscrire(Comparaison *g, const PhraseComparee *p, int i)
{
    if (i<0) return -1;
    int j=reconnaitre(g,p,i);
    if (j!=-1) return j;
    if (g->n>=MAX_NOMS) return -1;
    g->nom[g->n]=i;
    return g->n++;
}

static bool banal(const char *s)
{
    return strlen(s)<3 || strpbrk(s,"0123456789") || est(s,plus) || est(s,moins) ||
        est(s,somme) || est(s,"якщо коли де як хто дні кількість кількості кількістю мають має мав була було був є буде отримав "
        "він вона його її ними їх їй їхній моя мене своїх свого це то там зараз лише ніж за ще вже друг "
        "роки років рік вік віку стільки тому та але потім однак тоді під щоб при всіх саме так "
        "знайшов виповнилося купив купила продала продали зібрав зібрала коштує коштують коштувала важить була витратила "
        "той того які яка яку якої якого який від нього неї свою ваш вони ви твого поділили ім'я також дала дає отримала що години годин днів хвилин доларів грошей балів очок фунтів акрів годину книги книг нині "
        "рази разів удвічі вдвічі втричі утричі половина половину на за для або день протягом тоді");
}

/* Chercher en priorité les participants nommés puis les groupes répétés. */
static int etiquette(const PhraseComparee *p, int debut, int fin)
{
    int meilleur=-1, note=0;
    if (fin>p->n) fin=p->n;
    for (int i=debut;i<fin;++i) {
        const char *s=p->mot[i];
        if (banal(s) && !(p->majuscule[i] && *s>='a' && *s<='z')) continue;
        int rang=est(s,jours) ? 6 : (p->majuscule[i] && !p->debut[i]) ? 4 : p->majuscule[i] ? 3 : 1;
        if (est(s,"перший першому другий другому третій третьому")) rang=5;
        for (int j=0;j<p->n;++j)
            if ((j<debut || j>=fin) && ressemble(s,p->mot[j])) { ++rang; break; }
        if (rang>note) { meilleur=i; note=rang; }
    }
    return meilleur;
}

static bool composer(Nombre *r, Nombre x, char op, Nombre y)
{
    if ((op=='+' || op=='-') && !strcmp(y.code,"0")) { *r=x; return true; }
    if (op=='+' && !strcmp(x.code,"0")) { *r=y; return true; }
    if ((op=='*' || op=='/') && !strcmp(y.code,"1")) { *r=x; return true; }
    if (op=='*' && !strcmp(x.code,"1")) { *r=y; return true; }
    if ((op=='*' || op=='/') && !strcmp(x.code,"0")) { *r=zero; return true; }
    /* Même borne de 31 bits que le compilateur de fractions. Ne jamais arrondir un effectif. */
    int64_t num=op=='+' ? x.n*y.d+y.n*x.d : op=='-' ? x.n*y.d-y.n*x.d :
                op=='*' ? x.n*y.n : x.n*y.d;
    int64_t den=op=='/' ? x.d*y.n : x.d*y.d;
    if (den<=0) return false;
    int64_t a=llabs(num), b=den;
    while (b) { int64_t t=a%b; a=b; b=t; }
    r->n=num/a;
    r->d=den/a;
    if (llabs(r->n)>INT32_MAX || r->d>INT32_MAX) return false;
    int n=snprintf(r->code,sizeof r->code,"(%s%c%s)",x.code,op,y.code);
    return n>0 && n<(int)sizeof r->code;
}

/* Un sommet représente une quantité, un arc une relation y = ax + b. */
static int debut_fait(const PhraseComparee *p, int i)
{
    while (i>0 && !p->debut[i] && !est(p->mot[i],"якщо")) --i;
    return i;
}

static int fin_fait(const PhraseComparee *p, int i)
{
    while (i<p->n && !p->debut[i] && i!=p->question) ++i;
    return i;
}

static bool relier(const PhraseComparee *p, Comparaison *g, Mesure *m, int n, int *base)
{
    *base=-1;
    for (int i=0;i<n;++i) {
        Mesure a=m[i];
        if (!a.op) {
            if (*base!=-1) return false;
            *base=i;
            continue;
        }
        if (g->nb>=MAX_LIENS) return false;
        Lien *l=&g->liens[g->nb];
        int debut=debut_fait(p,a.pos);
        int sujet=etiquette(p,debut,a.pos);
        l->facteur=un;
        l->ecart=zero;
        if (a.op=='+' || a.op=='-') {
            if (!composer(&l->ecart,zero,a.op,a.quantite)) return false;
            if (i+1<n && (m[i+1].op=='*' || m[i+1].op=='/') &&
                m[i+1].pos-a.fin<=3 && chercher(p,a.fin,m[i+1].pos,"ніж за")>=0 &&
                etiquette(p,a.fin,m[i+1].pos)<0)
                a=m[++i];
        }
        if ((a.op=='*' || a.op=='/') && !composer(&l->facteur,un,a.op,a.quantite))
            return false;
        /* Les deux âges sont exprimés à la même date. Pour aujourd'hui,
           y+t = k(x+t)+b devient y = kx + b + (k-1)t. */
        if (a.date.n) {
            Nombre correction;
            if (!composer(&correction,l->facteur,'-',un) ||
                !composer(&correction,correction,'*',a.date) ||
                !composer(&l->ecart,l->ecart,'+',correction)) return false;
        }
        int fin=fin_fait(p,a.fin);
        int pivot=chercher(p,a.fin,fin,"ніж за");
        if (est(mot(p,fin),"ніж") && fin!=p->question) pivot=fin;
        if (pivot>=0 && pivot+1<p->n) fin=fin_fait(p,pivot+1);
        int reference=pivot<0 ? -1 : etiquette(p,pivot+1,fin);
        if ((a.op=='/' && est(p->mot[a.pos],"половину половина половини")) ||
            (a.op=='*' && pivot<0 && est(mot(p,a.fin),"вік кількість ціну"))) {
            if (est(mot(p,a.fin),"того тих") && est(mot(p,fin),"що"))
                fin=fin_fait(p,fin+1);
            reference=etiquette(p,a.fin,fin);
        }
        bool meme_liste=i>0 && m[i-1].pos>=debut;
        if ((meme_liste || chercher(p,debut,a.pos,"побачив побачила")>=0) &&
            reference>=0 && !p->majuscule[reference]) {
            int article=etiquette(p,a.pos+1,pivot>=0 ? pivot : fin);
            if (article>=0) sujet=article;
        }
        if (sujet<0 || (pivot>a.fin && !p->majuscule[sujet] &&
                        !est(p->mot[sujet],jours) && reference>=0 &&
                        !p->majuscule[reference] && i>0 &&
                        chercher(p,debut_fait(p,m[i-1].pos),m[i-1].pos,p->mot[sujet])>=0)) {
            int autre=etiquette(p,a.fin,pivot>=0 ? pivot : fin);
            if (autre>=0) sujet=autre;
        }
        if (sujet<0 && g->nb && est(p->mot[debut],"яка яку якого якої який у в"))
            sujet=g->nom[g->liens[g->nb-1].droite];
        /* Avec plusieurs antécédents, la base de comparaison doit être explicite. */
        if (reference<0 && g->nb && pivot<0 && !est(mot(p,a.fin),"того тих")) return false;
        if (reference<0 && i>0) {
            if (m[i-1].op && g->nb>0) reference=g->nom[g->liens[g->nb-1].gauche];
            else reference=etiquette(p,debut_fait(p,m[i-1].pos),m[i-1].pos);
        }
        if (m[i].op=='*' && pivot<0 && reference>=0 && i>0 &&
            m[i-1].op==0 && sujet>=0 && ressemble(p->mot[sujet],p->mot[reference])) {
            reference=etiquette(p,m[i-1].fin,fin_fait(p,m[i-1].fin));
            sujet=etiquette(p,debut,debut+1);
            if (sujet<0) sujet=etiquette(p,debut+1,debut+2);
        }
        if (sujet<0 && g->nb && est(p->mot[debut],"та і"))
            sujet=g->nom[g->liens[g->nb-1].gauche];
        if (sujet<0 && i && est(p->mot[debut],"що") && !m[i-1].op)
            sujet=etiquette(p,debut_fait(p,m[i-1].pos),m[i-1].pos);
        if (sujet<0 && g->nb && i && a.pos>p->fin &&
            est(mot(p,p->fin+1),"вона він"))
            sujet=etiquette(p,p->question+1,p->fin);
        l->gauche=inscrire(g,p,sujet);
        l->droite=inscrire(g,p,reference);
        if (l->gauche<0 || l->droite<0 || l->gauche==l->droite) return false;
        ++g->nb;
    }
    /* Deux rapports connus à des dates distinctes déterminent les deux âges. */
    if (*base<0 && g->nb==2 && g->n==2 && g->liens[0].gauche==g->liens[1].gauche &&
        chercher(p,0,p->n,"через тому")>=0) {
        const Lien *x=&g->liens[0], *y=&g->liens[1];
        Nombre facteur, ecart;
        if (!composer(&facteur,x->facteur,'-',y->facteur) ||
            !composer(&ecart,y->ecart,'-',x->ecart)) return false;
        if (facteur.n<0 && (!composer(&facteur,zero,'-',facteur) ||
            !composer(&ecart,zero,'-',ecart))) return false;
        if (!composer(&m[0].quantite,ecart,'/',facteur)) return false;
        m[0].pos=-1;
        m[0].date=zero;
        *base=0;
        --g->nb;
    }
    return *base>=0 && g->n==g->nb+1 && g->nb>0;
}

static unsigned acteurs(const PhraseComparee *p, const Comparaison *g, int debut, int fin)
{
    unsigned masque=0;
    for (int i=debut;i<fin;++i) {
        int j=reconnaitre(g,p,i);
        if (j>=0) masque|=1u<<j;
    }
    return masque;
}

/* Si le total est connu, exprimer chaque sommet sous la forme ax+b.
   Sommer les coefficients permet alors de déterminer la seule inconnue. */
static bool resoudre(const Comparaison *g, int depart, bool total, Nombre valeur, Nombre *y)
{
    Nombre a[MAX_NOMS]={0}, b[MAX_NOMS]={0};
    a[depart]=un;
    b[depart]=zero;
    for (int i=0;i<g->nb;++i) {
        bool change=false;
        for (int j=0;j<g->nb;++j) {
            Lien l=g->liens[j];
            int x=l.droite, z=l.gauche;
            if (a[x].code[0] && !a[z].code[0]) {
                if (!composer(&a[z],a[x],'*',l.facteur) ||
                    !composer(&b[z],b[x],'*',l.facteur) ||
                    !composer(&b[z],b[z],'+',l.ecart)) return false;
            } else if (a[z].code[0] && !a[x].code[0]) {
                if (!composer(&a[x],a[z],'/',l.facteur) ||
                    !composer(&b[x],b[z],'-',l.ecart) ||
                    !composer(&b[x],b[x],'/',l.facteur)) return false;
            } else continue;
            change=true;
        }
        if (!change) break;
    }
    Nombre pente=zero, decalage=zero;
    for (int i=0;i<g->n;++i) {
        if (!a[i].code[0]) return false;
        if (total && (!composer(&pente,pente,'+',a[i]) ||
                      !composer(&decalage,decalage,'+',b[i]))) return false;
    }
    if (total && (!composer(&valeur,valeur,'-',decalage) ||
                  !composer(&valeur,valeur,'/',pente))) return false;
    for (int i=0;i<g->n;++i) {
        if (!composer(&y[i],valeur,'*',a[i]) || !composer(&y[i],y[i],'+',b[i])) return false;
        if (y[i].n<0 || y[i].d!=1) return false;
    }
    return true;
}

static int conclure(const PhraseComparee *p, const Comparaison *g, Mesure base,
                    Nombre quand, Ligne *f)
{
    int debut=base.pos<0 ? 0 : debut_fait(p,base.pos);
    int fin=base.pos<0 ? 0 : fin_fait(p,base.fin);
    unsigned connus=acteurs(p,g,debut,fin);
    int premier=debut;
    while (premier>0 && !p->phrase[premier]) --premier;
    if (premier>=p->question && premier<p->fin) premier=p->fin;
    bool total=chercher(p,premier,fin,somme)>=0 ||
               chercher(p,premier,fin,"поділили поділити розділили розділити ділять поділяють поділено між")>=0;
    if (!connus && chercher(p,debut,base.pos,"у в має")>=0 &&
        chercher(p,base.fin,fin,"на рази")<0 && base.fin<fin &&
        chercher(p,0,p->n,"як також")<0 && p->question>base.pos) {
        bool groupe=false;
        for (int j=0;j<g->n;++j)
            if (chercher(p,g->nom[j]+1,g->nom[j]+2,p->mot[base.fin])>=0)
                groupe=true;
        if (groupe) total=true;
    }
    int depart=-1;
    if (total || base.pos<0) depart=g->liens[0].droite;
    else {
        for (int i=0;i<g->n;++i) if (connus & (1u<<i)) {
            if (depart>=0) return 2;
            depart=i;
        }
        if (depart<0) return 2;
    }
    Nombre y[MAX_NOMS];
    for (int i=0;i<(total ? g->n : 1);++i)
        if (!composer(&base.quantite,base.quantite,'-',base.date)) return 2;
    if (!resoudre(g,depart,total,base.quantite,y)) return 2;
    int q=p->question;
    unsigned cible=acteurs(p,g,q,p->fin);
    for (int i=q+1;i<p->fin;++i)
        if (p->majuscule[i] && (est(p->mot[i-1],"і та й") ||
            est(mot(p,i+1),"і та й")) && reconnaitre(g,p,i)<0) return 2;
    if (chercher(p,q,p->fin,"після завтра вчора згодом наступного наступному")>=0) return 2;
    bool ensemble=chercher(p,q,p->fin,somme)>=0;
    bool moyenne=chercher(p,q,p->fin,"середня середній середнє середньому")>=0;
    bool ecart=chercher(p,q,p->fin,"різниця різницю різниці більше менше")>=0;
    if (chercher(p,q,p->fin,"ці всіх цілому")>=0 || chercher(p,q,p->fin,"всі двоє троє")>=0 ||
        (q && est(p->mot[q-1],somme)) || (chercher(p,q,p->fin,"них")>=0 && !cible))
        ensemble=true;
    if (!ecart && (cible & (cible-1)) && chercher(p,q,p->fin,"та і й")>=0)
        ensemble=true;
    if (!ecart && !ensemble && !moyenne && g->n==2 && !cible &&
        chercher(p,q,p->fin,"дітей квітів речей тварин фруктів")>=0) ensemble=true;
    if (ensemble && cible && !(cible & (cible-1)) && !moyenne &&
        chercher(p,q,p->fin,"разом всіх обидва обидві обох загальну")<0) {
        for (int i=0;i<g->n;++i)
            if ((cible & (1u<<i)) && p->majuscule[g->nom[i]]) ensemble=false;
    }
    if (ensemble || moyenne) {
        if (total || ecart) return 2;
        if (!cible || !(cible & (cible-1))) cible=(1u<<g->n)-1;
    } else if (!cible || (!total && base.pos>=0 && cible==(1u<<depart))) return 2;
    Nombre resultat=zero;
    unsigned combien=0;
    for (int i=0;i<g->n;++i) if (cible & (1u<<i)) {
        if (!composer(&y[i],y[i],'+',quand) || y[i].n<0 ||
            !composer(&resultat,resultat,ecart && combien ? '-' : '+',y[i])) return 2;
        ++combien;
    }
    if (chercher(p,q,p->fin,"тиждень")>=0 && chercher(p,0,q,"день")>=0) {
        Nombre semaine={"7",7,1};
        if (!composer(&resultat,resultat,'*',semaine)) return 2;
    }
    if (ecart) {
        if (combien!=2) return 2;
        snprintf(f->texte,sizeof f->texte,"abs(%s)",resultat.code);
    } else if (moyenne) snprintf(f->texte,sizeof f->texte,"%s/%u",resultat.code,combien);
    else {
        if (!ensemble && combien!=1) return 2;
        strcpy(f->texte,resultat.code);
    }
    return 0;
}

/* Un prix en euros et un prix en hryvnias ne sont pas directement comparables.
   Pour les biens, VESUM rattache par exemple яблука et яблук à яблуко. */
static bool objet(const char *s, char lemme[64])
{
    if (est(s,"рік років роки вік віку")) { strcpy(lemme,"рік"); return true; }
    if (est(s,"рази разів удвічі вдвічі втричі утричі половина половину ніж за у в на і та якщо"))
        return false;
    return nom_vesum(s,'m',lemme) || nom_vesum(s,'f',lemme) || nom_vesum(s,'s',lemme);
}

static bool coherent(const PhraseComparee *p, const Comparaison *g, const Mesure *m, int n, int base)
{
    int devises=0;
    if (chercher(p,0,p->n,"долар долари доларів долара доларах usd")>=0) ++devises;
    if (chercher(p,0,p->n,"грн гривні гривень гривня гривню uah")>=0) ++devises;
    if (chercher(p,0,p->n,"євро eur")>=0) ++devises;
    if (devises>1) return false;
    if (chercher(p,p->question,p->fin,"вага маса вагу масу")>=0 &&
        chercher(p,0,p->question,"вагою вага вагу важить важать кг грамів фунтів кілограмів")<0)
        return false;
    if (chercher(p,p->question,p->fin,"коштує коштують ціна вартість")>=0 &&
        chercher(p,0,p->question,"коштує коштують коштувала коштував ціна вартість")<0 &&
        !devises) return false;
    char connu[64], autre[64];
    int i=m[base].suivant;
    if (i>=p->n || p->debut[i] || !objet(p->mot[i],connu)) return true;
    if (reconnaitre(g,p,i)>=0) return true;
    for (int j=0;j<n;++j) {
        i=m[j].suivant;
        if (i>=p->n || i>=m[j].fin) continue;
        /* L'unité peut suivre le comparatif, comme dans « на 7 більше груш ». */
        if ((m[j].op=='+' || m[j].op=='-') && est(p->mot[i],"більше менше")) ++i;
        if (i>=p->n || p->debut[i] || !objet(p->mot[i],autre)) continue;
        if (strcmp(autre,connu) && reconnaitre(g,p,i)<0) return false;
    }
    i=p->question+1;
    while (i<p->fin && est(p->mot[i],"всього усього загалом більше менше")) ++i;
    if (i>=p->fin || !est(p->mot[p->question],"скільки") || !objet(p->mot[i],autre)) return true;
    return !strcmp(autre,connu) || reconnaitre(g,p,i)>=0 ||
           (est(autre,"гроші") && devises==1) || est(autre,"час вік");
}

int comparaisons(const char *texte, size_t taille, Ligne *formule)
{
    PhraseComparee p={0};
    Comparaison g={0};
    Mesure m[MAX_LIENS+1]={0};
    int n=0,base;
    Nombre quand=zero;
    if (!texte || !formule || !taille || taille>=LIGNE ||
        !decouper(&p,texte,taille) ||
        /* Une couleur en tête qualifie un groupe. Le lecteur dédié
           exige le même objet dans les faits et dans la question. */
        couleur_groupe(mot(&p,0)) ||
        chercher(&p,0,p.n,"відсотків відсотки раніше можливо не кожен кожна кожну нього "
                 "заощадити щодня щороку щотижня щомісяця щогодини щохвилини "
                 "третину третина чверть чверті двох третини дюжину")>=0 ||
        !relever_mesures(&p,m,&n,&quand) || !relier(&p,&g,m,n,&base) ||
        (m[base].pos>=0 && !coherent(&p,&g,m,n,base))) return 2;
    return conclure(&p,&g,m[base],quand,formule);
}

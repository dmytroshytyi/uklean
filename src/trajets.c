/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "trajets.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

typedef struct {
    Ligne texte;
    const char *m[MOTS];
    unsigned n;
} Proposition;

typedef struct {
    char nom[64], qualite[64], complement[128], texte[128];
} Lieu;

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

static bool lire_phrase(Proposition *p, const char *s)
{
    if (normaliser_calcul(s,&p->texte)) return false;
    char *suite=NULL;
    for (char *m=strtok_r(p->texte.texte," ",&suite);m;m=strtok_r(NULL," ",&suite)) {
        if (p->n>=MOTS || strpbrk(m,"+-*/=()")) return false;
        p->m[p->n++]=m;
    }
    return p->n>0;
}

/* Le dictionnaire fournit le lemme. Seuls les prédicats qui expriment
   un déplacement du sujet sont retenus, indépendamment du nom du sujet. */
static bool mouvement(const char *s, char v[64])
{
    return nom_vesum(s,'v',v) && est(v,
        "стрибнути зістрибнути перестрибнути вистрибнути заскочити зіскочити перескочити вискочити "
        "перейти пройти піти вийти прийти зайти зійти вилізти залізти перелізти полізти злізти "
        "переміститися переселитися повернутися перебратися пересісти спуститися піднятися "
        "перебігти побігти забігти вибігти прибігти збігти "
        "перелетіти полетіти злетіти вилетіти прилетіти залетіти "
        "попливти перепливти випливти запливти припливти поповзти переповзти "
        "переїхати виїхати приїхати поїхати заїхати перекотитися скотитися впасти упасти випасти");
}

static bool suffixe(const char *s, const char *fin)
{
    size_t n=strlen(s), k=strlen(fin);
    return n>=k && !memcmp(s+n-k,fin,k);
}

/* Les formes passées indiquent une action accomplie. Un pluriel nu ne
   fixe jamais le nombre d'individus qui ont changé de lieu. */
static bool accord_verbe(const char *s, unsigned n)
{
    size_t k=strlen(s);
    if (suffixe(s,"ся") || suffixe(s,"сь")) k-=strlen("ся");
    char base[64];
    if (!k || k>=sizeof base) return false;
    memcpy(base,s,k);
    base[k]=0;
    if (suffixe(base,"ли")) return n>1;
    if (suffixe(base,"ло")) return n==1 || n>=5;
    return n==1 && (suffixe(base,"в") || suffixe(base,"ла") ||
                    suffixe(base,"г") || suffixe(base,"з"));
}

static char accord_nombre(unsigned n)
{
    if (n%100>=11 && n%100<=14) return 'm';
    if (n%10==1) return 's';
    return n%10>=2 && n%10<=4 ? 'f' : 'm';
}

/* Avec un collectif, le nom reste au génitif pluriel, même après deux. */
static unsigned quantite(const char *const *m, unsigned taille, unsigned *n, char *cas)
{
    static const char *const collectifs[]={
        "двоє","троє","четверо","п'ятеро","шестеро","семеро","восьмеро","дев'ятеро","десятеро"
    };
    for (unsigned i=0;i<sizeof collectifs/sizeof *collectifs;++i)
        if (!strcmp(*m,collectifs[i])) {
            *n=i+2;
            *cas='m';
            return 1;
        }
    unsigned lus=lire_numeral(m,taille,n);
    if (!lus) *n=1;
    *cas=accord_nombre(*n);
    return lus;
}

static bool joindre(const char *const *m, unsigned a, unsigned b, char texte[128])
{
    size_t n=0;
    for (unsigned i=a;i<b;++i) {
        size_t k=strlen(m[i]);
        if (n+k+1>=128) return false;
        if (n) texte[n++]=' ';
        memcpy(texte+n,m[i],k);
        n+=k;
    }
    texte[n]=0;
    return true;
}

static bool adjectif(const char *s, char radical[64])
{
    static const char *const fins[]={
        "ого","ому","ої","ій","ім","их","іх","ий","а","я","у","ю","е","є","і","ї"
    };
    for (size_t i=0;i<sizeof fins/sizeof *fins;++i) {
        if (!suffixe(s,fins[i])) continue;
        size_t n=strlen(s)-strlen(fins[i]);
        if (n<4 || n>=64) return false;
        memcpy(radical,s,n);
        radical[n]=0;
        return true;
    }
    return false;
}

static bool origine(const char *s) { return est(s,"з із зі від"); }
static bool position(const char *s) { return est(s,"у в на"); }
static bool direction(const char *s) { return position(s) || est(s,"до"); }

static bool tete(const char *s, char cas, char lemme[64])
{
    char variante[64];
    bool seul=nom_vesum(s,cas,lemme);
    char pluriel=cas=='g' ? 'm' : cas=='l' ? 'r' : 'f';
    if (!nom_vesum(s,pluriel,variante)) return seul;
    if (seul && strcmp(variante,lemme)) {
        /* Le rôle spatial écarte un homonyme animé seulement lorsque
           VESUM classe explicitement l'autre lecture comme inanimée. */
        if (nom_vesum(lemme,'o',NULL) && nom_vesum(variante,'a',NULL)) return true;
        if (!nom_vesum(lemme,'a',NULL) || !nom_vesum(variante,'o',NULL)) return false;
    }
    strcpy(lemme,variante);
    return true;
}

/* La source appelle le génitif. Une destination suit « до » au génitif
   ou « на », « у », « в » à l'accusatif. La question emploie le locatif. */
static bool lieu(const char *const *m, unsigned a, unsigned b, char cas, Lieu *v)
{
    if (a+2>b || b-a>6 || !joindre(m,a,b,v->texte)) return false;
    unsigned i=a+1;
    if (i+1<b && est(m[i],"цьому цій цих")) ++i;
    if (!tete(m[i],cas,v->nom)) {
        if (i+1>=b || !adjectif(m[i],v->qualite) || !tete(m[i+1],cas,v->nom))
            return false;
        ++i;
    }
    ++i;
    /* Les compléments du lieu restent attachés à ce lieu. */
    for (unsigned j=i;j<b;++j) {
        if (nom_vesum(m[j],'g',NULL) || nom_vesum(m[j],'m',NULL)) continue;
        char r[64];
        if (j+1==b || !adjectif(m[j],r)) return false;
    }
    return joindre(m,i,b,v->complement);
}

static bool correspond(const Lieu *description, const Lieu *question)
{
    return !strcmp(description->nom,question->nom) &&
        (!question->qualite[0] || !strcmp(description->qualite,question->qualite)) &&
        (!question->complement[0] || !strcmp(description->complement,question->complement));
}

/* Essayer chaque position du sujet. Le verbe, le sujet et les deux
   groupes prépositionnels doivent couvrir la proposition entière. */
static bool lieux(const Proposition *p, unsigned verbe, unsigned a, unsigned b,
                  Lieu *source, Lieu *but)
{
    for (unsigned i=0;i<p->n;) {
        if (i==verbe) { ++i; continue; }
        if (i==a) { i=b; continue; }
        bool depart=origine(p->m[i]);
        if (!depart && !direction(p->m[i])) return false;
        Lieu *v=depart ? source : but;
        if (v->nom[0]) return false;
        unsigned debut=i++;
        while (i<p->n && i!=verbe && i!=a && !origine(p->m[i]) && !direction(p->m[i])) ++i;
        char cas=depart || est(p->m[debut],"до") ? 'g' : 's';
        if (!lieu(p->m,debut,i,cas,v)) return false;
    }
    return source->nom[0] && but->nom[0] &&
           !(correspond(source,but) && correspond(but,source));
}

static int deplacement(const Proposition *p, Trajet *t, Lieu *source, Lieu *but)
{
    unsigned verbe=p->n, actions=0;
    bool depuis=false, vers=false, negatif=false;
    for (unsigned i=0;i<p->n;++i) {
        char v[64];
        const char *s=p->m[i];
        if (origine(s)) depuis=true;
        if (direction(s)) vers=true;
        if (est(s,"не ні жоден жодна якщо або чи")) negatif=true;
        if (!mouvement(s,v)) continue;
        ++actions;
        verbe=i;
        strcpy(t->verbe,v);
    }
    if (verbe==p->n || !depuis || !vers) return 2;
    if (negatif || actions!=1) return 3;
    for (unsigned i=0;i<p->n;++i) {
        unsigned n;
        char cas;
        unsigned lus=quantite(p->m+i,p->n-i,&n,&cas);
        unsigned j=i+lus;
        if (!n || j>=p->n || (i<=verbe && verbe<=j) || !accord_verbe(p->m[verbe],n)) continue;
        char nom[64];
        if (!nom_vesum(p->m[j],cas,nom)) continue;
        if (!lus && strcmp(p->m[j],nom)) continue;
        Lieu de={0}, a={0};
        if (!lieux(p,verbe,i,j+1,&de,&a)) continue;
        if (t->nombre) return 3;
        *source=de;
        *but=a;
        t->nombre=n;
        strcpy(t->objet,nom);
        strcpy(t->source,de.texte);
        strcpy(t->but,a.texte);
    }
    return t->nombre ? 0 : 3;
}

/* Le stock doit décrire le même objet au même point de départ. */
static bool inventaire(const Proposition *p, const Lieu *de, const Lieu *a, Trajet *t)
{
    const char *m[MOTS];
    unsigned n=0;
    for (unsigned i=0;i<p->n;++i) {
        char v[64];
        if (est(p->m[i],"спочатку всього усього")) continue;
        if (nom_vesum(p->m[i],'v',v) && est(v,"бути сидіти стояти лежати знаходитися перебувати"))
            continue;
        m[n++]=p->m[i];
    }
    for (unsigned i=0;i<n;++i) {
        unsigned nombre;
        char cas;
        unsigned lus=quantite(m+i,n-i,&nombre,&cas);
        if (!lus) continue;
        unsigned j=i+lus;
        char nom[64];
        if (j>=n || (i && j+1!=n) || !nom_vesum(m[j],cas,nom) ||
            strcmp(nom,t->objet) || nombre<t->nombre) return false;
        unsigned debut=i ? 0 : j+1, fin=i ? i : n;
        Lieu ici={0};
        if (debut>=fin || !position(m[debut]) || !lieu(m,debut,fin,'l',&ici) ||
            !correspond(de,&ici) || correspond(a,&ici)) return false;
        t->stock=true;
        t->initial=nombre;
        return true;
    }
    return false;
}

/* « Rester » ne précise pas où compter. Une question sans lieu et
   sans portée globale garde cette inconnue, même avec un stock initial. */
static bool question(const Proposition *p, const Lieu *de, const Lieu *a, Trajet *t)
{
    const char *m[MOTS];
    bool globale=false, demande=false, etat=false;
    unsigned n=0;
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->m[i];
        char v[64];
        if (est(s,"скільки")) {
            if (demande) return false;
            demande=true;
        } else if (est(s,"всього усього загалом разом сумарно")) globale=true;
        else if (est(s,"тепер зараз наразі")) continue;
        else if (nom_vesum(s,'v',v) && est(v,"залишитися зостатися лишитися бути стати")) {
            if (etat) return false;
            etat=true;
        } else m[n++]=s;
    }
    if (!demande || !n) return false;
    bool avant=position(m[0]);
    unsigned objet=avant ? n-1 : 0;
    char nom[64];
    if (!nom_vesum(m[objet],'m',nom) || strcmp(nom,t->objet)) return false;
    if (n==1) {
        t->cible=globale ? GLOBAL : LIEU_INCONNU;
        return true;
    }
    Lieu ici={0};
    unsigned debut=avant ? 0 : 1, fin=avant ? n-1 : n;
    if (!position(m[debut]) || !lieu(m,debut,fin,'l',&ici)) return false;
    bool depart=correspond(de,&ici), arrivee=correspond(a,&ici);
    if (depart==arrivee) return false;
    t->cible=depart ? DEPART : ARRIVEE;
    return true;
}

int lire_trajet(const char *texte, size_t taille, Trajet *t)
{
    if (!texte || !t || !taille || taille>=LIGNE || memchr(texte,0,taille)) return 2;
    char copie[LIGNE];
    memcpy(copie,texte,taille);
    copie[taille]=0;
    Proposition lignes[3]={0};
    char *suite=NULL;
    unsigned n=0;
    for (char *s=strtok_r(copie,".?!;\r\n",&suite);s;s=strtok_r(NULL,".?!;\r\n",&suite)) {
        s+=strspn(s," \t");
        if (!*s) continue;
        if (n==3 || !lire_phrase(&lignes[n++],s)) return 2;
    }
    if (n<2) return 2;
    bool demande=false;
    for (unsigned i=0;i<lignes[n-1].n;++i)
        if (est(lignes[n-1].m[i],"скільки")) demande=true;
    if (!demande) return 2;
    Lieu de={0}, a={0};
    Trajet lecture={0};
    int code=deplacement(&lignes[n-2],&lecture,&de,&a);
    if (code) return code;
    if (n==3 && !inventaire(lignes,&de,&a,&lecture)) return 3;
    if (!question(&lignes[n-1],&de,&a,&lecture)) return 3;
    *t=lecture;
    return 0;
}

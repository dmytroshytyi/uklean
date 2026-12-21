/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une relation relie une quantité à une période. Une fréquence multiplie
   la quantité. Une capacité permet ensuite de passer aux lots entiers. */
enum { AUCUN, SEC, MIN, HEURE, JOUR, SEMAINE, MOIS, AN, FOIS, NOM, MAX_RELATIONS=8 };
typedef struct {
    int pos, unite, par;
    char v[16];
} RelationTemps;
typedef struct {
    Ligne lignes[3];
    const char *m[MOTS];
    int n, q, cible, periode, nb, noms;
    char lemmes[16][64];
    RelationTemps x[MAX_RELATIONS];
} Rythme;

static bool est(const char *texte, const char *liste)
{
    size_t n=strlen(texte);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (n==k && !memcmp(texte,liste,n)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

static const char *mot(const Rythme *r, int i)
{
    return i<0 || i>=r->n ? "" : r->m[i];
}

static bool dans(const Rythme *r, int debut, int fin, const char *mots)
{
    for (int i=debut;i<fin;++i) if (est(mot(r,i),mots)) return true;
    return false;
}

static int temps(const char *s)
{
    static const char *const formes[]={
        "", "секунда секунду секунд секунди с сек", "хвилина хвилину хвилини хвилин хв хвилинах",
        "год годину година години годин годинах", "день дні днів дня доба добу доби діб денного",
        "тиждень тижні тижнів тижня", "місяць місяці місяців місяця", "рік роки років року"
    };
    for (int i=SEC;i<=AN;++i) if (est(s,formes[i])) return i;
    return 0;
}

static int unite(Rythme *r, const char *s)
{
    int t=temps(s);
    if (t) return t;
    if (est(s,"раз рази разів разу")) return FOIS;
    char nom[64];
    if (est(s,"миль милі миля милю милях")) strcpy(nom,"миля");
    else if (est(s,"км кілометр кілометри кілометрів кілометрах")) strcpy(nom,"кілометр");
    else if (est(s,"м метр метри метрів")) strcpy(nom,"метр");
    else if (est(s,"кг кілограм кілограми кілограмів")) strcpy(nom,"кілограм");
    else if (est(s,"фунти фунтів фунта фунт")) strcpy(nom,"фунт");
    else if (est(s,"ярдів ярди ярд")) strcpy(nom,"ярд");
    else if (est(s,"футів фути фут")) strcpy(nom,"фут");
    else if (!nom_vesum(s,'m',nom) && !nom_vesum(s,'f',nom) &&
             !nom_vesum(s,'s',nom) && !nom_vesum(s,'l',nom)) return 0;
    for (int i=0;i<r->noms;++i) if (!strcmp(r->lemmes[i],nom)) return NOM+i;
    if (r->noms==16) return 0;
    strcpy(r->lemmes[r->noms],nom);
    return NOM+r->noms++;
}

static int periode(const Rythme *r, int i)
{
    const char *s=mot(r,i);
    if (est(s,"щодня щоденно щоранку щоночі щовечора")) return JOUR;
    if (est(s,"щотижня щотижнево")) return SEMAINE;
    if (est(s,"щомісяця щомісячно")) return MOIS;
    if (est(s,"щорічно щороку")) return AN;
    if (est(s,"щоразу щораз")) return FOIS;
    if (est(s,"на за / кожного кожної кожну кожен кожний кожній кожному")) return temps(mot(r,i+1));
    return 0;
}

/* Deux familles séparées évitent d'imposer une durée à un mois civil. */
static int facteur(int petite, int grande)
{
    if (petite==MOIS && grande==AN) return 12;
    if (petite>0 && petite<=AN && petite==grande) return 1;
    if (petite<SEC || grande>SEMAINE || petite>=grande) return 0;
    static const int secondes[]={0,1,60,3600,86400,604800};
    return secondes[grande]/secondes[petite];
}

static int frequence(const Rythme *r, int i, int fin)
{
    if (dans(r,i,fin,"двічі")) return 2;
    if (dans(r,i,fin,"тричі")) return 3;
    return 1;
}

static bool decouper(Rythme *r, const char *texte, size_t taille)
{
    char copie[sizeof r->lignes];
    size_t k=0;
    int chiffres=0;
    for (size_t i=0;i<taille;) {
        if (k+4>=sizeof copie) return false;
        char c=texte[i++];
        if (c>='0' && c<='9') {
            if (++chiffres>MAX_RELATIONS) return false;
            bool positif=c!='0';
            while (i<taille && texte[i]>='0' && texte[i]<='9') positif|=texte[i++]!='0';
            if (i+1<taille && (texte[i]==',' || texte[i]=='.') && texte[i+1]>='0' && texte[i+1]<='9') {
                ++i;
                while (i<taille && texte[i]>='0' && texte[i]<='9') positif|=texte[i++]!='0';
            }
            if (!positif) return false;
            copie[k++]='1';
        } else copie[k++]=strchr("!?.;\r\n\"",c)?',':c;
    }
    copie[k]=0;
    r->q=-1;
    size_t debut=0;
    for (int b=0;debut<k;++b) {
        if (b==3) return false;
        size_t fin=debut+LONGUEUR-32;
        if (fin>=k) fin=k;
        else while (fin>debut && copie[fin]!=' ') --fin;
        if (fin==debut) return false;
        copie[fin]=0;
        Ligne *ligne=r->lignes+b;
        if (normaliser_calcul(copie+debut,ligne)) return false;
        debut=fin+1;
        char *suite=NULL;
        for (char *s=strtok_r(ligne->texte," ",&suite);s;s=strtok_r(NULL," ",&suite)) {
            if (r->n==MOTS || est(s,"* + = доларів долари євро ціна коштує грошей відсотків відсоток")) return false;
            if (est(s,"скільки яку яка якою який якій розрахуйте обчисліть наскільки")) r->q=r->n;
            r->m[r->n++]=s;
        }
    }
    if (r->q<0) return false;
    int parametre=0, precedent=0;
    for (int i=0;i<r->n;++i) {
        const char *s=mot(r,i);
        if (est(s,"- /") && est(mot(r,i+1),"1")) return false;
        unsigned v=0;
        int lus=(int)lire_numeral(r->m+i,(unsigned)(r->n-i),&v);
        if (!lus) {
            if (est(s,"двох двома")) v=2;
            if (est(s,"трьох троє трьома")) v=3;
            if (est(s,"чотирьох чотирма")) v=4;
            if (est(s,"п'яти п'ятьма")) v=5;
            if (est(s,"шести шістьох шістьма")) v=6;
            if (est(s,"семи сімох сімома")) v=7;
            if (est(s,"восьми вісьмох вісьмома")) v=8;
            if (est(s,"дев'яти дев'ятьох дев'ятьма")) v=9;
            if (est(s,"десяти десятьох десятьма")) v=10;
            if (!v) continue;
            lus=1;
        }
        bool chiffre=est(s,"1");
        if (!chiffre && v==1 && !temps(mot(r,i+lus))) continue;
        if (!v || r->nb==MAX_RELATIONS) return false;
        RelationTemps *x=r->x+r->nb++;
        x->pos=i;
        if (chiffre) x->v[0]=(char)('a'+parametre++);
        else snprintf(x->v,sizeof x->v,"%u",v);
        i+=lus-1;
        if (est(mot(r,i+1),"-")) ++i;
        x->unite=unite(r,mot(r,i+1));
        for (int j=i+2;j<i+6;++j) {
            if (est(mot(r,j),", 1 і та але щоб або")) break;
            x->par=periode(r,j);
            if (x->par) break;
        }
        for (int j=x->pos-1;j>=precedent && !x->par;--j) {
            if (est(mot(r,j),",")) break;
            if (!est(mot(r,j),"за на /")) x->par=periode(r,j);
        }
        precedent=i+2;
    }
    if (parametre!=chiffres || r->nb<2) return false;
    int j=r->q+1;
    if (est(mot(r,j),"ще більше всього загалом")) ++j;
    r->cible=unite(r,mot(r,j));
    for (;j<r->n;++j) {
        int p=periode(r,j);
        if (p) r->periode=p;
    }
    return true;
}

/* Un trajet a un sens. Pour la distance entre deux points, les tronçons
   parcourus dans des directions opposées se compensent. */
static int sens(const Rythme *r, int debut, int fin)
{
    if (dans(r,debut,fin,"північ")) return 1;
    if (dans(r,debut,fin,"південь")) return -1;
    if (dans(r,debut,fin,"схід")) return 2;
    if (dans(r,debut,fin,"захід")) return -2;
    return 0;
}

static bool trajets(Rythme *r, Ligne *f)
{
    const RelationTemps *a=r->x,*b=a+1,*c=b+1;
    int n=r->nb, q=r->q;
    bool distance=dans(r,q,r->n,"відстань відстані шлях");
    bool duree=est(mot(r,q+1),"часу час") || (r->cible>=SEC && r->cible<=HEURE);
    if (n==2 && a->par==b->unite && b->unite>=SEC && b->unite<=HEURE) {
        const RelationTemps *temp=a;
        a=b;
        b=temp;
    }
    if (n==2 && a->unite>=SEC && a->unite<=HEURE && b->par==a->unite && b->unite>=NOM &&
        (distance || r->cible==b->unite) && dans(r,0,r->n,"швидкістю швидкість")) {
        int rep=frequence(r,0,r->n);
        bool aller_retour=dans(r,0,r->n,"туди") && dans(r,0,r->n,"назад");
        if (aller_retour && rep==1 && !dans(r,0,r->n,"один бік")) return false;
        if (rep>1 && (!aller_retour || !r->periode || !dans(r,0,q,"місяць тиждень день"))) return false;
        if (dans(r,0,r->n,"зупинка зупинки зупинок менше більше інша змінив змінила")) return false;
        for (int i=q;i<r->n;++i) {
            if (est(mot(r,i),"м км метрах кілометрах милях милі миль") &&
                unite(r,mot(r,i))!=b->unite) return false;
        }
        snprintf(f->texte,sizeof f->texte,"%s*%s*%d",a->v,b->v,rep*(aller_retour?2:1));
        return true;
    }
    if (n==2 && a->unite>=NOM && a->unite==b->unite && duree &&
        dans(r,0,r->n,"половини половинною половину")) {
        if (a->par && !b->par && dans(r,a->pos,b->pos,"половинною") &&
            dans(r,b->pos,r->n,"тієї тієїж")) {
            snprintf(f->texte,sizeof f->texte,"2*%s/%s",b->v,a->v);
            return true;
        }
        if (!a->par && b->par && dans(r,0,a->pos,"повернутися повернувся повернулась") &&
            dans(r,0,a->pos,"шляху")) {
            snprintf(f->texte,sizeof f->texte,"2*%s/%s",a->v,b->v);
            return true;
        }
    }
    if (n==3 && !a->par && a->unite>=NOM && b->unite==a->unite && c->unite==a->unite &&
        b->par && c->par==b->par && duree && dans(r,0,r->n,"половина половину") &&
        dans(r,0,r->n,"інша другу іншу друга")) {
        /* Même écriture que la somme des deux parts dans repartition.c.
           Le rapprochement des lecteurs compare les expressions exactes. */
        snprintf(f->texte,sizeof f->texte,"%s*((1/2)/%s+(1/2)/%s)",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && b->unite>=NOM && b->par && c->unite==b->par) {
        if (distance && !strcmp(a->v,"2") && dans(r,0,q,"протилежних") &&
            dans(r,b->pos,q,"повільніше швидше") && dans(r,b->pos,q,"вдвічі удвічі")) {
            snprintf(f->texte,sizeof f->texte,"%s*%s*3/%d",b->v,c->v,
                     dans(r,b->pos,q,"повільніше")?2:1);
            return true;
        }
        if (a->unite==FOIS && b->unite==r->cible && c->pos>q &&
            dans(r,a->pos,b->pos,"швидший швидша швидше") && dans(r,0,b->pos,"швидкістю")) {
            snprintf(f->texte,sizeof f->texte,"%s*%s/%s",b->v,c->v,a->v);
            return true;
        }
    }
    if (n>=4 && n%2==0 && distance && dans(r,q,r->n,"між") && b->unite>=NOM) {
        int axe=0;
        size_t k=0;
        for (int i=0;i<n;i+=2) {
            const RelationTemps *d=r->x+i,*v=d+1;
            int dir=sens(r,i?r->x[i-1].pos+1:0,d->pos);
            if (!dir || (axe && axe!=dir && axe!=-dir) || d->unite!=a->unite ||
                v->par!=d->unite || v->unite!=b->unite || d->par) return false;
            if (!axe) axe=dir;
            k+=(size_t)snprintf(f->texte+k,sizeof f->texte-k,"%s%s*%s",
                !i?"abs(":axe==dir?"+":"-",d->v,v->v);
        }
        strcpy(f->texte+k,")");
        return true;
    }
    return false;
}

/* Deux activités portent parfois la même unité mais se distinguent par
   un qualificatif. Exiger le même radical dans le même ordre. */
static bool qualifie(const Rythme *r, int i, int j)
{
    const char *x=mot(r,i+1), *y=mot(r,j+1);
    return strlen(x)>=6 && !strncmp(x,y,6);
}

static bool lots(Rythme *r, Ligne *f)
{
    const RelationTemps *a=r->x,*b=a+1,*c=b+1,*d=c+1;
    int n=r->nb, q=r->q, cible=r->cible;
    int rep=frequence(r,0,r->n);
    if (n==3 && a->unite==b->unite && a->unite>=NOM && b->par==0 &&
        c->unite==a->par && cible>=NOM && cible!=a->unite && c->pos>q &&
        dans(r,a->pos,b->pos,"міститься містить у в")) {
        const char *fonction=dans(r,q,r->n,"вистачило вистачить потрібно знадобиться")?"ceil":"";
        snprintf(f->texte,sizeof f->texte,"%s(%s*%s/%s)",fonction,a->v,c->v,b->v);
        return true;
    }
    if (n==3 && a->unite==b->unite && a->unite>=NOM && c->unite>=NOM &&
        c->par==cible && cible>=JOUR && cible<=AN && !a->par && !b->par &&
        dans(r,b->pos,c->pos,"одну один одне") && dans(r,q,r->n,"потрібно знадобиться")) {
        snprintf(f->texte,sizeof f->texte,"ceil(%s/(%s*%s))",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && a->unite==c->unite && a->unite>=NOM && a->par==c->par &&
        a->par && b->unite==cible && cible>=NOM && c->pos>q &&
        dans(r,q,c->pos,"ще") && dans(r,a->pos,b->pos,"від з кожної кожного")) {
        snprintf(f->texte,sizeof f->texte,"max(0,ceil(%s/%s)-%s)",c->v,a->v,b->v);
        return true;
    }
    if (n==3 && a->unite>=NOM && b->unite>=NOM && b->unite==c->unite &&
        rep>1 && dans(r,0,r->n,"день щодня") && !dans(r,0,q,"вдвічі удвічі")) {
        if (cible==JOUR && dans(r,q,r->n,"вистачить вистачає")) {
            snprintf(f->texte,sizeof f->texte,"%s/(%s*%s*%d)",c->v,a->v,b->v,rep);
            return true;
        }
        if (cible==b->unite && dans(r,q,r->n,"залишиться лишиться") &&
            dans(r,q,r->n,"тиждень") && dans(r,0,b->pos,"кожна кожен кожне")) {
            snprintf(f->texte,sizeof f->texte,"%s-%s*%s*%d*7",c->v,a->v,b->v,rep);
            return true;
        }
    }
    if (n==4 && rep>1 && a->unite>=NOM && b->unite==c->unite && c->unite>=NOM &&
        d->unite==JOUR && d->pos>q && dans(r,b->pos,c->pos,"день щодня") &&
        dans(r,b->pos,c->pos,"містить вміщує") && dans(r,q,r->n,"потрібно знадобиться")) {
        snprintf(f->texte,sizeof f->texte,"ceil(%s*%s*%s*%d/%s)",a->v,b->v,d->v,rep,c->v);
        return true;
    }
    if (n==4 && a->unite==b->unite && a->unite>=NOM && b->par==c->unite &&
        cible==b->par && c->pos<q && d->pos>q && d->unite==a->unite &&
        dans(r,q,d->pos,"ще") && dans(r,c->pos,q,"темпі швидкістю")) {
        snprintf(f->texte,sizeof f->texte,"max(0,ceil(%s/%s-%s))",d->v,b->v,c->v);
        return true;
    }
    /* Somme des temps par catégorie. La durée d'un lot est soit donnée
       directement, soit déduite d'un nombre d'unités par période. */
    if (n>=4 && n%2==0 && cible>=SEC && cible<=AN) {
        int div=facteur(a->unite,cible);
        bool debit=a->par==cible;
        if (!debit && !div) return false;
        size_t k=0;
        for (int i=0;i<n/2;++i) {
            const RelationTemps *x=r->x+i,*y=x+n/2;
            bool meme=false;
            int fin=i+1<n/2 ? r->x[i+1].pos : r->x[n/2].pos;
            for (int j=x->pos;j<fin-1;++j)
                if (qualifie(r,j,y->pos)) meme=true;
            if (x->par!=a->par || (x->unite!=a->unite && !debit) || y->par || !meme ||
                (i && qualifie(r,y->pos,r->x[n/2].pos))) return false;
            k+=(size_t)snprintf(f->texte+k,sizeof f->texte-k,"%s%s%c%s",i?"+":"(",y->v,debit?'/':'*',x->v);
        }
        snprintf(f->texte+k,sizeof f->texte-k,")/%d",debit?1:div);
        return true;
    }
    return false;
}

/* Le taux initial et sa variation doivent avoir la même unité.
   Le sens de la question indique si la durée est à trouver ou à utiliser. */
static bool variation(const Rythme *r, Ligne *f)
{
    const RelationTemps *a=r->x,*b=a+1,*c=b+1,*d=c+1;
    int n=r->nb, q=r->q, cible=r->cible;
    bool doublement=dans(r,0,q,"вдвічі удвічі");
    bool moins=dans(r,0,q,"менше коротше повільніше");
    bool plus=dans(r,0,q,"більше довше швидше");
    if (doublement && (moins!=plus) && n==2 && a->unite>=NOM && a->unite==b->unite &&
        !a->par && b->par && dans(r,b->pos,q,"вдвічі удвічі") &&
        dans(r,q,r->n,"вистачить потрібно знадобиться")) {
        int fct=facteur(b->par,cible);
        if (!fct) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%d/(%s*3*%d)",a->v,moins?2:1,b->v,fct);
        return true;
    }
    if (n==3 && doublement && (moins!=plus) && a->unite==cible &&
        cible>=SEC && cible<=HEURE && b->unite==FOIS && b->par==c->unite && b->par &&
        dans(r,a->pos,b->pos,"вдвічі удвічі") && dans(r,q,r->n,"і та разом загалом")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s*3/%d",a->v,b->v,c->v,moins?2:1);
        return true;
    }
    if (n==2 && doublement && plus && a->unite==cible && b->unite==cible && cible>=SEC &&
        cible<=HEURE && dans(r,0,a->pos,"разом") && dans(r,0,a->pos,"вдвічі удвічі")) {
        snprintf(f->texte,sizeof f->texte,"2*(%s+%s)",a->v,b->v);
        return true;
    }
    if (n==2 && doublement && plus && a->unite==cible && facteur(cible,b->unite) &&
        est(mot(r,a->pos-1),"на") && dans(r,a->pos,b->pos,"вдвічі удвічі")) {
        snprintf(f->texte,sizeof f->texte,"%s+2*%s*%d",a->v,b->v,facteur(cible,b->unite));
        return true;
    }
    if (n==2 && a->unite==b->unite && a->unite>=SEC && a->unite<=MIN &&
        dans(r,0,q,"одночасно") && dans(r,q,r->n,"більше") &&
        dans(r,q,r->n,"годину") && dans(r,a->pos,b->pos,"одного однієї")) {
        int fct=facteur(a->unite,HEURE);
        snprintf(f->texte,sizeof f->texte,"abs(floor(%d/%s)-floor(%d/%s))",fct,a->v,fct,b->v);
        return true;
    }
    if (n==3 && a->unite>=NOM && a->unite==b->unite && b->par==c->unite && b->par &&
        !a->par && !c->par) {
        if (cible==a->unite && dans(r,b->pos,c->pos,"вгору зростає збільшується") &&
            !dans(r,0,q,"половину половини")) {
            snprintf(f->texte,sizeof f->texte,"%s+%s*%s",a->v,b->v,c->v);
            return true;
        }
        if (cible==a->unite && dans(r,q,r->n,"залишиться лишиться") &&
            dans(r,a->pos,b->pos,"половиною половину") &&
            dans(r,a->pos,b->pos,"спорожнюється витрачає витрачають")) {
            snprintf(f->texte,sizeof f->texte,"%s/2-%s*%s",a->v,b->v,c->v);
            return true;
        }
        if (est(mot(r,a->pos-1),"кожні") && dans(r,q,r->n,"потрібно знадобиться") &&
            !dans(r,0,r->n,"вдвічі удвічі менше більше")) {
            snprintf(f->texte,sizeof f->texte,"floor(%s*%s/%s)",b->v,c->v,a->v);
            return true;
        }
    }
    if (n==4 && a->par==c->par && a->par==b->unite && b->unite==JOUR && a->unite==c->unite &&
        a->unite>=NOM && d->par==JOUR && cible==SEMAINE &&
        dans(r,c->pos,d->pos,"продовжує") && dans(r,q,r->n,"знадобиться потрібно")) {
        snprintf(f->texte,sizeof f->texte,"ceil(%s*%s/(7*(%s-%s)))",a->v,b->v,c->v,d->v);
        return true;
    }
    if (n==4 && a->par==HEURE && c->unite==MIN && est(mot(r,c->pos-1),"кожні") &&
        dans(r,b->pos,c->pos,"тануть зникають") && est(mot(r,q+1),"часу годин") &&
        qualifie(r,a->pos,d->pos)) {
        snprintf(f->texte,sizeof f->texte,"%s/(%s-%s*60/%s)",d->v,a->v,b->v,c->v);
        return true;
    }
    return false;
}

/* Jours nommés dans une fréquence hebdomadaire, y compris les répétitions
   qui reprennent une durée déjà indiquée pour un autre jour. */
static int jour(const Rythme *r, int debut, int fin)
{
    static const char *const jours[]={"понеділок","вівторок","середу","четвер","п'ятницю","суботу","неділю"};
    int masque=0;
    for (int j=0;j<7;++j) if (dans(r,debut,fin,jours[j])) masque|=1<<j;
    return masque;
}

static int compter(int masque)
{
    int n=0;
    for (;masque;masque>>=1) n+=masque&1;
    return n;
}

static bool hebdomadaire(const Rythme *r, Ligne *f)
{
    const RelationTemps *a=r->x,*b=a+1,*c=b+1,*d=c+1,*e=d+1;
    int n=r->nb,q=r->q;
    if ((n==2 || (n==3 && c->unite==SEMAINE && c->pos>q)) &&
        a->unite==r->cible && a->unite==b->unite && !a->par && !b->par &&
        dans(r,b->pos,q,"вдвічі удвічі") && dans(r,b->pos,q,"довше більше")) {
        int j=b->pos;
        while (j<q && !est(mot(r,j),"вдвічі удвічі")) ++j;
        int ref=jour(r,j,q), premier=jour(r,a->pos,b->pos), second=jour(r,b->pos,j);
        if (!ref || compter(ref)!=1 || ((ref&premier)>0)==((ref&second)>0)) return false;
        snprintf(f->texte,sizeof f->texte,"(%s+%s+2*%s)*%s",a->v,b->v,
                 ref&premier?a->v:b->v,n==3?c->v:"1");
        return true;
    }
    if (n==2 && b->unite==SEMAINE && a->unite==r->cible && b->pos>q &&
        dans(r,a->pos,q,"половину") && compter(jour(r,a->pos,q))==2 &&
        dans(r,a->pos,q,"кожні кожного щотижня")) {
        snprintf(f->texte,sizeof f->texte,"%s*3*%s/2",a->v,b->v);
        return true;
    }
    if (n==5 && e->unite==SEMAINE && b->par==JOUR && d->par==JOUR &&
        est(mot(r,b->pos+1),"-") && est(mot(r,d->pos+1),"-") &&
        !strncmp(mot(r,b->pos+2),"годин",strlen("годин")) &&
        !strncmp(mot(r,d->pos+2),"годин",strlen("годин")) && r->cible==HEURE &&
        a->pos+1==b->pos && c->pos+1==d->pos) {
        int j=jour(r,0,a->pos), k=jour(r,b->pos,c->pos);
        if (!j || !k || (j&k)) return false;
        snprintf(f->texte,sizeof f->texte,"(%d*%s*%s+%d*%s*%s)*%s",
                 compter(j),a->v,b->v,compter(k),c->v,d->v,e->v);
        return true;
    }
    return false;
}

/* Composer les taux consécutifs. Le quotient d'unités est toujours exact,
   sans arrondir un débit avant la dernière opération. */
static bool frequences(Rythme *r, Ligne *f)
{
    const RelationTemps *a=r->x,*b=a+1,*c=b+1,*d=c+1,*e=d+1,*g=e+1;
    int n=r->nb,q=r->q,cible=r->cible;
    if (n==3 && a->unite==HEURE && a->par==JOUR && b->unite==JOUR && c->par==HEURE &&
        c->unite==cible && c->pos<q && dans(r,c->pos,q,"гривень гривні гривню грн") &&
        dans(r,q,r->n,"заробив заробила отримав отримала заплатили") &&
        !dans(r,0,r->n,"перерву вихідних понаднормові подвійна")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && a->unite>=NOM && b->unite==cible && b->unite>=NOM && !b->par &&
        est(mot(r,c->pos-1),"кожні") && facteur(c->unite,r->periode) &&
        dans(r,a->pos,b->pos,"одному одній кожному кожній кожного кожної")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*floor(%d/%s)",a->v,b->v,facteur(c->unite,r->periode),c->v);
        return true;
    }
    if (n==3 && b->par==r->periode && b->par && c->unite==FOIS && cible==FOIS &&
        dans(r,a->pos,b->pos,"кожен кожна кожне") && est(mot(r,c->pos+2),"за на") &&
        b->unite==unite(r,mot(r,c->pos+3))) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==2 && a->unite>=NOM && b->unite==FOIS && b->par && r->periode==b->par &&
        dans(r,a->pos,b->pos,"кожній кожному кожен") &&
        dans(r,b->pos,q,"половину") && !dans(r,q,r->n,"разом усього")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s/2",a->v,b->v);
        return true;
    }
    if (n==2 && a->unite>=NOM && b->unite==cible && b->par==AN &&
        dans(r,b->pos,q,"кожного кожної") && dans(r,q,r->n,"десятиліття")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*10",a->v,b->v);
        return true;
    }
    if (n==4 && a->unite==d->unite && b->par==a->unite && b->unite>=NOM &&
        c->unite>=NOM && d->pos>q && dans(r,b->pos,c->pos,"кожній кожному") &&
        !strcmp(a->v,d->v) && dans(r,q,r->n,"загальну всього разом")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",d->v,b->v,c->v);
        return true;
    }
    if (n==4 && a->unite>=NOM && a->par && b->unite==FOIS && b->pos<q &&
        c->pos>q && c->unite>=NOM && d->unite==a->unite && est(mot(r,q+1),"часу") &&
        dans(r,b->pos,q,"більша більший швидше") && dans(r,c->pos,d->pos,"кожній кожному")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s/(%s*%s)",c->v,d->v,a->v,b->v);
        return true;
    }
    if (n==4 && c->unite==d->unite && d->unite==cible && cible>=NOM &&
        d->par && r->periode && facteur(d->par,r->periode) && b->pos<c->pos &&
        !a->par && !b->par && !c->par && dans(r,b->pos,c->pos,"споживає отримує з'їдає") &&
        dans(r,c->pos,d->pos,"споживає отримує з'їдає")) {
        snprintf(f->texte,sizeof f->texte,"(%s*%s+%s*%s)*%d",a->v,c->v,b->v,d->v,
                 facteur(d->par,r->periode));
        return true;
    }
    if (n==4 && c->unite==d->unite && d->unite==cible && c->par==d->par &&
        facteur(c->par,r->periode) && a->unite>=NOM && b->unite>=NOM &&
        dans(r,c->pos,d->pos,"решта інші решту")) {
        snprintf(f->texte,sizeof f->texte,"(%s*%s+(%s-%s)*%s)*%d",b->v,c->v,a->v,b->v,d->v,
                 facteur(c->par,r->periode));
        return true;
    }
    if ((n==4 || n==5) && a->unite==c->unite && a->unite>=NOM && a->par==b->unite &&
        c->par==d->unite && a->par==c->par && a->par && d->pos<q &&
        (n==4 || (e->pos>q && e->unite==d->unite)) &&
        (dans(r,q,r->n,"дюжин дюжини") ||
         (cible==a->unite && dans(r,q,r->n,"разом загалом усього всього"))) &&
        !dans(r,0,r->n,"понаднормові далі більше менше")) {
        int lot=dans(r,q,r->n,"дюжин дюжини")?12:1;
        snprintf(f->texte,sizeof f->texte,"(%s*%s+%s*%s)/%d",a->v,b->v,c->v,d->v,lot);
        return true;
    }
    if (n==6 && a->unite==FOIS && d->unite==FOIS && a->par==c->unite &&
        d->par==g->unite && b->unite==e->unite && cible==b->unite &&
        b->par==FOIS && e->par==FOIS && dans(r,q,r->n,"загалом разом усього")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s+%s*%s*%s",a->v,b->v,c->v,d->v,e->v,g->v);
        return true;
    }
    return false;
}

int cadences(const char *texte, size_t taille, Ligne *formule)
{
    Rythme r={0};
    Ligne f={0};
    if (!texte || !formule || !taille || taille>=sizeof r.lignes || memchr(texte,0,taille) ||
        !decouper(&r,texte,taille)) return 2;
    if (!trajets(&r,&f) && !hebdomadaire(&r,&f) && !lots(&r,&f) &&
        !variation(&r,&f) && !frequences(&r,&f)) return 2;
    *formule=f;
    return 0;
}

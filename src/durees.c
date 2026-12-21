/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une mesure comporte une unité et parfois une période.
   Dans « 12 км на день », les kilomètres sont l'unité et le jour la période.
   Les nombres écrits en chiffres restent des paramètres du texte. */
enum { RIEN, SEC, MIN, HEURE, JOUR, SEMAINE, MOIS, AN, FOIS, USD, EUR, UAH, NOM,
       CAPACITE = 10 };
typedef struct {
    char v[12];
    int u, par, i, fin;
    unsigned entier;
} Mesure;
typedef struct {
    Ligne lignes[4];
    const char *m[MOTS];
    int n, q, cible, periode, compte, noms;
    char lemmes[CAPACITE][64];
    Mesure x[CAPACITE];
} RecitTemps;

static const char *mot(const RecitTemps *t, int i)
{
    return i < 0 || i >= t->n ? "" : t->m[i];
}

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (n == k && !memcmp(s,liste,k)) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static bool dans(const RecitTemps *t, int i, int fin, const char *liste)
{
    for (; i < fin; ++i) if (est(mot(t,i),liste)) return true;
    return false;
}

static int unite(RecitTemps *t, const char *s)
{
    static const char *const formes[] = {
        "", "секунда секунду секунд секунди секунді секундах сек с",
        "хвилина хвилину хвилини хвилин хвилині хвилинах хв хвилинний хвилинну",
        "годину година години годин год годині годинах годинний годинну",
        "день дні днів дня днях доба доби добу діб добі добах денний денного",
        "тиждень тижні тижнів тижня тижнях", "місяць місяця місяці місяців місяцях", "рік роки років року році роках",
        "раз разів рази разу", "долар долари доларів долара usd", "євро eur",
        "гривня гривні гривень гривню грн uah"
    };
    for (int u=SEC;u<NOM;++u) if (est(s,formes[u])) return u;
    char nom[64];
    if (est(s,"км кілометр кілометри кілометрів кілометрах")) strcpy(nom,"кілометр");
    else if (est(s,"м метр метри метрів метрах")) strcpy(nom,"метр");
    else if (est(s,"см сантиметр сантиметри сантиметрів")) strcpy(nom,"сантиметр");
    else if (est(s,"миля милі миль милях милю")) strcpy(nom,"миля");
    else if (est(s,"кг кілограм кілограми кілограмів")) strcpy(nom,"кілограм");
    else if (est(s,"фунти фунтів фунта фунт")) strcpy(nom,"фунт");
    else if (est(s,"квартів кварт кварти кварта кварту")) strcpy(nom,"кварта");
    else if (est(s,"дзвінок дзвінків дзвінки")) strcpy(nom,"дзвінок");
    else if (est(s,"пост постів пости")) strcpy(nom,"пост");
    else if (!nom_vesum(s,'m',nom) && !nom_vesum(s,'f',nom) &&
             !nom_vesum(s,'s',nom) && !nom_vesum(s,'l',nom)) return RIEN;
    for (int i=0;i<t->noms;++i) if (!strcmp(nom,t->lemmes[i])) return NOM+i;
    if (t->noms == CAPACITE) return RIEN;
    strcpy(t->lemmes[t->noms],nom);
    return NOM+t->noms++;
}

static bool temps(int u) { return u >= SEC && u <= AN; }
static bool monnaie(int u) { return u >= USD && u <= UAH; }
static int cycle(const char *s)
{
    if (est(s,"щосекунди")) return SEC;
    if (est(s,"щохвилини")) return MIN;
    if (est(s,"щогодини")) return HEURE;
    if (est(s,"щодня щоденно щоранку щовечора кожноденно")) return JOUR;
    if (est(s,"щотижня щотижнево")) return SEMAINE;
    if (est(s,"щомісяця щомісячно")) return MOIS;
    if (est(s,"щорічно щороку")) return AN;
    return 0;
}

/* Ne pas assimiler un mois à quatre semaines. */
static int facteur(int petite, int grande)
{
    if (!temps(petite) || !temps(grande)) return 0;
    if (petite == grande) return 1;
    if (petite == MOIS && grande == AN) return 12;
    if (petite > grande || grande > SEMAINE) return 0;
    static const int echelle[] = {0,1,60,3600,86400,604800};
    return echelle[grande]/echelle[petite];
}

static int periode(RecitTemps *t, int i)
{
    const char *s = mot(t,i);
    int f = cycle(s);
    if (f) return f;
    if (est(s,"за на протягом /")) ++i;
    else if (!est(s,"кожного кожної кожну кожен кожний")) return 0;
    if (est(mot(t,i),"кожного кожної кожну кожен кожний")) ++i;
    int u = unite(t,mot(t,i));
    return temps(u) ? u : 0;
}

static bool lexicaliser(RecitTemps *t, const char *s, size_t n)
{
    char copie[sizeof t->lignes];
    unsigned valeurs[CAPACITE] = {0};
    size_t k = 0;
    int chiffres = 0;
    for (size_t i=0;i<n;) {
        if (k+8 >= sizeof copie) return false;
        char c = s[i++];
        if (c >= '0' && c <= '9') {
            if (chiffres == CAPACITE) return false;
            unsigned v = (unsigned)(c-'0');
            while (i<n && s[i]>='0' && s[i]<='9') {
                if (v>9999999) return false;
                v = 10*v+(unsigned)(s[i++]-'0');
            }
            if (i+1<n && (s[i]=='.' || s[i]==',') && s[i+1]>='0' && s[i+1]<='9') {
                ++i;
                while (i<n && s[i]>='0' && s[i]<='9') ++i;
                /* Seules les heures de l'horloge doivent être entières. */
                v = 100000000;
            }
            valeurs[chiffres++] = v;
            copie[k++]='1';
        } else if (c == '$' || c == '%') {
            memcpy(copie+k,c=='$' ? " usd " : " pct ",5);
            k+=5;
        } else if (c == ':' && i<n && s[i]>='0' && s[i]<='9') {
            memcpy(copie+k," hh ",4);
            k+=4;
        } else copie[k++]=strchr(".!?:;\r\n",c) ? ',' : c;
    }
    copie[k]=0;
    /* Fractionner aux espaces pour réutiliser le normaliseur de la grammaire. */
    t->q = -1;
    size_t debut_bloc=0;
    for (unsigned bloc=0;debut_bloc<k;++bloc) {
        if (bloc==sizeof t->lignes/sizeof *t->lignes) return false;
        size_t fin=debut_bloc+LONGUEUR-32;
        if (fin>=k) fin=k;
        else while (fin>debut_bloc && copie[fin]!=' ') --fin;
        if (fin==debut_bloc) return false;
        copie[fin]=0;
        Ligne *ligne=t->lignes+bloc;
        if (normaliser_calcul(copie+debut_bloc,ligne)) return false;
        debut_bloc=fin+1;
        char *suite = NULL;
        for (char *m=strtok_r(ligne->texte," ",&suite);m;m=strtok_r(NULL," ",&suite)) {
            if (t->n==MOTS || est(m,"+ * = половина половину половини половинною половинній половинну третину "
                        "вдвічі удвічі втричі менше більше подвійний іншою інша змінною швидшою повільнішою")) return false;
            if (est(m,"скільки")) {
                if (t->q>=0 && est(mot(t,t->q),"скільки")) return false;
                t->q=t->n;
            } else if (est(m,"яка який якій") && t->q<0) t->q=t->n;
            t->m[t->n++]=m;
        }
    }
    if (t->q<0) return false;
    int devise=0, parametre=0, debut=0;
    for (int i=0;i<t->n;++i) {
        const char *m=mot(t,i);
        if (est(m,"/") && !temps(unite(t,mot(t,i+1)))) return false;
        if (est(m,"-") && est(mot(t,i+1),"1")) return false;
        /* « один від одного » indique la réciprocité, sans quantité. */
        if (est(m,"один одна одне") && est(mot(t,i+1),"від") &&
            est(mot(t,i+2),"одного одної")) continue;
        unsigned valeur=0;
        int lus=(int)lire_numeral(t->m+i,(unsigned)(t->n-i),&valeur);
        if (!lus) continue;
        if (t->compte==CAPACITE) return false;
        Mesure *x=t->x+t->compte++;
        x->i=i;
        if (est(m,"1")) {
            if (parametre>=chiffres) return false;
            x->v[0]=(char)('a'+parametre);
            x->entier=valeurs[parametre++];
        } else {
            x->entier=valeur;
            snprintf(x->v,sizeof x->v,"%u",valeur);
        }
        i+=lus-1;
        if (est(mot(t,i+1),"-")) ++i;
        if (est(mot(t,x->i-1),"usd")) {
            x->u=USD;
            x->fin=i+1;
        } else {
            x->u=unite(t,mot(t,i+1));
            x->fin=i+1+(int)(x->u!=0);
        }
        if (monnaie(x->u)) {
            if (devise && devise!=x->u) return false;
            devise=x->u;
        }
        for (int j=x->fin;j<x->fin+3;++j) {
            if (est(mot(t,j),", 1 і та по або")) break;
            x->par=periode(t,j);
            if (x->par) break;
        }
        if (!x->par) {
            for (int j=x->i-1;j>=debut;--j) {
                if (est(mot(t,j),",")) break;
                if (cycle(mot(t,j)) || est(mot(t,j),"кожного кожної кожну кожен кожний")) {
                    x->par=periode(t,j);
                    if (x->par) break;
                }
            }
        }
        debut=x->fin;
    }
    if (chiffres!=parametre) return false;
    if (!t->compte) {
        /* Au singulier, « у годині » a le même sens que « в одній годині ». */
        if (t->q || t->n<4 || !est(t->m[2],"у в") ||
            !est(t->m[3],"секунді хвилині годині добі тижні місяці році")) return false;
        for (int i=4;i<t->n;++i) if (!est(t->m[i],",")) return false;
        t->compte=1;
        t->x[0]=(Mesure){.v="1",.u=unite(t,t->m[3]),.i=3,.fin=4,.entier=1};
    }
    int j=t->q+1;
    if (est(mot(t,j),"всього загалом усього")) ++j;
    t->cible=unite(t,mot(t,j));
    if (est(mot(t,j),"часу")) t->cible=0;
    if (monnaie(t->cible) && t->cible!=devise) return false;
    if (devise && dans(t,j,t->n,"заробить заробив заробляє заробила візьме витрачає витратить заплатять заплатить заплатили коштуватиме коштувала стягнула отримає зарплата грошей прибуток"))
        t->cible=devise;
    for (;j<t->n;++j) {
        int f=periode(t,j);
        if (!f) continue;
        if (t->periode && t->periode!=f) return false;
        t->periode=f;
    }
    return true;
}

/* Intervalle d'une même journée, avec pause éventuelle non rémunérée.
   Toute conversion passe par les minutes avant de calculer le tarif. */
static bool horloge(const RecitTemps *t, Ligne *f)
{
    int n=t->compte, debut=-1;
    const Mesure *x=t->x;
    for (int i=0;i<n;++i) if (est(mot(t,x[i].i+1),"hh")) {
        debut=i;
        break;
    }
    if (debut<0 || debut>2 || debut+4>n) return false;
    const Mesure *h=x+debut;
    if (!est(mot(t,h->i-1),"з із від") || !est(mot(t,h[2].i-1),"до") ||
        !est(mot(t,h[2].i+1),"hh") || h[1].i!=h[0].i+2 || h[3].i!=h[2].i+2 ||
        h[0].entier>=24 || h[1].entier>=60 || h[2].entier>=24 || h[3].entier>=60) return false;
    unsigned avant=h[0].entier*60+h[1].entier, apres=h[2].entier*60+h[3].entier;
    if (avant>apres || dans(t,0,t->n,"наступного вчора опівночі завтра")) return false;
    char minutes[120];
    snprintf(minutes,sizeof minutes,"((%s-%s)*60+%s-%s)",h[2].v,h[0].v,h[3].v,h[1].v);
    int fin=debut+4;
    if (dans(t,0,t->n,"перерва перерву перерви відпочивав відпочивала")) {
        const char *pause;
        if (fin==n && dans(t,0,t->n,"півгодини")) {
            if (apres-avant<30) return false;
            pause="30";
        } else if (fin+1==n && x[fin].u==MIN && x[fin].entier<=apres-avant) {
            pause=x[fin++].v;
        } else return false;
        size_t k=strlen(minutes);
        snprintf(minutes+k,sizeof minutes-k,"-%s",pause);
    }
    if (!debut && fin==n && (t->cible==MIN || t->cible==HEURE || est(mot(t,t->q+1),"часу"))) {
        int facteur_temps=t->cible==HEURE ? 60 : 1;
        snprintf(f->texte,sizeof f->texte,"(%s)/%d",minutes,facteur_temps);
        return true;
    }
    if (fin==n && debut==2 && !x->par && est(mot(t,x[1].i-1),"кожні за") &&
        x[0].u==t->cible && t->cible>=USD && (x[1].u==MIN || x[1].u==HEURE)) {
        snprintf(f->texte,sizeof f->texte,"(%s)*%s/%s/%d",minutes,x->v,x[1].v,x[1].u==MIN?1:60);
        return true;
    }
    if ((fin!=n && debut) || debut+n-fin!=1) return false;
    const Mesure *taux=debut ? x : x+fin;
    if (taux->u!=t->cible || t->cible<USD || (taux->par!=MIN && taux->par!=HEURE)) return false;
    snprintf(f->texte,sizeof f->texte,"(%s)*%s/%d",minutes,taux->v,taux->par==MIN?1:60);
    return true;
}

/* Le coefficient des heures supplémentaires s'applique exclusivement
   au dépassement. Une prime globale n'est pas un taux. */
static bool majoration(const RecitTemps *t, Ligne *f)
{
    const Mesure *seuil=t->x,*tarif=seuil+1,*taux=tarif+1,*total=taux+1;
    if (t->compte!=4 || total->u!=HEURE || total->i>=t->q || !monnaie(t->cible) ||
        !dans(t,0,t->q,"понаднормові понаднормово надурочні понаднормових")) return false;
    if (seuil->u==t->cible) {
        const Mesure *tmp=seuil;
        seuil=tarif;
        tarif=tmp;
    }
    if (seuil->u!=HEURE || tarif->u!=t->cible ||
        (tarif->par!=HEURE && !dans(t,0,taux->i,"годину погодинна ставка")) ||
        !dans(t,0,t->q,"ставки ставка ставку рази раза разів тарифу") ||
        dans(t,0,t->q,"додатково надбавка премія нараховуються")) return false;
    bool pourcent=est(mot(t,taux->i+1),"pct відсотків відсотки");
    if (!pourcent && !est(mot(t,taux->i+1),"від рази раза разів")) return false;
    if (pourcent && !est(mot(t,taux->i+2),"від звичайної ставки тарифу")) return false;
    snprintf(f->texte,sizeof f->texte,"%s*(min(%s,%s)+max(0,%s-%s)*%s%s)",
        tarif->v,total->v,seuil->v,total->v,seuil->v,taux->v,pourcent?"/100":"");
    return true;
}

/* Deux trajets. La moyenne est pondérée par les durées, même si les
   vitesses sont indiquées explicitement. */
static bool parcours(RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1;
    int n=t->compte, q=t->q;
    bool duree=temps(t->cible) || est(mot(t,q+1),"часу");
    bool aller_retour=dans(t,0,t->n,"туди") && dans(t,0,t->n,"назад");
    /* Les deux véhicules sont déjà représentés par leurs vitesses. */
    if (n==4 && a->entier==2 && a->u>=NOM && !a->par && b->u>=NOM &&
        b->u==c->u && b->par==c->par && c->par==d->u && temps(d->u) &&
        dans(t,0,q,"обганяє наздоганяє")) {
        a=b;
        b=c;
        c=d;
        n=3;
    }
    /* Une durée peut précéder la vitesse du même tronçon. */
    if (n==4 && temps(a->u) && b->par==a->u && !a->par && b->u>=NOM) {
        const Mesure *tmp=a;
        a=b;
        b=tmp;
        if (c->u==b->u && d->par==c->u) {
            tmp=c;
            c=d;
            d=tmp;
        }
    }
    if (n==3 && temps(a->u) && a->u==b->u && !a->par && !b->par && c->par==a->u &&
        c->u>=NOM && dans(t,a->fin,b->i,"розвертається розвернувся розвернулася") &&
        dans(t,q,t->n,"відстані відстань")) {
        snprintf(f->texte,sizeof f->texte,"abs(%s-%s)*%s",b->v,a->v,c->v);
        return true;
    }
    if (n==5 && a->u>=NOM && !a->par && a->u==b->u && a->u==c->u &&
        a->u==d->u && a->u==t->x[4].u && !c->par && !d->par && b->par &&
        b->par==t->x[4].par && duree && (!t->cible || t->cible==b->par) &&
        dans(t,b->fin,c->i,"додало додав додатково") && dans(t,c->fin,d->i,"додому назад")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)/%s+%s/%s",a->v,c->v,b->v,d->v,t->x[4].v);
        return true;
    }
    if (a->u<NOM && !monnaie(a->u)) return false;
    if (n==3 && a->u==b->u && a->par==b->par && a->par && c->u==a->par &&
        !c->par && dans(t,q,t->n,"відстані відстань") && dans(t,0,q,"обганяє наздоганяє")) {
        snprintf(f->texte,sizeof f->texte,"abs(%s-%s)*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && !a->par && !b->par && a->u>=NOM && a->u==b->u && b->u==c->u &&
        c->par && c->par==t->cible && dans(t,0,q,"прямокутника прямокутного") &&
        dans(t,0,q,"краю периметру навколо")) {
        snprintf(f->texte,sizeof f->texte,"2*(%s+%s)/%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && a->par==HEURE && d->par==HEURE && a->u==d->u && c->u==HEURE &&
        (!t->cible || t->cible==HEURE) && duree && b->entier<c->entier && c->entier<=23 &&
        est(mot(t,b->i-1),"з із від") && est(mot(t,c->i-1),"до") &&
        dans(t,q,t->n,"повернутися повернутись")) {
        snprintf(f->texte,sizeof f->texte,"(%s-%s)*%s/%s",c->v,b->v,a->v,d->v);
        return true;
    }
    if (n==2 && !a->par && aller_retour && b->u==FOIS && t->cible==a->u) {
        snprintf(f->texte,sizeof f->texte,"2*%s*%s",a->v,b->v);
        return true;
    }
    if (n==3 && !a->par && b->u==a->u && temps(b->par) && duree &&
        (!t->cible || t->cible==b->par)) {
        if (aller_retour && c->u==b->par && !c->par) {
            snprintf(f->texte,sizeof f->texte,"2*%s/%s+%s",a->v,b->v,c->v);
            return true;
        }
        if (c->u==a->u && c->par==b->par && dans(t,0,b->i,"попереду") &&
            dans(t,q,t->n,"наздогнати наздожене") && b->entier<c->entier && c->entier<100000000) {
            snprintf(f->texte,sizeof f->texte,"%s/(%s-%s)",a->v,c->v,b->v);
            return true;
        }
    }
    if (n==4 && !a->par && !c->par && a->u==b->u && a->u==c->u && c->u==d->u &&
        b->par && d->par==b->par && dans(t,q,t->n,"порівнянні порівняно різниця") &&
        (t->cible==b->par || est(mot(t,q+1),"часу"))) {
        snprintf(f->texte,sizeof f->texte,"abs(%s/%s-%s/%s)",a->v,b->v,c->v,d->v);
        return true;
    }
    if (n!=4 || c->u!=a->u || !temps(b->u) || d->u!=b->u || b->par || d->par) return false;
    if (dans(t,q,t->n,"середня середню") && dans(t,q,t->n,"швидкість")) {
        if (monnaie(a->u) || (t->periode && t->periode!=b->u)) return false;
        if (a->par==b->u && c->par==d->u) {
            snprintf(f->texte,sizeof f->texte,"(%s*%s+%s*%s)/(%s+%s)",
                     a->v,b->v,c->v,d->v,b->v,d->v);
        } else if (!a->par && !c->par && est(mot(t,b->i-1),"за") && est(mot(t,d->i-1),"за")) {
            snprintf(f->texte,sizeof f->texte,"(%s+%s)/(%s+%s)",a->v,c->v,b->v,d->v);
        } else return false;
        return true;
    }
    if (a->par!=b->u || c->par!=b->u) return false;
    if (b->i<q && d->i>q && t->cible==a->u && dans(t,b->i,c->i,"після потім далі знижується підвищується")) {
        snprintf(f->texte,sizeof f->texte,"min(%s,%s)*%s+max(0,%s-%s)*%s",
                 b->v,d->v,a->v,d->v,b->v,c->v);
        return true;
    }
    if (d->i>=q || t->cible==a->u) return false;
    if (dans(t,q,t->n,"далі") && unite(t,mot(t,t->n-2))==a->u) {
        snprintf(f->texte,sizeof f->texte,"abs(%s*%s-%s*%s)",a->v,b->v,c->v,d->v);
        return true;
    }
    return false;
}

/* Les durées exprimées dans des unités distinctes sont additionnées
   dans la plus petite unité demandée. */
static bool somme_temps(const RecitTemps *t, Ligne *f)
{
    int n=t->compte, cible=t->cible;
    const Mesure *x=t->x;
    if (n<2 || t->periode || x[n-1].i>=t->q ||
        dans(t,0,t->n,"одночасно паралельно швидше повільніше")) return false;
    if (est(mot(t,t->q+1),"часу")) cible=x[0].u;
    if (!temps(cible) || cible>HEURE) return false;
    bool solde=dans(t,t->q,t->n,"залишилось залишилося залишиться лишиться");
    bool repos=dans(t,t->q,t->n,"відпочити відпочивати");
    if (solde || repos) {
        int base=repos?n-1:0;
        int rapport=facteur(cible,x[base].u);
        if (!rapport || x[base].par) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%d",x[base].v,rapport);
        for (int j=0;j<n;++j) if (j!=base) {
            if (x[j].u!=cible || x[j].par) return false;
            strcat(f->texte,"-");
            strcat(f->texte,x[j].v);
        }
        return true;
    }
    if (!dans(t,t->q,t->n,"разом усього всього загалом знадобиться знадобилося витратив витратила")) return false;
    int i=0;
    if (n>=3 && x[0].u>=NOM && x[0].entier==(unsigned)(n-1)/2 && x[0].i<t->q &&
        dans(t,x[0].fin,x[1].i,"перший перша перше")) i=1;
    int unite_commune=cible;
    for (int j=i;j<n;++j) {
        if (!temps(x[j].u) || x[j].u>HEURE) return false;
        if (x[j].u<unite_commune) unite_commune=x[j].u;
    }
    char somme[240]="";
    for (;i<n;++i) {
        int facteur_temps=facteur(unite_commune,x[i].u);
        if (!facteur_temps || x[i].par || x[i].i>=t->q) return false;
        size_t k=strlen(somme);
        snprintf(somme+k,sizeof somme-k,"%s%s*%d",k?"+":"",x[i].v,facteur_temps);
    }
    snprintf(f->texte,sizeof f->texte,"(%s)/%d",somme,facteur(unite_commune,cible));
    return true;
}

static int jours(const RecitTemps *t)
{
    if (dans(t,t->q,t->n,"січні березні травні липні серпні жовтні грудні")) return 31;
    if (dans(t,t->q,t->n,"квітні червні вересні листопаді")) return 30;
    return 0;
}

/* Une semaine se décompose en cinq jours de semaine et deux jours de
   week-end. Un jour nommé ne doit être compté qu'une fois. */
static bool semaine(const RecitTemps *t, Ligne *f)
{
    int q=t->q, n=t->compte;
    const Mesure *a=t->x,*b=a+1;
    if (n!=2 || a->u<NOM || a->u!=b->u || a->u!=t->cible || b->i>=q ||
        (t->periode!=SEMAINE && !dans(t,q,t->n,"тижня"))) return false;
    if ((a->par==JOUR && dans(t,a->fin,b->i,"крім окрім") &&
         dans(t,a->fin,b->i,"вихідних")) ||
        (dans(t,0,q,"буднього будні будніх") &&
         (dans(t,0,q,"вихідних вихідні") ||
          (dans(t,0,q,"суботу") && dans(t,0,q,"неділю"))))) {
        snprintf(f->texte,sizeof f->texte,"5*%s+2*%s",a->v,b->v);
        return true;
    }
    if (a->par || b->par) return false;
    static const char *const noms[] = {"понеділок","вівторок","середу","четвер","п'ятницю","суботу","неділю"};
    int comptes[2]={0};
    unsigned vus=0;
    int bloc=0;
    for (int i=0;i<q;++i) {
        if (est(mot(t,i),",") && i>a->i && i<b->i && est(mot(t,i+1),"у в а")) bloc=1;
        if (i==b->i) bloc=1;
        for (int j=0;j<7;++j) if (!strcmp(mot(t,i),noms[j])) {
            if (vus&(1u<<j)) return false;
            vus|=1u<<j;
            ++comptes[bloc];
        }
    }
    if (!comptes[0] || !comptes[1]) return false;
    snprintf(f->texte,sizeof f->texte,"%d*%s+%d*%s",comptes[0],a->v,comptes[1],b->v);
    return true;
}

/* Un taux constant permet de chercher aussi bien la durée que la production.
   Les quantités du même type doivent désigner le même nom. */
static bool proportion(const RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1;
    int n=t->compte, q=t->q, cible=t->cible;
    bool combien=est(mot(t,q+1),"часу");
    if (n==2 && a->u>=NOM && a->par && b->u==a->u && !b->par && b->i>q && combien) {
        snprintf(f->texte,sizeof f->texte,"%s/%s",b->v,a->v);
        return true;
    }
    if (n==3 && monnaie(a->u) && b->u==a->u && c->u==a->u && c->par==cible &&
        cible && !a->par && !b->par && dans(t,0,q,"придбати купити купує") &&
        dans(t,q,t->n,"працювати відпрацювати") && !dans(t,0,q,"заощадила заощадив має")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)/%s",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && temps(a->u) && !a->par && !b->par && !c->par &&
        b->u>=NOM && b->u==c->u && (combien || cible==a->u) &&
        dans(t,a->fin,b->i,"щоб за для") && c->i<q && !dans(t,b->fin,c->i,"ще додатково")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s/%s",a->v,c->v,b->v);
        return true;
    }
    if (n!=3 || !temps(b->u) || a->u<FOIS) return false;
    if (a->par==b->u && temps(b->par) && c->u==a->u) {
        if (cible==b->par && !c->par && dans(t,q,t->n,"знадобиться потрібно треба")) {
            snprintf(f->texte,sizeof f->texte,"ceil(%s/(%s*%s))",c->v,a->v,b->v);
            return true;
        }
        if (cible==c->par && cible && t->periode==b->par) {
            snprintf(f->texte,sizeof f->texte,"%s*%s/%s",a->v,b->v,c->v);
            return true;
        }
    }
    if (a->par || b->par || c->par || !est(mot(t,b->i-1),"за кожні протягом")) return false;
    if (c->u==a->u && c->i>q && (combien || cible==b->u) &&
        !dans(t,q,t->n,"решту залишилося залишилось")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s/%s",b->v,c->v,a->v);
        return true;
    }
    if (c->u==b->u && c->i>q && cible==a->u &&
        !dans(t,q,t->n,"решту залишилося залишилось")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s/%s",a->v,c->v,b->v);
        return true;
    }
    return false;
}

/* Deux ou plusieurs opérations sur la même quantité. Pour des opérations
   successives, les durées s'additionnent. Pour des productions parallèles,
   les débits s'additionnent. */
static bool series(const RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1,*e=d+1;
    int n=t->compte, q=t->q;
    if (a->u<NOM) return false;
    if (n==3 && a->par && a->par==b->par && a->par==c->u && !c->par &&
        a->u==b->u && dans(t,0,b->i,"втратить втрачає") &&
        dans(t,a->fin,b->i,"набере набирає") && dans(t,q,t->n,"різниця різницю")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && a->u==b->u && b->u==d->u && temps(a->par) && !b->par &&
        c->u==a->par && !c->par && d->i>q && est(mot(t,c->i-1),"за") &&
        (est(mot(t,q+1),"часу") || t->cible==c->u) && dans(t,q,d->i,"та і й")) {
        snprintf(f->texte,sizeof f->texte,"%s/%s+%s*%s/%s",d->v,a->v,d->v,c->v,b->v);
        return true;
    }
    if (n==5 && a->u==c->u && a->u==t->cible && b->u==d->u && e->u==b->u &&
        temps(b->u) && !a->par && !b->par && !c->par && !d->par && !e->par &&
        est(mot(t,b->i-1),"за") && est(mot(t,d->i-1),"за") &&
        e->i>q && dans(t,q,t->n,"усього всього разом загалом")) {
        snprintf(f->texte,sizeof f->texte,"%s*(%s/%s+%s/%s)",e->v,a->v,b->v,c->v,d->v);
        return true;
    }
    if (n==3 && a->par && a->par==b->par && a->par==c->u && !c->par && b->u==a->u &&
        t->cible==a->u && dans(t,0,b->i,"забирає відбирає витрачає споживає") &&
        dans(t,q,t->n,"залишиться залишилося")) {
        snprintf(f->texte,sizeof f->texte,"(%s-%s)*%s",a->v,b->v,c->v);
        return true;
    }
    return false;
}

/* Plusieurs activités de même nature partagent une durée ou un tarif. */
static bool repetition(const RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1;
    int n=t->compte, q=t->q;
    if (n<2 || !temps(a->par)) return false;
    if (n==3 && a->par==b->u && b->u==JOUR && a->u==t->cible && c->i>q &&
        c->u==SEMAINE && b->par==SEMAINE && !c->par) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==2 && monnaie(a->u) && a->par==JOUR && b->u==a->u && !b->par &&
        dans(t,a->fin,b->i,"витратив витратила") && dans(t,a->fin,b->i,"цілий повний весь") &&
        dans(t,a->fin,b->i,"тиждень") && dans(t,q,t->n,"залишилося залишилось залишиться")) {
        snprintf(f->texte,sizeof f->texte,"%s*7-%s",a->v,b->v);
        return true;
    }
    if (n==3 && a->u>=NOM && a->u==b->u && a->par==JOUR && b->par==JOUR && t->periode==JOUR &&
        c->u>=NOM && c->u==t->cible && dans(t,b->fin,c->i,"кожне кожен кожна") &&
        dans(t,b->fin,c->i,"містить вміщує")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)*%s",a->v,b->v,c->v);
        return true;
    }
    if (!a->u || a->u!=t->cible) return false;
    if (n==4 && monnaie(a->u) && b->u==a->par && !b->par && c->u==a->par &&
        !c->par && d->i>q && d->entier==2 && temps(d->u) &&
        dans(t,b->fin,c->i,"перший першу") && dans(t,c->fin,q,"другий другу")) {
        snprintf(f->texte,sizeof f->texte,"%s*(%s+%s)",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && b->u>=NOM && c->u==a->par && !b->par && !c->par &&
        est(mot(t,c->i-1),"по") && c->i<q) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && a->par==b->u && (!c->u || c->u==a->u) && !b->par && !c->par &&
        b->i<q && c->i>q && dans(t,c->fin,t->n,"з") &&
        dans(t,c->fin,t->n,"них") && dans(t,c->fin,t->n,"не")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s-%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && a->u==b->u && b->par==a->par && c->u==a->par && d->u==a->par &&
        !c->par && !d->par && d->i<q &&
        dans(t,q,t->n,"разом всього загалом цілому усього")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s+%s*%s",a->v,c->v,b->v,d->v);
        return true;
    }
    if (n==3 && monnaie(a->u) && a->par==JOUR && b->u==a->u && !b->par &&
        c->u==SEMAINE && !c->par && dans(t,a->fin,b->i,"витратив витратила") &&
        dans(t,q,t->n,"залишилося залишилось залишиться")) {
        snprintf(f->texte,sizeof f->texte,"%s*7*%s-%s",a->v,c->v,b->v);
        return true;
    }
    bool duree=temps(t->x[n-1].u) && !t->x[n-1].par;
    int periode_cible=duree ? t->x[n-1].u : t->periode;
    int rapport=facteur(a->par,periode_cible);
    int nb=n-(int)duree;
    if (!rapport || nb<2 || (duree && t->periode)) return false;
    /* Deux cadences sur des jours disjoints ne sont pas cumulables. */
    if (dans(t,0,q,"буднього будні будніх робочих") && dans(t,0,q,"вихідних вихідні")) return false;
    char somme[160]="";
    for (int i=0;i<nb;++i) {
        const Mesure *x=t->x+i;
        if (x->u!=a->u || x->par!=a->par || x->i>=q) return false;
        if (i) strcat(somme,"+");
        strcat(somme,x->v);
    }
    if (!dans(t,q,t->n,"разом загалом всього усього родина сім'я родині сім'ї вони")) return false;
    snprintf(f->texte,sizeof f->texte,"(%s)*%d*%s",somme,rapport,duree ? t->x[n-1].v : "1");
    return true;
}

static bool calendrier(const RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1;
    int n=t->compte, q=t->q, cible=t->cible;
    if ((n==2 || (n==3 && c->i>q && c->u==JOUR && !c->par)) &&
        (a->u>=NOM || (!a->u && !a->par)) && b->par==JOUR && b->i<q && b->u &&
        dans(t,a->fin,b->i,"кожен кожна кожній кожному кожної кожного") &&
        (b->u==cible || (est(mot(t,q+1),"загальна") && est(mot(t,q+2),"кількість")))) {
        if (n==3 && !t->periode && !jours(t)) {
            snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
            return true;
        }
        if (n!=2) return false;
        int duree=jours(t);
        if (!duree) duree=facteur(JOUR,t->periode);
        if (!duree) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%s*%d",a->v,b->v,duree);
        return true;
    }
    if (n==2 && a->u>=NOM && a->par==JOUR && b->u==JOUR && !b->par && cible==a->u &&
        b->i>q && dans(t,0,a->i,"по") && dans(t,q,t->n,"вони") &&
        dans(t,0,a->i,"та і й") && !dans(t,0,a->i,"діти друзі учні люди")) {
        snprintf(f->texte,sizeof f->texte,"2*%s*%s",a->v,b->v);
        return true;
    }
    if (n==3 && temps(a->u) && temps(b->u) && c->par==b->u && c->u==t->periode &&
        est(mot(t,q+1),"часу") && !a->par && !b->par &&
        dans(t,a->fin,b->i,"через протягом") && c->i<q) {
        snprintf(f->texte,sizeof f->texte,"%s/(%s*%s)",a->v,b->v,c->v);
        return true;
    }
    if (n==3 && a->u==JOUR && b->u==SEMAINE && monnaie(c->u) && c->par==JOUR &&
        cible==c->u && dans(t,0,a->i,"тиждень") && dans(t,0,a->i,"має містить")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && monnaie(a->u) && a->u==cible && b->u==a->u && c->u==a->u &&
        a->par==SEMAINE && b->par==MOIS && c->par==MOIS && d->u==SEMAINE &&
        t->periode==AN && dans(t,q,d->i,"місяці") && d->i>q) {
        snprintf(f->texte,sizeof f->texte,"(%s*%s+%s+%s)*12",a->v,d->v,b->v,c->v);
        return true;
    }
    return false;
}

/* Une durée seule, une longueur et une cadence ont des dimensions
   différentes. Le rapport d'unités multiplie une durée et divise un débit. */
static bool conversion(const RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1;
    int cible=t->cible;
    if (t->compte==1 && temps(cible) && temps(a->u) && !a->par && a->i>t->q &&
        dans(t,t->q,a->i,"у в становить містить це має")) {
        int mult=facteur(cible,a->u), div=facteur(a->u,cible);
        if (!mult && !div) return false;
        snprintf(f->texte,sizeof f->texte,"%s%c%d",a->v,mult?'*':'/',mult?mult:div);
        return true;
    }
    if (t->compte!=2 || dans(t,0,t->n,"решту ще іншим одночасно")) return false;
    if (!a->par) {
        const Mesure *tmp=a;
        a=b;
        b=tmp;
    }
    if (!a->par || b->par || a->u<NOM) return false;
    if (a->u==cible && temps(b->u) && a->par!=b->u) {
        int mult=facteur(a->par,b->u), div=facteur(b->u,a->par);
        if (!mult && !div) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%s%c%d",a->v,b->v,mult?'*':'/',mult?mult:div);
        return true;
    }
    if (a->u==b->u && temps(cible)) {
        int mult=facteur(cible,a->par), div=facteur(a->par,cible);
        if (!mult && !div) return false;
        snprintf(f->texte,sizeof f->texte,"%s/%s%c%d",b->v,a->v,mult?'*':'/',mult?mult:div);
        return true;
    }
    return false;
}

/* Deux activités, chacune avec sa durée. Les noms doivent réapparaître
   dans le même ordre lorsque les nombres d'activités sont indiqués. */
static bool activites(RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1;
    int n=t->compte, q=t->q, cible=t->cible;
    const Mesure *e=d+1;
    /* Une opération inachevée à la fin de la journée ne compte pas. */
    if (n==4 && a->u==HEURE && a->par==JOUR && b->u==MIN && b->entier && !b->par &&
        c->u==cible && cible>=NOM && c->entier==1 && c->i<q && d->i>q &&
        d->u==JOUR && dans(t,b->fin,c->i,"щоб для на") && !dans(t,0,q,"перерву перерви")) {
        snprintf(f->texte,sizeof f->texte,"floor(60*%s/%s)*%s",a->v,b->v,d->v);
        return true;
    }
    /* Réserver la pause avant de compter les créneaux complets. */
    if (n==5 && cible>=NOM && a->u==HEURE && !a->par && b->u==MIN && c->u==MIN &&
        d->u==MIN && e->u==MIN && e->i<q && dans(t,a->fin,b->i,"кожній кожному кожен") &&
        dans(t,e->fin,q,"перерву перерва") && 60ULL*a->entier>=e->entier &&
        (b->entier || c->entier || d->entier)) {
        snprintf(f->texte,sizeof f->texte,"floor((60*%s-%s)/(%s+%s+%s))",a->v,e->v,b->v,c->v,d->v);
        return true;
    }
    /* Déduire les consommations d'un forfait à durée explicitement donnée. */
    if (n==4 && cible==MIN && a->u==MIN && a->par==MOIS && b->u==MIN && b->par==JOUR &&
        est(mot(t,c->i+1),"додаткових додаткові") && est(mot(t,c->i+2),"хвилини хвилин") &&
        !c->par && d->u==JOUR && d->i>q && dans(t,q,d->i,"залишилося залишилось залишиться") &&
        dans(t,q,d->i,"місяці") && d->entier>=28 && d->entier<=31) {
        snprintf(f->texte,sizeof f->texte,"%s-%s*%s-%s",a->v,b->v,d->v,c->v);
        return true;
    }
    /* Une épargne régulière est versée à chaque période complète. */
    if (n==3 && monnaie(a->u) && c->u==a->u && b->u==SEMAINE && b->i<q && c->i>q &&
        a->entier && dans(t,0,a->i,"заощаджує відкладає") &&
        dans(t,a->fin,b->i,"тижня щотижня") && est(mot(t,q+1),"ще") &&
        est(mot(t,q+2),"тижнів") && dans(t,q,c->i,"накопичити зібрати")) {
        snprintf(f->texte,sizeof f->texte,"max(0,ceil(%s/%s-%s))",c->v,a->v,b->v);
        return true;
    }
    if (est(mot(t,q+1),"часу")) cible=temps(a->u)?a->u:b->u;
    if (n==3 && temps(cible) && a->u>=NOM && b->u==cible && c->u==cible && c->i<q &&
        dans(t,a->fin,b->i,"кожна кожен кожне") &&
        dans(t,b->fin,c->i,"продовжили додали додалися продовжено")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s+%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && a->u==FOIS && a->par==c->u && temps(a->par) &&
        temps(b->u) && b->u==d->u && !b->par && !c->par && !d->par &&
        est(mot(t,b->i-1),"по") && dans(t,b->fin,c->i,"разу щоразу") &&
        est(mot(t,d->i-1),"кожні") && dans(t,c->fin,d->i,"новий нову нове")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s/%s",a->v,b->v,c->v,d->v);
        return true;
    }
    if (n!=4 || !temps(a->u) || a->par || b->par || d->par) return false;
    int rapport=facteur(a->u,cible);
    if (!rapport) return false;
    if (a->u==b->u && c->u>=NOM && d->u>=NOM && !c->par) {
        bool premier=false, second=false;
        for (int i=a->fin;i<b->i;++i) if (unite(t,mot(t,i))==c->u) premier=true;
        for (int i=b->fin;i<c->i;++i) if (unite(t,mot(t,i))==d->u) second=true;
        if (!premier || !second || c->u==d->u) return false;
        snprintf(f->texte,sizeof f->texte,"(%s*%s+%s*%s)/%d",a->v,c->v,b->v,d->v,rapport);
        return true;
    }
    if (b->u>=NOM && a->u==c->u && c->par==d->u && d->i<q &&
        est(mot(t,c->i-1),"по") && dans(t,q,t->n,"складають всього разом загалом")) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s*%s)*%s/%d",a->v,b->v,c->v,d->v,rapport);
        return true;
    }
    return false;
}

/* Partager la période de travail entre les activités. Le tarif s'applique
   à la durée correspondante, avant de calculer le total de la période. */
static bool remuneration(RecitTemps *t, Ligne *f)
{
    const Mesure *a=t->x,*b=a+1,*c=b+1,*d=c+1,*e=d+1;
    int n=t->compte, cible=t->cible, q=t->q;
    /* Une rémunération à la pièce exclut les jours de fermeture nommés. */
    if (n==3 && a->u>=NOM && a->par==JOUR && monnaie(cible) && b->u==cible &&
        c->u==SEMAINE && b->i<q && c->i>q && est(mot(t,b->fin),"за") &&
        unite(t,mot(t,b->fin+1))==a->u && dans(t,a->fin,b->i,"крім окрім")) {
        static const char *const jours[]={
            "понеділка","вівторка","середи","четверга","п'ятниці","суботи","неділі"
        };
        int ouverts=7;
        for (int j=0;j<7;++j) if (dans(t,a->fin,b->i,jours[j])) --ouverts;
        if (ouverts==7 || dans(t,a->fin,b->i,"свят вихідних")) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%s*%d*%s",a->v,b->v,ouverts,c->v);
        return true;
    }
    if (n==3 && temps(a->u) && temps(b->u) && b->u==c->par &&
        monnaie(cible) && c->u==cible && b->par==a->u && c->i<q &&
        dans(t,a->fin,b->i,"двічі тричі") && est(mot(t,b->i-1),"по")) {
        int repetitions=dans(t,a->fin,b->i,"двічі") ? 2 : 3;
        snprintf(f->texte,sizeof f->texte,"%s*%d*%s*%s",a->v,repetitions,b->v,c->v);
        return true;
    }
    if (n==4 && a->u==cible && b->u==cible && b->par==HEURE && c->u==HEURE &&
        d->u==cible && monnaie(cible) && dans(t,b->fin,c->i,"частину розпочату неповну") &&
        dans(t,a->fin,b->i,"плюс додатково") && dans(t,b->fin,t->q,"плюс додатково")) {
        snprintf(f->texte,sizeof f->texte,"%s+%s*ceil(%s)+%s",a->v,b->v,c->v,d->v);
        return true;
    }
    if (n==4 && a->u>=NOM && b->u==MIN && c->u==cible && d->u==cible &&
        monnaie(cible) && c->par==HEURE && d->par==HEURE && dans(t,q,t->n,"прибуток") &&
        dans(t,a->fin,b->i,"кожного кожну кожен") && dans(t,b->fin,c->i,"стягують стягує платить")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*(%s-%s)/60",a->v,b->v,d->v,c->v);
        return true;
    }
    if (n==5 && a->u==HEURE && a->par==JOUR && b->u==JOUR && b->par==SEMAINE &&
        c->u==cible && d->u==cible && monnaie(cible) && e->u==SEMAINE &&
        dans(t,b->fin,c->i,"погодинна годину") && dans(t,c->fin,d->i,"додаткові бонус премію") &&
        !d->par && e->i<q && !dans(t,d->fin,q,"щодня щотижня")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s*%s+%s",a->v,b->v,c->v,e->v,d->v);
        return true;
    }
    if (n==3 && a->u>=NOM && a->par==JOUR && monnaie(cible) && b->u==cible &&
        c->u==JOUR && c->i>q && dans(t,a->fin,b->i,"кожна кожен кожне") &&
        dans(t,a->fin,b->i,"коштує приносить")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s",a->v,b->v,c->v);
        return true;
    }
    if (n==4 && temps(a->u) && a->par==b->u && b->par==t->periode &&
        monnaie(cible) && c->u==cible && d->u==cible && c->par==a->u && d->par==a->u) {
        bool hausse=dans(t,c->fin,d->i,"підвищили збільшили підняли");
        bool baisse=dans(t,c->fin,d->i,"знизили зменшили");
        if (hausse==baisse || !est(mot(t,d->i-1),"на")) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%s*(%s%c%s)",a->v,b->v,c->v,hausse?'+':'-',d->v);
        return true;
    }
    if (n==4 && a->u==FOIS && a->par==MOIS && temps(b->u) && c->par==b->u &&
        monnaie(cible) && c->u==cible && d->u==cible && !d->par &&
        dans(t,b->fin,c->i,"разу щоразу") && dans(t,c->fin,d->i,"щомісячний щомісячна") &&
        dans(t,q,t->n,"прибуток")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s*%s-%s",a->v,b->v,c->v,d->v);
        return true;
    }
    if (n==5 && monnaie(cible) && a->u==cible && b->u==cible && a->par==HEURE &&
        (!b->par || b->par==HEURE) && c->par==AN && c->u==SEMAINE &&
        d->u==HEURE && e->u==HEURE && d->par==SEMAINE && e->par==SEMAINE &&
        dans(t,q,t->n,"річна річний рік")) {
        snprintf(f->texte,sizeof f->texte,"(%s*%s+%s*%s)*%s",a->v,d->v,b->v,e->v,c->v);
        return true;
    }
    return false;
}

int durees(const char *texte, size_t taille, Ligne *formule)
{
    RecitTemps t={0};
    if (!texte || !formule || !taille || taille>=sizeof t.lignes || memchr(texte,0,taille) ||
        !lexicaliser(&t,texte,taille)) return 2;
    if (dans(&t,0,t.n,"двічі тричі")) return remuneration(&t,formule) ? 0 : 2;
    if (dans(&t,0,t.n,"pct відсотків відсотки понаднормові понаднормово надурочні понаднормових"))
        return majoration(&t,formule) ? 0 : 2;
    if (dans(&t,0,t.n,"hh")) return horloge(&t,formule) ? 0 : 2;
    Ligne f={0};
    if (parcours(&t,&f) || somme_temps(&t,&f) ||
        semaine(&t,&f) || proportion(&t,&f) || series(&t,&f) ||
        repetition(&t,&f) || calendrier(&t,&f) ||
        activites(&t,&f) || remuneration(&t,&f) || conversion(&t,&f)) {
        *formule=f;
        return 0;
    }
    return 2;
}

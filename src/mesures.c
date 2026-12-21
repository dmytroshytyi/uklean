/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Une unité porte une échelle dans son système et un degré
   (longueur, surface ou volume). Les prix sont traités à part. */
enum { FAITS = 6, PRIX = -1 };
typedef struct {
    int position, unite, degre;
    unsigned valeur;
    char terme[12];
} Mesure;

typedef struct {
    char texte[LIGNE];
    const char *m[MOTS];
    int n, nb, q;
    Mesure f[FAITS];
    unsigned chiffres[FAITS];
} Enonce;

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    if (!n) return false;
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (k && (liste[k-1] == '*' ? n >= k-1 && !memcmp(s,liste,k-1)
                                   : n == k && !memcmp(s,liste,k))) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static const char *mot(const Enonce *e, int i)
{
    return i >= 0 && i < e->n ? e->m[i] : "";
}

static bool contient(const Enonce *e, int debut, int fin, const char *liste)
{
    for (int i = debut; i < fin; ++i)
        if (est(mot(e,i),liste)) return true;
    return false;
}

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

static bool separer(Enonce *e, const char *s, size_t taille)
{
    size_t k = 0;
    int slot = 0;
    bool mot_en_cours = false;
    mbstate_t entree = {0}, sortie = {0};
    for (size_t i = 0; i < taille;) {
        if (k+8 >= sizeof e->texte || e->n == MOTS) return false;
        if (chiffre(s[i])) {
            if (mot_en_cours) return false;
            e->m[e->n++] = e->texte + k;
            e->texte[k++] = '1';
            e->texte[k++] = 0;
            unsigned v = 0;
            while (i < taille && chiffre(s[i])) {
                if (v >= 100000) return false;
                v = 10*v+(unsigned)(s[i++]-'0');
            }
            if (i+1 < taille && (s[i] == ',' || s[i] == '.') && chiffre(s[i+1])) {
                ++i;
                while (i < taille && chiffre(s[i])) {
                    if (v >= 100000) return false;
                    v = 10*v+(unsigned)(s[i++]-'0');
                }
                if (!v) return false;
                v = 0; /* Les comparaisons locales exigent des entiers. */
            } else if (!v) return false;
            if (slot == FAITS) return false;
            e->chiffres[slot++] = v;
            continue;
        }
        wchar_t c;
        size_t lu = mbrtowc(&c,s+i,taille-i,&entree);
        if (!lu || lu > taille-i) return false;
        i += lu;
        if (c == L'×') c = 'x';
        if (c == 0x2019 || c == 0x02bc) c = '\'';
        if (iswalpha(c) || c == '\'') {
            if (!mot_en_cours) e->m[e->n++] = e->texte+k;
            char a[MB_LEN_MAX];
            size_t n = wcrtomb(a,(wchar_t)towlower(c),&sortie);
            if (n > 4) return false;
            memcpy(e->texte+k,a,n);
            k += n;
            mot_en_cours = true;
        } else {
            if (mot_en_cours) e->texte[k++] = 0;
            mot_en_cours = false;
            if (wcschr(L".!?;",c)) e->m[e->n++] = ".";
            else if (c == ':' || c == ',') e->m[e->n++] = c == ':' ? ":" : ",";
            else if (wcschr(L"-–—",c)) {
                if (i < taille && chiffre(s[i])) return false;
            } else if (!iswspace(c) && !wcschr(L"«»\"()",c)) return false;
        }
    }
    e->texte[k] = 0;
    return true;
}

/* Le signe distingue les systèmes. On ne combine pas des pieds et des mètres. */
static int unite(const char *s)
{
    if (est(s,"мм міліметр*")) return 1;
    if (est(s,"см сантиметр*")) return 10;
    if (est(s,"дм дециметр*")) return 100;
    if (est(s,"м метр метри метра метрів метрах метру метрами")) return 1000;
    if (est(s,"км кілометр*")) return 1000000;
    if (est(s,"дюйм*")) return -1;
    if (est(s,"фут фути фута футів футах футу")) return -12;
    if (est(s,"ярд*")) return -36;
    return 0;
}

static int degre(const char *s)
{
    if (est(s,"квадратн* кв")) return 2;
    if (est(s,"кубічн* куб")) return 3;
    return 1;
}

static bool lire_mesures(Enonce *e, const char *texte, size_t taille)
{
    if (!separer(e,texte,taille)) return false;
    int slot = 0;
    e->q = -1;
    for (int i = 0; i < e->n; ++i) {
        const char *s = mot(e,i);
        if (est(s,"скільки яко* який яка яку знайд* обчисл* визнач*")) e->q = i;
        if (est(s,"або приблизно третин* половин* відсотків круг* трикут* циліндр*")) return false;
        unsigned val;
        unsigned lus = lire_numeral(e->m+i,(unsigned)(e->n-i),&val);
        if (!lus || (!chiffre(*s) && !unite(mot(e,i+(int)lus)))) continue;
        if (e->nb == FAITS || !val) return false;
        Mesure *f = &e->f[e->nb++];
        i += (int)lus-1;
        if (chiffre(*s)) {
            f->terme[0] = (char)('a'+slot);
            f->valeur = e->chiffres[slot++];
        } else {
            f->valeur = val;
            snprintf(f->terme,sizeof f->terme,"%u",val);
        }
        f->position = i;
        f->degre = degre(mot(e,i+1));
        f->unite = unite(mot(e,i+1+(f->degre > 1)));
        if (!f->unite && est(mot(e,i+1),"долар* гривн* гривень грн євро")) f->degre = PRIX;
        else if (!f->unite) f->degre = 0;
    }
    if (e->q < 0 || !e->nb) return false;
    /* « 3 на 5 м » partage la même unité pour les deux dimensions. */
    for (int i = e->nb-2; i >= 0; --i) {
        Mesure *f = &e->f[i];
        if (!f->degre && f[1].degre == 1 && f[1].position == f->position+2 &&
            est(mot(e,f->position+1),"на х x")) {
            f->degre = 1;
            f->unite = f[1].unite;
        }
    }
    return true;
}

/* Ramener les expressions à l'unité de la question, avant le calcul. */
static bool convertir(const Enonce *e, int cible, char termes[FAITS][48])
{
    for (int i = 0; i < e->nb; ++i) {
        int u = e->f[i].unite;
        const char *terme = e->f[i].terme;
        if (!u || u == cible) {
            strcpy(termes[i],terme);
            continue;
        }
        if (!cible || (u < 0) != (cible < 0)) return false;
        int facteur = u/cible ? u/cible : cible/u;
        long long k = 1;
        for (int j = 0; j < e->f[i].degre; ++j) {
            k *= facteur;
            if (k > INT_MAX) return false;
        }
        snprintf(termes[i],48,"(%s%c%lld)",terme,u/cible ? '*' : '/',k);
    }
    return true;
}

static bool profil(const Enonce *e, const char *types)
{
    if ((int)strlen(types) != e->nb) return false;
    for (int i = 0; i < e->nb; ++i)
        if ((types[i] == 'p' ? PRIX : types[i]-'0') != e->f[i].degre) return false;
    return true;
}

static bool entre(const Enonce *e, int i, const char *liste)
{
    return contient(e,e->f[i].position+1,i+1 < e->nb ? e->f[i+1].position : e->n,liste);
}

static int capacite(const char *s)
{
    if (est(s,"мл мілілітр*")) return 1;
    return est(s,"л літр*") ? 1000 : 0;
}

/* Besoin = volume par kilomètre × tours × kilomètres par tour.
   Une distance manquante reste une variable, jamais un kilomètre implicite. */
static int tours(const Enonce *e, Ligne *formule)
{
    int taux = -1, nombre = -1, distance = -1, cible = 0, source = 0;
    for (int i = e->q; i < e->n && !cible; ++i) cible = capacite(e->m[i]);
    if (!cible || e->nb < 2 || e->nb > 3) return 2;
    for (int j = 0; j < e->nb; ++j) {
        int p = e->f[j].position;
        const char *u = mot(e,p+1);
        int km = p+2;
        while (km < p+7 && !est(mot(e,km),"км кілометр")) ++km;
        if (capacite(u) && taux < 0 && km < p+7 && contient(e,p+2,km,"на за") &&
            !contient(e,p+2,km,"1 один .")) {
            taux = j;
            source = capacite(u);
        } else if (est(u,"кіл кола коло") && nombre < 0) nombre = j;
        else if (distance < 0 && (e->f[j].unite == 1000000 || e->f[j].unite == 1000) &&
                 contient(e,p-5,p+4,"по кожн* завдовжки довжин* кола коло"))
            distance = j;
        else return 2;
    }
    if (nombre < 0 || taux < 0) return 2;
    snprintf(formule->texte,sizeof formule->texte,"%s%s*%s*%s%s%s",
             distance < 0 ? "?libre " : "",e->f[taux].terme,e->f[nombre].terme,
             distance < 0 ? "c" : e->f[distance].terme,
             distance >= 0 && e->f[distance].unite == 1000 ? "/1000" : "",
             source == cible ? "" : source < cible ? "/1000" : "*1000");
    return 0;
}

static int resoudre(const Enonce *e, Ligne *formule)
{
    if (contient(e,0,e->n,"кіл кола коло")) return tours(e,formule);
    const Mesure *f = e->f;
    int cible = 0, dimension = 0;
    for (int i = 0; i < e->n; ++i) {
        int u = unite(e->m[i]);
        if (!u) continue;
        if (!dimension && (!cible || (u < 0 && u > cible) || (u > 0 && u < cible))) cible = u;
        if (i < e->q) continue;
        int d = degre(mot(e,i-1));
        if (i < f[0].position || i > f[e->nb-1].position+1+(d > 1)) {
            cible = u;
            dimension = d;
        }
    }
    char termes[FAITS][48] = {{0}};
    if (!dimension && e->nb > 1 && f[0].unite && f[0].degre > 1)
        cible = f[0].unite;
    if (!cible || !convertir(e,cible,termes)) return 2;
    const char *a = termes[0], *b = termes[1], *c = termes[2];
    const char *d = termes[3], *g = termes[4], *h = termes[5];
    char *r = formule->texte;
    size_t n = sizeof formule->texte;
    bool cout = contient(e,e->q,e->n,"кошту* вартіст* грошей заплат*");
    bool volume = contient(e,e->q,e->n,"об'єм*") || dimension == 3;
    bool aire = contient(e,e->q,e->n,"площ*") || dimension == 2;
    bool tour = contient(e,e->q,e->n,"периметр*");
    bool longueur = contient(e,0,e->n,"завдовжки довжин* довг*");
    bool largeur = contient(e,0,e->n,"завширшки ширин* широк*");
    bool dimensions = (longueur && largeur) || contient(e,0,e->n,"розмір*");
    bool profondeur = contient(e,0,e->n,"глибин* завглибшки висот* заввишки");
    bool rectangle = contient(e,0,e->n,"прямокут*");
    bool bord = contient(e,0,e->n,"паркан* огорож* навколо");
    if ((tour && volume) || (tour && aire) || (volume && aire)) return 2;
    bool croissance = contient(e,0,e->n,"виріс вирос* вирост* зрос*");
    bool hauteur = profondeur || contient(e,0,e->n,"зріст зрост*");
    bool doublement = contient(e,0,e->n,"подво* удвічі вдвічі");
    bool partage = contient(e,0,e->n,"шматк* частин*");
    bool vise_longueur = contient(e,e->q,e->n,"довжин*");
    /* Les coûts s'additionnent uniquement si toutes les lignes ont
       le même tarif unitaire en surface. */
    if (cout && dimensions && e->nb >= 3 && f[e->nb-1].degre == 1 && f[e->nb-2].degre == 1) {
        int i = 0;
        while (i < e->nb-2 && f[i].degre == PRIX &&
               entre(e,i,"квадратн*") && entre(e,i,"за")) ++i;
        if (i == e->nb-2) {
            for (int j = 0; j < i; ++j)
                if (unite(mot(e,f[j].position+4)) != cible) return 2;
            snprintf(r,n,"%s*%s*(%s",termes[i],termes[i+1],a);
            for (int j = 1; j < i; ++j) {
                strcat(r,"+");
                strcat(r,termes[j]);
            }
            strcat(r,")");
            return 0;
        }
    }
    /* Le profil code les unités dans l'ordre des quantités.
       0 signifie un nombre sans dimension, p un prix, 1, 2 et 3 le degré. */
    if (profil(e,"1") && contient(e,0,e->n,"квадрат квадрата квадрату") &&
        contient(e,0,e->n,"сторон*") && !est(mot(e,e->q+1),"сторон*")) {
        if (tour) snprintf(r,n,"4*%s",a);
        else if (aire) snprintf(r,n,"%s*%s",a,a);
        else return 2;
    } else if (profil(e,"1") && dimension == 1 && f->unite != cible &&
               contient(e,0,e->n,"перевед* перетвор* скільки") && !tour && !aire && !volume &&
               !contient(e,0,e->n,"рази разів удвічі вдвічі"))
        snprintf(r,n,"%s",a);
    else if (profil(e,"11") && (dimensions || rectangle) && !profondeur &&
             !contient(e,0,e->n,"більш* менш* довш* коротш* раз* ширш* вужч*")) {
        if (tour || (bord && !aire && !volume && dimension == 1))
            snprintf(r,n,"2*(%s+%s)",a,b);
        else if (aire) snprintf(r,n,"%s*%s",a,b);
        else return 2;
    } else if (profil(e,"10") && rectangle && longueur && largeur &&
               entre(e,1,"рази разів") && (tour || aire)) {
        if (entre(e,1,"більш* довш* ширш*")) {
            if (tour) snprintf(r,n,"2*%s*(1+%s)",a,b);
            else snprintf(r,n,"%s*%s*%s",a,a,b);
        } else if (entre(e,1,"менш* коротш* вужч*")) {
            if (tour) snprintf(r,n,"2*(%s+%s/%s)",a,a,b);
            else snprintf(r,n,"%s*%s/%s",a,a,b);
        } else return 2;
    } else if (profil(e,"21") && rectangle && tour)
        snprintf(r,n,"2*(%s+%s/%s)",b,a,b);
    else if (profil(e,"110") && dimensions && bord && entre(e,2,"кож*") &&
             contient(e,f[2].position,e->n,"метр фут ярд сантиметр"))
        snprintf(r,n,"2*(%s+%s)*%s",a,b,c);
    else if (profil(e,"111") && volume && (dimensions || rectangle) && !cout &&
             !contient(e,0,e->n,"товщин* більш* менш*"))
        snprintf(r,n,"%s*%s*%s",a,b,c);
    else if ((profil(e,"111p") || profil(e,"1110")) && dimensions && profondeur &&
             entre(e,3,"кубічн*") && (cout || contient(e,e->q,e->n,"часу секунд*")))
        snprintf(r,n,"%s*%s*%s*%s",a,b,c,d);
    else if (profil(e,"0p111") && dimensions && profondeur && cout &&
             contient(e,0,e->n,"помнож*") && entre(e,1,"за"))
        snprintf(r,n,"%s*%s*%s*%s*%s",a,b,c,d,g);
    else if (profil(e,"01113p") && dimensions && profondeur && cout &&
             entre(e,0,"кож*") && entre(e,3,"вміщ* міст* покрив*"))
        snprintf(r,n,"ceil(%s*%s*%s*%s/%s)*%s",a,b,c,d,g,h);
    else if ((profil(e,"01111") || (profil(e,"011110") && f[0].valeur && f[0].valeur == f[5].valeur)) &&
             volume && dimensions && entre(e,3,"товщин*") && contient(e,e->q,e->n,"внутрішн*") &&
             f[1].unite == f[4].unite && f[2].unite == f[4].unite && f[3].unite == f[4].unite &&
             f[4].valeur && f[1].valeur > 2*f[4].valeur && f[2].valeur > 2*f[4].valeur && f[3].valeur > 2*f[4].valeur)
        snprintf(r,n,"%s*(%s-2*%s)*(%s-2*%s)*(%s-2*%s)",a,b,g,c,g,d,g);
    else if (profil(e,"2p1") && cout && entre(e,0,"плитк*") &&
             entre(e,0,"квадратн*") && entre(e,1,"сторон*"))
        snprintf(r,n,"ceil(%s/(%s*%s))*%s",a,c,c,b);
    else if (profil(e,"11112p") && cout && dimensions && entre(e,3,"покрив*") &&
             contient(e,0,e->n,"чотирма") && contient(e,0,e->n,"стіни"))
        snprintf(r,n,"ceil(2*(%s*%s+%s*%s)/%s)*%s",a,b,c,d,g,h);
    else if (profil(e,"1111") && aire && dimensions && entre(e,0,"довш*") &&
             entre(e,1,"ширш*") && contient(e,0,f[0].position,"два дві"))
        snprintf(r,n,"2*(%s+%s)*(%s+%s)",a,c,b,d);
    else if (profil(e,"01102") && aire && dimensions && entre(e,3,"рази разів") &&
             entre(e,3,"більш*") && entre(e,3,"решта"))
        snprintf(r,n,"(%s+%s)*%s*%s+%s",a,d,b,c,g);
    else if (profil(e,"222000") && aire && contient(e,0,f[0].position,"маленьк* малих") &&
             entre(e,0,"середн*") && entre(e,1,"велик*") && entre(e,3,"маленьк* малих") &&
             entre(e,4,"середн*") && entre(e,5,"велик*"))
        snprintf(r,n,"%s*%s+%s*%s+%s*%s",a,d,b,g,c,h);
    /* Découpage en morceaux entiers ou en parts égales. */
    else if (profil(e,"11") && partage && contient(e,0,e->n,"розріза* наріза* поділи*") &&
             contient(e,e->q,e->n,"шматк* частин*") && !vise_longueur && !cout)
        snprintf(r,n,"floor(%s/%s)",a,b);
    else if (profil(e,"10") && partage && vise_longueur && entre(e,1,"рази разів") &&
             contient(e,0,e->n,"два дві") && entre(e,1,"довш*") && entre(e,1,"коротш*")) {
        if (contient(e,e->q,e->n,"довш*")) snprintf(r,n,"%s*%s/(1+%s)",a,b,b);
        else if (contient(e,e->q,e->n,"коротш*")) snprintf(r,n,"%s/(1+%s)",a,b);
        else return 2;
    } else if ((profil(e,"10") || profil(e,"100")) && partage && vise_longueur &&
               entre(e,1,"рівн* однаков*") && (e->nb == 2 || entre(e,2,"рівн* однаков*")))
        snprintf(r,n,"%s/%s%s%s",a,b,e->nb == 3 ? "/" : "",c);
    else if (profil(e,"0001") && dimension == 1 && entre(e,3,"кож*") &&
             entre(e,0,"для") && entre(e,1,"для") && entre(e,2,"для"))
        snprintf(r,n,"%s/(%s+%s+%s)",d,a,b,c);
    else if (profil(e,"101") && longueur && contient(e,e->q,e->n,"відсоток") &&
             contient(e,e->q,e->n,"сумарн* загальн*"))
        snprintf(r,n,"100*%s*%s/%s",b,c,a);
    /* Un taux par unité de longueur ou par période. */
    else if (profil(e,"p11") && cout && contient(e,0,e->n,"довжин*") && entre(e,0,"за") &&
             contient(e,e->q,e->n,"більше") && unite(mot(e,f[0].position+3)) == cible)
        snprintf(r,n,"%s*(%s-%s)",a,c,b);
    else if (profil(e,"1pp") && cout && longueur && entre(e,2,"залиш*") &&
             unite(mot(e,f[1].position+3)) == cible && unite(mot(e,f[2].position+3)) == cible)
        snprintf(r,n,"%s*(%s-%s)",a,b,c);
    else if (profil(e,"pp10") && cout && longueur && entre(e,2,"стало стала") &&
             unite(mot(e,f[1].position+3)) == cible)
        snprintf(r,n,"%s+%s*(%s-%s)",a,b,c,d);
    else if (profil(e,"1110p") && cout && longueur && largeur && entre(e,2,"між") &&
             entre(e,2,"вже") && entre(e,3,"кож*"))
        snprintf(r,n,"(floor(%s/%s)-%s)*%s",a,c,d,g);
    else if (profil(e,"111") && hauteur && croissance &&
             ((contient(e,e->q,e->n,"років") && contient(e,0,e->n,"рік")) ||
              (contient(e,e->q,e->n,"днів") && contient(e,0,e->n,"день")) ||
              (contient(e,e->q,e->n,"місяців") && contient(e,0,e->n,"місяць")) ||
              (contient(e,e->q,e->n,"тижнів") && contient(e,0,e->n,"тиждень")))) {
        if (entre(e,0,"день рік місяць тиждень") && entre(e,1,"досяг*"))
            snprintf(r,n,"ceil(max(0,%s-%s)/%s)",c,b,a);
        else if (entre(e,2,"день рік місяць тиждень") && contient(e,0,f[0].position,"потрібно треба"))
            snprintf(r,n,"ceil(max(0,%s-%s)/%s)",a,b,c);
        else return 2;
    } else if (profil(e,"1111") && hauteur && entre(e,0,"виріс вирос*") &&
               entre(e,2,"виріс вирос*") && entre(e,3,"різниц*"))
        snprintf(r,n,"abs((%s+%s)-(%s+%s))",a,b,c,d);
    else if (profil(e,"110") && hauteur && croissance && entre(e,0,"подво*") &&
             entre(e,2,"тижні тижнів дні днів") && entre(e,1,"висот*"))
        snprintf(r,n,"2*%s+%s",a,b);
    else if (profil(e,"11") && doublement && entre(e,1,"більше") &&
             !contient(e,e->q,e->n,"загал* разом усього всього") && dimension == 1)
        snprintf(r,n,"2*%s+%s",a,b);
    else if (profil(e,"111") && hauteur && doublement && entre(e,1,"нижч*") &&
             croissance && entre(e,2,"до") && entre(e,2,"був*"))
        snprintf(r,n,"2*%s-%s-%s",c,b,a);
    else if (profil(e,"111") && hauteur && doublement && vise_longueur &&
             entre(e,0,"вищ*") && entre(e,1,"нижч*") && contient(e,0,f[0].position,"коротш*"))
        snprintf(r,n,"(%s-%s+%s)/2",c,b,a);
    else if (profil(e,"111") && longueur && largeur && doublement && vise_longueur &&
             contient(e,0,f[0].position,"ширш*") && entre(e,0,"довш*"))
        snprintf(r,n,"2*(%s+%s)+%s",c,a,b);
    else if (profil(e,"1011") && vise_longueur && entre(e,0,"більш*") &&
             entre(e,1,"рази разів") && entre(e,2,"і та") && f[2].unite != f[3].unite)
        snprintf(r,n,"(%s+%s-%s)/%s",c,d,a,b);
    else return 2;
    return 0;
}

int mesures(const char *texte, size_t taille, Ligne *formule)
{
    Enonce e = {0};
    return lire_mesures(&e,texte,taille) ? resoudre(&e,formule) : 2;
}

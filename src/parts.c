/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

/* Les indices des nombres suivent le lecteur de compiler_formule. Une part
   désigne soit une fraction explicite, soit une fraction nommée en ukrainien.
   Seuls les identifiants et les constantes entrent dans la formule. */
enum { MAX_PARTS = 6 };
typedef struct {
    int pos, fin;
    char taux[16];
} Part;

typedef struct {
    char texte[LIGNE];
    const char *mot[MOTS];
    int n, question, nb, nt, position[4];
    unsigned devises;
    bool debut[MOTS];
    char base[4];
    Part parts[MAX_PARTS];
} Enonce;

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

/* Séparer les mots et les signes en conservant les décimales. */
static bool separer(Enonce *e, const char *s, size_t taille)
{
    size_t i = 0, k = 0;
    mbstate_t entree = {0}, sortie = {0};
    bool mot = false;
    e->debut[0] = true;
    while (i < taille) {
        if (k + 6 >= sizeof e->texte || e->n >= MOTS || !s[i]) return false;
        if (chiffre(s[i])) {
            if (mot) e->texte[k++] = 0;
            e->mot[e->n++] = e->texte + k;
            size_t debut = i;
            while (i < taille && chiffre(s[i])) ++i;
            if (i + 1 < taille && (s[i] == '.' || s[i] == ',') && chiffre(s[i+1])) {
                ++i;
                while (i < taille && chiffre(s[i])) ++i;
            }
            if (i-debut > 20 || k + i-debut >= sizeof e->texte) return false;
            memcpy(e->texte+k, s+debut, i-debut);
            k += i-debut;
            e->texte[k++] = 0;
            mot = false;
            continue;
        }
        wchar_t c;
        size_t lu = mbrtowc(&c, s+i, taille-i, &entree);
        if (!lu || lu > taille-i) return false;
        i += lu;
        if (c == 0x2019 || c == 0x02bc) c = '\'';
        if (iswalpha(c) || c == '\'') {
            if (!mot) e->mot[e->n++] = e->texte+k;
            char encodage[MB_LEN_MAX];
            size_t taille_mot = wcrtomb(encodage, (wchar_t)towlower(c), &sortie);
            if (taille_mot > 4) return false;
            memcpy(e->texte+k, encodage, taille_mot);
            k += taille_mot;
            mot = true;
        } else {
            if (mot) e->texte[k++] = 0;
            mot = false;
            if (e->n < MOTS && wcschr(L".!?", c)) e->debut[e->n] = true;
            if (c == L'₴') e->devises |= 1;
            if (c == L'$') e->devises |= 2;
            if (c == L'€') e->devises |= 4;
            if (c == '%' || c == '/') {
                e->mot[e->n++] = e->texte+k;
                e->texte[k++] = (char)c;
                e->texte[k++] = 0;
            } else if (!iswspace(c) && !wcschr(L".:!?,$₴€;—–-", c)) return false;
            else if (wcschr(L"-–", c) && i < taille && chiffre(s[i])) return false;
        }
    }
    e->texte[k] = 0;
    return e->n != 0;
}

/* Un astérisque final autorise plusieurs flexions d’un même radical. */
static bool parmi(const Enonce *e, int i, const char *mots)
{
    if (i < 0 || i >= e->n) return false;
    const char *mot = e->mot[i];
    for (const char *s = mots; *s;) {
        size_t n = strcspn(s, " ");
        if (!n) { ++s; continue; }
        bool racine = s[n-1] == '*';
        size_t longueur = n - racine;
        if (!strncmp(mot, s, longueur) && (racine || !mot[longueur])) return true;
        s += n + (s[n] != 0);
    }
    return false;
}

static bool contient(const Enonce *e, int debut, int fin, const char *mots)
{
    for (int i = debut; i < fin; ++i)
        if (parmi(e, i, mots)) return true;
    return false;
}

static bool taux(const Enonce *e, int i)
{
    return parmi(e, i, "% відсоток відсотки відсотка відсотків процент проценти процента процентів");
}

static int denominateur(const Enonce *e, int i)
{
    if (parmi(e, i, "половина половини половині половину половиною половинною пів")) return 2;
    if (parmi(e, i, "третина третини третину третіх третю треті")) return 3;
    if (parmi(e,i,"чвертей") && parmi(e,i-1,"двох трьох")) return 4;
    if (parmi(e, i, "чверть чверті чвертину четвертих четверта четверту чверту")) return 4;
    if (parmi(e, i, "п'ята п'яту п'ятих")) return 5;
    if (parmi(e, i, "шоста шосту шостих")) return 6;
    if (parmi(e, i, "восьма восьму восьмих")) return 8;
    if (parmi(e, i, "десята десяту десятих")) return 10;
    return 0;
}

static bool classifier(Enonce *e)
{
    int slot = 0;
    if (contient(e,0,e->n,"грн гривн* гривень uah")) e->devises |= 1;
    if (contient(e,0,e->n,"долар* usd")) e->devises |= 2;
    if (contient(e,0,e->n,"євро eur")) e->devises |= 4;
    if (e->devises & (e->devises - 1)) return false;
    e->question = -1;
    int interrogatif = -1;
    for (int i = 0; i < e->n; ++i) {
        if (parmi(e,i,"скільки чому знайд* обчисл* визнач* пораху*"))
            e->question = i;
        /* Un relatif en milieu de phrase ne remplace pas l'interrogatif initial. */
        if ((interrogatif < 0 || ((unsigned)i < MOTS && e->debut[i])) &&
            parmi(e,i,"яку який яка яке якою яким")) interrogatif = i;
        if (parmi(e,i,"/ %")) return false;
        Part part = {0};
        Part *p = &part;
        p->pos = i;
        int d = denominateur(e, i);
        if (chiffre(*e->mot[i])) {
            char a = (char)('a'+slot++);
            if (taux(e, i+1)) {
                snprintf(p->taux, sizeof p->taux, "(%c/100)", a);
                ++i;
            } else if (parmi(e, i+1, "/") && i+2 < e->n && chiffre(*e->mot[i+2])) {
                if (!strpbrk(e->mot[i+2],"123456789")) return false;
                snprintf(p->taux, sizeof p->taux, "(%c/%c)", a, 'a'+slot++);
                i += 2;
            } else if ((d = denominateur(e, i+1)) > 0) {
                snprintf(p->taux, sizeof p->taux, "(%c/%d)", a, d);
                ++i;
            } else {
                if (e->nb == 4) return false;
                e->position[e->nb] = i;
                e->base[e->nb++] = a;
                continue;
            }
        } else if (d) {
            unsigned n = parmi(e,i-1,"дві два двох") ? 2 : parmi(e,i-1,"три трьох") ? 3 : 1;
            if (n >= (unsigned)d) return false;
            snprintf(p->taux, sizeof p->taux, "(%u/%d)", n, d);
        } else continue;
        p->fin = i+1;
        if (e->nt >= MAX_PARTS) return false;
        e->parts[e->nt++] = part;
    }
    if (e->question < 0) e->question = interrogatif;
    if (e->question < 0 && e->nt == 1 && e->nb == 1 && e->n <= 6 &&
        e->position[0] == e->n-1 && parmi(e,e->parts[0].fin,"від числа"))
        e->question = 0;
    return e->question >= 0;
}

static const char *const reste = "решт* залиш* лишил* лишає* остач*";
static const char *const gain = "зрос* збільши* підвищ* зрост* подорожча* здорожча* націнк*";
static const char *const perte = "зменши* знизи* знизь* зниж* знеціни* здешев* подешевша* заощадити";

/* Un retrait ne dépasse pas le tout. Pourcentages et fractions sont
   comparés en écriture décimale, sans erreur d'arrondi. */
static bool exces(const Enonce *e, const Part *p)
{
    const char *x=e->mot[p->pos], *y;
    if (!chiffre(*x)) return false;
    char d[8];
    if (taux(e,p->fin-1)) y="100";
    else if (parmi(e,p->pos+1,"/")) y=e->mot[p->fin-1];
    else {
        snprintf(d,sizeof d,"%d",denominateur(e,p->pos+1));
        y=d;
    }
    while (*x=='0') ++x;
    while (*y=='0') ++y;
    size_t i=strspn(x,"0123456789"), j=strspn(y,"0123456789");
    if (i!=j) return i>j;
    int ordre=strncmp(x,y,i);
    if (ordre) return ordre>0;
    x+=i; y+=j;
    if (*x) ++x;
    if (*y) ++y;
    while (*x && *y && *x==*y) { ++x; ++y; }
    return *y ? *x>*y : strpbrk(x,"123456789")!=NULL;
}

/* Une hausse et une baisse successives portent sur la dernière valeur.
   La recherche du montant initial inverse le produit des coefficients. */
static bool variations(const Enonce *e, Ligne *f)
{
    char produit[256] = "";
    int q = e->question;
    if (contient(e,q,e->n,"наскільки") ||
        contient(e,0,e->n,"щомісяця щорічно щомісячно щодня бонус*")) return false;
    for (int i = 0; i < e->nt; ++i) {
        const Part *p = &e->parts[i];
        int debut = i ? e->parts[i-1].fin : 0;
        bool hausse = contient(e,debut,p->pos,gain);
        bool baisse = contient(e,debut,p->pos,perte);
        if (!hausse && !baisse && e->nt == 1) {
            hausse = contient(e,p->fin,e->n,gain);
            baisse = contient(e,p->fin,e->n,perte);
        }
        if (hausse == baisse) return false;
        if (baisse && exces(e,p)) return false;
        size_t k = strlen(produit);
        snprintf(produit+k, sizeof produit-k, "%s(1%c%s)", i ? "*" : "",
                 hausse ? '+' : '-', p->taux);
    }
    bool initial = contient(e,q,e->n,"початков* спочатку первісн* первинн* раніше") ||
                   (contient(e,q,e->n,"до") && contient(e,q,e->n,"знижки зниження подорожчання підвищення збільшення"));
    if (initial && e->nb && e->position[0] < e->parts[0].pos &&
        !contient(e,0,q,"після тепер зараз нова стала став стало знижкою націнкою")) return false;
    bool ecart = contient(e,q,e->n,"зеконом* заощади* заощадж* різниц*") ||
                 (parmi(e,q-1,"на") && parmi(e,q,"скільки")) ||
                 (contient(e,q,e->n,"станов* дорівню*") && contient(e,q,e->n,"знижка націнка")) ||
                 (contient(e,q,e->n,"сума суму розмір величина") &&
                  contient(e,q,e->n,"знижки підвищення"));
    bool pourcentage = parmi(e,q+1,"відсотків відсоток процентів процент");
    if (pourcentage && (contient(e,q,e->n,reste) || ecart)) {
        if (ecart) snprintf(f->texte,sizeof f->texte,"100*abs(1-(%s))",produit);
        else snprintf(f->texte,sizeof f->texte,"100*%s",produit);
    } else if (!e->nb) return false;
    else if (ecart && e->nt == 1)
        snprintf(f->texte, sizeof f->texte, "%c*%s", e->base[0], e->parts[0].taux);
    else if (ecart) return false;
    else if (initial) snprintf(f->texte, sizeof f->texte, "%c/(%s)", e->base[0], produit);
    else snprintf(f->texte, sizeof f->texte, "%c*%s", e->base[0], produit);
    return true;
}

/* Deux procédés distincts. Une part du reste multiplie le solde courant.
   Une part du tout retranche toujours une portion du montant de départ. */
static void solde(const Enonce *e, char resultat[256])
{
    strcpy(resultat, "1");
    for (int i = 0; i < e->nt; ++i) {
        const Part *p = &e->parts[i];
        int fin = i+1 < e->nt ? e->parts[i+1].pos : e->question;
        bool courant = i && (contient(e,p->fin,fin,"решти залишку залишков* залишених решток залишився залишилися залишилось залишилося залишилася") ||
                        contient(e,p->pos-3,p->pos,"решти залишку"));
        size_t k = strlen(resultat);
        if (courant) {
            memmove(resultat+1,resultat,k+1);
            resultat[0] = '(';
            snprintf(resultat+k+1, 255-k, ")*(1-%s)", p->taux);
        } else {
            snprintf(resultat+k, 256-k, "-%s", p->taux);
        }
    }
}

/* Pour une part de sous-groupe, la catégorie produite à la première
   étape doit être reprise comme base de la seconde. */
static bool sous_groupe(const Enonce *e)
{
    const Part *p = e->parts;
    if (e->nt != 2 || p[1].fin >= e->n) return false;
    const char *nom = e->mot[p[1].fin];
    for (int i = p->fin+1; i < p[1].pos; ++i) {
        const char *mot = e->mot[i];
        size_t n = strlen(mot);
        if (n >= 10 && !strncmp(mot,nom,n-2)) return true;
    }
    return false;
}

/* Le montant connu peut être le tout, la part ou le solde. */
static int partage(const Enonce *e, Ligne *f)
{
    int q = e->question, n = e->n, v = e->position[0], k = e->nt;
    const Part *p = e->parts;
    char a = e->base[0], fraction[256];
    bool initial = contient(e,q,n,"спочатку початков* первісн* початку");
    bool restant = (contient(e,q,n,"ще") && contient(e,q,n,"потрібно треба слід")) ||
                   contient(e,q,n,reste) || contient(e,q,n,"програ* незайнятих невикористаних");
    bool complement = contient(e,0,q,"решта інші решту решток") ||
                      (k == 1 && v < p->pos && contient(e,q,n,"не"));
    /* Une quantité consommée ne mesure pas une vente sans indication explicite. */
    if (contient(e,q,n,"прода*") && !contient(e,0,q,"прода*") &&
        contient(e,0,q,"використа* витрати*")) return 2;
    bool consomme = contient(e,0,q,"прода* відда* подарува* витрати* з'ї* використа* розда*");
    bool pourcent = contient(e,q,n,"відсоток відсотків відсотки процент*");
    bool ensemble = contient(e,q,n,"разом всього усього загальн* загалом обох обидва обидві");
    bool egal = contient(e,p->fin,v,"станови* склада* дорівню* це") ||
                contient(e,v+1,p->pos,"станови* склада* дорівню* це");
    bool inverse = egal && !contient(e,p->fin,v,"всього загальн*");
    if (contient(e,0,n,"одночасно навпіл порівну пари парами пар кожен кожну щодня щорічно середн* прибут*")) return 2;
    if (contient(e,0,n,"місяць") && contient(e,0,n,"тиждень рік")) return 2;
    if (contient(e,0,n,"хвилин*") && contient(e,0,n,"годин*")) return 2;
    if (k > 1 && contient(e,0,q,"більше менше попередн*")) return 2;
    if (restant || complement) {
        for (int i = 0; i < k; ++i)
            if (exces(e,p+i)) return 2;
    }
    if (k == 2 && !restant && !complement && !ensemble && !pourcent &&
        sous_groupe(e) && (v < p->pos || v > p[1].fin)) {
        char op = v < p->pos ? '*' : '/';
        snprintf(f->texte,sizeof f->texte,"%c%c%s%c%s",a,op,p->taux,op,p[1].taux);
        return 0;
    }
    if (k == 2 && ensemble && contient(e,0,q,"використа* витрати*") &&
        contient(e,q,n,"використа* витрати*") && !contient(e,0,q,reste)) {
        snprintf(f->texte,sizeof f->texte,"%c*(%s+%s)",a,p->taux,p[1].taux);
        return 0;
    }
    if (k > 1 && !initial && v > p[k-1].pos && !contient(e,v-3,v,"всього загалом загальн*")) return 2;
    solde(e,fraction);
    if (k == 1 && parmi(e,p->pos-1,"на") && parmi(e,p->fin,"більше менше дорожч* дешевш*") &&
        !contient(e,0,n,"щомісяця стільки щороку") && !restant && !pourcent &&
        (ensemble || v < p->pos || contient(e,q,n,"фрукт*"))) {
        char op = parmi(e,p->fin,"більше дорожч*") ? '+' : '-';
        bool somme = ensemble || contient(e,q,n,"фрукт*");
        snprintf(f->texte,sizeof f->texte,"%c*(%d%c%s)",a,somme ? 2 : 1,op,p->taux);
    } else if (k == 1 && v < q && p->pos > q && parmi(e,v-1,"від") &&
               parmi(e,q,"знайд* обчисл* визнач* пораху*")) {
        snprintf(f->texte,sizeof f->texte,"%c*%s",a,p->taux);
    } else if (k == 1 && q <= p->pos && v >= p->fin && !egal &&
        contient(e,p->fin,v,"від з із числа") && !ensemble && !restant) {
        snprintf(f->texte,sizeof f->texte,"%c*%s",a,p->taux);
    } else if (initial && consomme && v > p[k-1].pos && contient(e,0,q,reste)) {
        snprintf(f->texte, sizeof f->texte, "%c/(%s)", a, fraction);
    } else if (initial && contient(e,0,q,reste) && v > p[k-1].pos && k == 1) {
        snprintf(f->texte, sizeof f->texte, "%c/%s", a, p->taux);
    } else if (k == 1 && inverse) {
        bool autre = (contient(e,v+1,v+2,"хлоп*") && contient(e,q,v,"дівч*")) ||
                     (contient(e,v+1,v+2,"дівч*") && contient(e,q,v,"хлоп*"));
        if (!autre && !initial && !ensemble && !contient(e,q,n,"число числ* ціле всю весь усіх")) return 2;
        snprintf(f->texte, sizeof f->texte, "%c/%s%s", a, p->taux, autre ? "*(1-" : "");
        if (autre) {
            strcat(f->texte,p->taux);
            strcat(f->texte,")");
        }
    } else if (k == 1 && v>p->pos && ((contient(e,p->fin,v,"не") && ensemble) ||
               (contient(e,v,q,"не") && contient(e,p->fin,v,"мають є")))) {
        snprintf(f->texte,sizeof f->texte,"%c/(1-%s)",a,p->taux);
    } else if (k == 1 && ensemble && contient(e,v,p->pos+5,"цієї цього такої") && !consomme) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)",a,p->taux);
    } else if (k == 1 && contient(e,q,n,"більше менше") && !ensemble) {
        snprintf(f->texte,sizeof f->texte,"abs(%c-%c*%s)",a,a,p->taux);
    } else if (k == 1 && contient(e,0,n,"чайов*") && ensemble) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)",a,p->taux);
    } else if (k == 1 && contient(e,0,q,reste) && contient(e,q,n,"відда* подарува* з'ї* витрати*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)",a,p->taux);
    } else if (k == 2 && restant && v < p->pos && parmi(e,p[1].fin,"цього цієї")) {
        snprintf(f->texte,sizeof f->texte,"%c*%s*(1-%s)",a,p->taux,p[1].taux);
    } else if ((restant || complement) && !initial) {
        if (pourcent) snprintf(f->texte,sizeof f->texte,"100*(%s)",fraction);
        else snprintf(f->texte,sizeof f->texte,"%c*(%s)",a,fraction);
    } else if (k > 1 && ensemble && contient(e,p[1].fin,q,"решти залишку")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-(%s))",a,fraction);
    } else if (k > 1 && v < p->pos && !ensemble &&
               (contient(e,p[1].pos,q,"них тих") || contient(e,p[1].fin,q,"є це"))) {
        char produit[160]="";
        for (int i=0;i<k;++i) {
            strcat(produit,"*");
            strcat(produit,p[i].taux);
        }
        snprintf(f->texte,sizeof f->texte,"%c%s",a,produit);
    } else if (k == 1 && !initial && !ensemble && !pourcent &&
               ((v-p->fin <= 4 && contient(e,p->fin,v,"від числа")) ||
                (v < p->pos && (contient(e,0,q,"них") ||
                 (consomme && contient(e,q,n,"з'ї* відда* витрати* прода* подарува* розда*")))))) {
        snprintf(f->texte,sizeof f->texte,"%c*%s",a,p->taux);
    } else return 2;
    return 0;
}

/* Une relation à plusieurs étapes doit exploiter tous les nombres.
   Les quantités indépendantes sont repérées par leur position dans le texte.
   Leurs indices de formule peuvent être séparés par des numérateurs,
   dénominateurs ou pourcentages. */
static bool non_nul(const Enonce *e, int i)
{
    return strpbrk(e->mot[e->position[i]], "123456789") != NULL;
}

static bool meme(const Enonce *e, int i, int j)
{
    if (i < 0 || j < 0 || i >= e->n || j >= e->n) return false;
    if (!strcmp(e->mot[i],e->mot[j])) return true;
    char a[64], b[64];
    return nom_vesum(e->mot[i],0,a) && nom_vesum(e->mot[j],0,b) && !strcmp(a,b);
}

/* Refuser l'addition de deux noms comptables différents, même si les
   formes ont un nombre ou un cas différent. Une ellipse ne fixe pas d'unité. */
static bool incompatibles(const Enonce *e, int x, int y)
{
    if (x>=e->n || y>=e->n || meme(e,x,y)) return false;
    bool a=false, b=false;
    for (const char *r="sfm"; *r; ++r) {
        a = a || nom_vesum(e->mot[x],*r,NULL);
        b = b || nom_vesum(e->mot[y],*r,NULL);
    }
    return a && b;
}

static bool monnaie(const Enonce *e, int i)
{
    return parmi(e,i+1,"грн гривн* гривень долар* євро uah usd eur");
}

/* Lorsqu'un pourcentage est demandé, identifier d'abord le dénominateur.
   Une réunion de groupes impose de sommer les effectifs avant la division. */
static int effectifs(const Enonce *e, Ligne *f)
{
    int q = e->question;
    const int *v = e->position;
    if (e->nt || !contient(e,q,e->n,"відсотків відсоток процент*")) return 2;
    if (e->nb == 3 && v[2] < q && non_nul(e,0) &&
        contient(e,v[2],q,"решта інші") && !contient(e,0,q,"більше менше кож* по")) {
        strcpy(f->texte,"100*(a-b-c)/a");
    } else if (e->nb == 4 && v[3] < q && meme(e,v[0]+1,v[2]+1) &&
               parmi(e,v[1]+1,"з із") && parmi(e,v[1]+2,"них яких") &&
               parmi(e,v[3]+1,"з із") && parmi(e,v[3]+2,"них яких") &&
               meme(e,v[1]+3,v[3]+3) && (non_nul(e,0) || non_nul(e,2))) {
        strcpy(f->texte,"100*(b+d)/(a+c)");
    } else return 2;
    return 0;
}

/* Deux quantités séparées par une fraction peuvent désigner une opération
   avant ou après le partage. Garder l'ordre du récit pour le solde. */
static int mouvements(const Enonce *e, Ligne *f)
{
    const Part *p = e->parts;
    int x=e->position[0], y=e->position[1], q=e->question, n=e->n, k=e->nt;
    char a=e->base[0], b=e->base[1];
    const char *retrait="відда* прода* з'ї* витрати* забра* втра* покину* звільн* дає дала дав пішл* вилеті*";
    const char *ajout="дода* приєдна* подарува* приніс принес* надійшл* ще";
    bool solde_final = contient(e,q,n,reste) || contient(e,q,n,"тепер зараз наразі") ||
                      (contient(e,p->fin,q,"пішл* вилеті*") && contient(e,q,n,"всього загалом"));
    bool depart = contient(e,q,n,"початк* спочатку початку");
    for (int i=0; i<k; ++i) if (exces(e,p+i)) return 2;
    if ((!depart && incompatibles(e,x+1,y+1)) || contient(e,0,n,"рази разів удвічі вдвічі втричі ціна половинною") ||
        parmi(e,x-1,"по") || parmi(e,y-1,"по") ||
        contient(e,q,n,"відсот* процент* менше більше")) return 2;
    if (k == 2 && depart && p[0].pos < x && x < p[1].pos && p[1].fin <= y && y < q &&
        contient(e,0,x,retrait) && contient(e,p[1].fin,y,reste)) {
        snprintf(f->texte,sizeof f->texte,"(%c/(1-%s)+%c)/(1-%s)",b,p[1].taux,a,p->taux);
    } else if (k == 2 && x < p->pos && p->fin <= y && y < p[1].pos &&
               contient(e,p[1].fin,q,"решти залишков* залишку") && contient(e,0,y,retrait)) {
        if (!solde_final && !contient(e,q,n,retrait)) return 2;
        snprintf(f->texte,sizeof f->texte,"%s(%c*(1-%s)-%c)*(1-%s)",
                 solde_final ? "" : "a-",a,p->taux,b,p[1].taux);
    } else if (depart || !solde_final || y >= q || k > 2) return 2;
    else if (x < p->pos && p[k-1].fin <= y &&
             (contient(e,x,p->pos,retrait) || contient(e,p->fin,y,"звільн* загин* вибул*")) &&
             !contient(e,p->fin,y,"своїх свої власних") &&
             (monnaie(e,x) == monnaie(e,y))) {
        char fraction[256];
        solde(e,fraction);
        int start=p[k-1].fin;
        bool retirer=contient(e,start,y,retrait) || contient(e,y,q,retrait);
        bool ajouter=contient(e,start,y,"дода* знайш* поверну* подарува* отрим*");
        if (ajouter == retirer && !(contient(e,start,y,"ще") && !ajouter)) return 2;
        if (contient(e,y,q,"них насправді") || contient(e,0,q,"кож*")) return 2;
        snprintf(f->texte,sizeof f->texte,"%c*(%s)%c%c",a,fraction,ajouter?'+':'-',b);
    } else if (k == 1 && x < p->pos && p->fin <= y && contient(e,x,p->pos,"дала дав дає подарува*") &&
               contient(e,p->fin,y,"своїх свої власних") && contient(e,x,p->pos,"йому їй мені")) {
        snprintf(f->texte,sizeof f->texte,"%c+%c*%s",a,b,p->taux);
    } else if (k == 1 && x < p->pos && p->fin < y && contient(e,x,p->pos,"налякав* відійш*") &&
               contient(e,p->fin,y,ajout)) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)+%c",a,p->taux,b);
    } else if (k == 1 && y < p->pos && p->fin <= q &&
               (contient(e,y,p->pos,retrait) || contient(e,p->fin,q,"пішл* вилеті*")) && !contient(e,x,y,"кож* за")) {
        bool plus = contient(e,x,y,ajout), moins = contient(e,x,y,retrait);
        if (plus == moins) return 2;
        snprintf(f->texte,sizeof f->texte,"(%c%c%c)*(1-%s)",a,plus?'+':'-',b,p->taux);
    } else return 2;
    return 0;
}

/* Le numérateur de « sur le montant total » s'applique à la somme,
   celui d'une remise unitaire au prix. Une restitution utilise la
   quantité défectueuse, et une recette la quantité effectivement vendue. */
static int part_commerciale(const Enonce *e, Ligne *f)
{
    const Part *p=e->parts;
    int x=e->position[0], y=e->position[1], q=e->question, n=e->n, k=e->nt;
    char a=e->base[0], b=e->base[1];
    bool cout = contient(e,q,n,"плат* сплат* витра* заплат* заплач* варт* кошту*");
    bool benefice = contient(e,q,n,"прибут* зароб*");
    bool unitaire = contient(e,0,q,"кож* по за штуку");
    if (!e->devises || contient(e,q,n,"відсоток відсотків процент*")) return 2;
    if (k==1 && contient(e,0,q,perte) && exces(e,p)) return 2;
    if (k == 2 && benefice && contient(e,0,n,"максиміз* найбільш* кращ*") &&
        y < p->pos && monnaie(e,x) && monnaie(e,y) && contient(e,0,q,gain)) {
        snprintf(f->texte,sizeof f->texte,"max(%c*%s,%c*%s)",a,p->taux,b,p[1].taux);
    } else if (monnaie(e,x) && monnaie(e,y) && k == 1) {
        if (x < p->pos && p->fin <= y && contient(e,x,p->pos,"відклада* заощадж*") &&
            contient(e,0,p->pos,"місяць щомісяця") && contient(e,q,n,"рік") &&
            contient(e,p->fin,y,"кож*") && contient(e,q,n,"купити придбати") && non_nul(e,1)) {
            snprintf(f->texte,sizeof f->texte,"floor(12*%c*%s/%c)",a,p->taux,b);
        } else if (y < p->pos && cout && (contient(e,p->fin,q,"надбав* націнк*") ||
            (contient(e,p->fin,q,"цієї загальн*") && contient(e,p->fin,q,"суми вартості"))) &&
            contient(e,y,p->pos,"спла* плат* запла* дода*")) {
            snprintf(f->texte,sizeof f->texte,"(%c+%c)*(1+%s)",a,b,p->taux);
        } else if (benefice && y < p->pos && contient(e,y,p->pos,gain) &&
                   contient(e,x,y,"витра* вклада* вкла*") && contient(e,0,x,"куп* придба*")) {
            snprintf(f->texte,sizeof f->texte,"%c*%s-%c",a,p->taux,b);
        } else if (contient(e,0,q,perte) && contient(e,q,n,"решт* залиш* здач*") &&
                   contient(e,q,n,"купюр* заплат* сплат*") && x < q && q < y) {
            snprintf(f->texte,sizeof f->texte,"%c-%c*(1-%s)",b,a,p->taux);
        } else if (contient(e,q,n,"вистач* браку* потрібно") && contient(e,0,q,"покри* оплач* сплат*") &&
                   contient(e,x,y,"кошту* ціна") && x > p->pos && y > q) {
            snprintf(f->texte,sizeof f->texte,"max(0,%c*(1-%s)-%c)",b,p->taux,a);
        } else return 2;
    } else if (x < y && cout && q > y && unitaire && monnaie(e,y) &&
               contient(e,x,y,"кожн* по") && !contient(e,0,n,"друга другу додатков* щодня") &&
               (contient(e,0,q,gain) || contient(e,0,q,perte) || parmi(e,p->fin,"вища нижча"))) {
        if (!contient(e,q,n,"остаточ* разом загальн* усього всіх всього загалом")) return 2;
        Ligne prix;
        Enonce produit=*e;
        produit.nb=1;
        produit.position[0]=y;
        produit.base[0]=b;
        if (k==1 && parmi(e,p->fin,"вища нижча"))
            snprintf(prix.texte,sizeof prix.texte,"%c*(1%c%s)",b,parmi(e,p->fin,"вища")?'+':'-',p->taux);
        else if (!variations(&produit,&prix)) return 2;
        if (strlen(prix.texte)+4>=sizeof f->texte) return 2;
        snprintf(f->texte,sizeof f->texte,"%c*(%.507s)",a,prix.texte);
    } else if (k==1 && monnaie(e,x) && x<p->pos && y>=p->fin &&
               contient(e,x,p->pos,"кожен кожну кожний кожне") && meme(e,p->fin,y+1) &&
               contient(e,q,n,"суму грошей") && !contient(e,q,n,"залиш* решта")) {
        snprintf(f->texte,sizeof f->texte,"%c*%c*%s",a,b,p->taux);
    } else if (k==1 && monnaie(e,x) && x < p->pos && p->fin <= y && y < q &&
               contient(e,x,p->pos,"кожна кожен кожне") && contient(e,x,p->pos,"друга другий друге") &&
               parmi(e,p->fin,"від") && cout) {
        snprintf(f->texte,sizeof f->texte,"%c*(ceil(%c/2)+floor(%c/2)*%s)",a,b,b,p->taux);
    } else if (k==1 && cout && monnaie(e,y) && y < p->pos && non_nul(e,0) &&
               contient(e,y,q,"прибут*") && contient(e,q,n,"кож* один одна")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)/%c",b,p->taux,a);
    } else if (y > p[k-1].pos && q > y && contient(e,x,y,"продав* прода* продал*") &&
               contient(e,x,y,reste) && contient(e,x,y,"по за") &&
               contient(e,q,n,"отрима* зароб* вируч*")) {
        char fraction[256];
        solde(e,fraction);
        snprintf(f->texte,sizeof f->texte,"%c*(%s)*%c",a,fraction,b);
    } else if (k==1 && y < p->pos && contient(e,q,n,"повернен* відшкоду*") &&
               contient(e,x,y,"ціною по") && monnaie(e,y)) {
        snprintf(f->texte,sizeof f->texte,"%c*%c*%s",a,b,p->taux);
    } else return 2;
    return 0;
}

/* Dans « на 3 більше, ніж половина », la différence est un montant
   absolu. Dans « на 30 % більше », elle porte sur la base de comparaison. */
static char sens(const Enonce *e, int debut, int fin)
{
    bool plus=contient(e,debut,fin,"більш* старш* дорожч* вищ* довш*");
    bool moins=contient(e,debut,fin,"менш* молодш* дешевш* нижч* коротш*");
    if (plus==moins) return 0;
    return plus ? '+' : '-';
}

static int comparaison_partielle(const Enonce *e, Ligne *f)
{
    int q=e->question, n=e->n, x=e->position[0], y=e->position[1];
    const Part *p=e->parts;
    bool total=contient(e,q,n,"разом всього загальн* загалом обох усіх усього") ||
              (contient(e,q,n,"та і й") && !contient(e,q,n,"ніж"));
    if (e->nt != 1 || q<y || q<p->fin || contient(e,0,n,"рази разів тієї щод* рік") ||
        contient(e,q,n,"тому скількох різниц* більше менше відсот*")) return 2;
    if (e->nb==2 && parmi(e,p->pos-1,"ніж за") && !taux(e,p->fin-1)) {
        int delta = (p->pos<y ? x : y), base = (delta==x ? y : x);
        char a=e->base[base==y], b=e->base[delta==y];
        char op=sens(e,delta,p->pos);
        if (!op || !parmi(e,delta-1,"на за") || p->pos-delta>5 ||
            contient(e,0,n,"тому прибут* втра* зниж*")) return 2;
        if (total) snprintf(f->texte,sizeof f->texte,"%c*(1+%s)%c%c",a,p->taux,op,b);
        else snprintf(f->texte,sizeof f->texte,"%c*%s%c%c",a,p->taux,op,b);
    } else if (e->nb==2 && !total && x<y && p->pos<y && parmi(e,p->pos-1,"на") &&
               parmi(e,x-1,"на") && parmi(e,p->fin,"більше менше") &&
               sens(e,x+1,x+3) && contient(e,x,y,"ніж")) {
        char delta=sens(e,x+1,x+3), rapport=sens(e,p->fin,p->fin+1);
        if (x<p->pos)
            snprintf(f->texte,sizeof f->texte,"%c*(1%c%s)%c%c",e->base[1],rapport,p->taux,delta,e->base[0]);
        else
            snprintf(f->texte,sizeof f->texte,"(%c%c%c)*(1%c%s)",e->base[1],delta,e->base[0],rapport,p->taux);
    } else if (p->pos>y && e->nb==2 && !total && parmi(e,y-1,"на") &&
               contient(e,p->fin,q,"від") && !contient(e,0,q,"потім* ніж")) {
        char op=sens(e,y,p->pos);
        if (!op) return 2;
        snprintf(f->texte,sizeof f->texte,"(%c%c%c)*%s",e->base[0],op,e->base[1],p->taux);
    } else return 2;
    return 0;
}

/* Un nombre de lots et une quantité par lot forment une base commune.
   Une durée par objet peut imposer une conversion dans l'unité demandée. */
static int lots_partiels(const Enonce *e, Ligne *f)
{
    int q=e->question, n=e->n, x=e->position[0], y=e->position[1];
    const Part *p=e->parts;
    char a=e->base[0], b=e->base[1];
    if (e->nt!=1 || e->devises || contient(e,q,n,"відсот* процент* середн*") ||
        contient(e,0,q,"забра* відда* з'ї* розда*")) return 2;
    bool groupe = contient(e,x,y,"кожн* кожен по") || parmi(e,y-1,"по");
    bool taux_avant = contient(e,0,x,"кожн* кожен") && p->pos>x && p->fin<y;
    bool autre = contient(e,q,n,"незайнят* вільн* залиш* не") ||
                 contient(e,p->fin,q,"полом* втрат* злам* непридат*");
    bool nomme = false;
    for (int i=p->fin; i<q; ++i)
        if (!parmi(e,i,"і в на та з по від що до а") && contient(e,q,n,e->mot[i])) nomme=true;
    if (p->pos > y && q>y && groupe && (autre || nomme || contient(e,q,n,"годин* хвилин*"))) {
        const char *conversion = parmi(e,y+1,"хвилин*") && contient(e,q,n,"годин*") ? "/60" :
                                 parmi(e,y+1,"годин*") && contient(e,q,n,"хвилин*") ? "*60" : "";
        snprintf(f->texte,sizeof f->texte,"%c*%c*(%s%s)%s",a,b,autre?"1-":"",p->taux,conversion);
    } else if (taux_avant && !autre && contient(e,y,n,"площ* квадратн* об'єм*") && !contient(e,p->fin,y,"за") && !contient(e,y,q,"та ще")) {
        snprintf(f->texte,sizeof f->texte,"%c*%c*%s",a,b,p->taux);
    } else if (x<p->pos && p->fin<y && y>q && contient(e,x,p->pos,"щодня день") &&
               contient(e,p->fin,q,"не") && contient(e,p->fin,q,reste) &&
               parmi(e,y+1,"денний денних днів дні")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)*%c",a,p->taux,b);
    } else if (x<p->pos && p->fin<y && contient(e,p->fin,y,"решта інші") &&
               contient(e,p->fin,y,"по кожн* кожен") && contient(e,q,n,"загальн* разом всього")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)*%c",a,p->taux,b);
    } else return 2;
    return 0;
}

/* Pour des paiements successifs, garder le principal, l'intérêt et
   les versements séparés. Aucune capitalisation n'est supposée. */
static int paiements(const Enonce *e,Ligne *f)
{
    int x=e->position[0], y=e->position[1], z=e->position[2], q=e->question, n=e->n;
    const Part *p=e->parts;
    char a=e->base[0], b=e->base[1], c=e->base[2];
    if (e->nb!=3 || e->nt!=1 || q<z || !monnaie(e,x) || !taux(e,p->fin-1)) return 2;
    if (x<p->pos && p->fin<=y && contient(e,x,p->pos,"додатков*") &&
        contient(e,0,p->pos,"позич* борг* кредит*") && contient(e,y,q,"місяц*") &&
        (monnaie(e,y)!=monnaie(e,z)) && contient(e,p->fin,n,reste)) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)-%c*%c",a,p->taux,b,c);
    } else if (x<p->pos && p->fin<=y && contient(e,p->fin,y,"комісі* надбав* чайов* подат*") &&
               monnaie(e,y) && monnaie(e,z) && contient(e,q,n,"остаточ* разом загальн* усього") &&
               !contient(e,y,q,"повер* зниж* скас*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)+%c+%c",a,p->taux,b,c);
    } else if (x<p->pos && p->fin<=y && contient(e,x,p->pos,perte) && parmi(e,y+1,"годин*") &&
               monnaie(e,z) && contient(e,z,q,"годину") && contient(e,q,n,"заплат* витрат*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)+%c*%c",a,p->taux,b,c);
    } else if (z<p->pos && monnaie(e,y) && monnaie(e,z) && parmi(e,p->fin,"більше менше") &&
               contient(e,x,y,"місяць") && contient(e,y,z,"місяць") && contient(e,z,q,"місяць") &&
               contient(e,q,n,"рік")) {
        snprintf(f->texte,sizeof f->texte,"(%c+%c+%c)*(1%c%s)*12",a,b,c,parmi(e,p->fin,"більше")?'+':'-',p->taux);
    } else return 2;
    return 0;
}

/* Le taux peut porter sur un sous-ensemble, sur la quantité initiale ou
   sur le reliquat. Les pronoms de reprise précisent le changement de base. */
static int ensembles(const Enonce *e, Ligne *f)
{
    const Part *p=e->parts;
    int x=e->position[0], y=e->position[1], q=e->question, n=e->n;
    char a=e->base[0], b=e->base[1];
    if (e->nt!=2) return 2;
    if (e->nb==2 && x<p->pos && p->fin<q && q<p[1].pos && y>=p[1].fin &&
        contient(e,x,p->pos,"покри* забезпеч*") && contient(e,q,n,"додатков*") &&
        contient(e,q,n,"потрібно треба")) {
        snprintf(f->texte,sizeof f->texte,"max(0,ceil(%c*%s/%s)-%c)",b,p[1].taux,p->taux,a);
        return 0;
    }
    if (q<p[1].fin) return 2;
    if (!e->nb && contient(e,q,n,"відсоток відсотків") && parmi(e,p[1].fin,"цієї цього цих")) {
        bool autre=contient(e,q,n,"не");
        for (int i=p[1].fin; i<q; ++i)
            for (int j=q; j<n; ++j)
                if (parmi(e,j,"не*") && !strcmp(e->mot[j]+strlen("не"),e->mot[i])) autre=true;
        snprintf(f->texte,sizeof f->texte,"100*%s*(%s%s)",p->taux,autre?"1-":"",p[1].taux);
    } else if (e->nb==1 && x<p->pos && contient(e,p->fin,p[1].pos,"з із") &&
               contient(e,p->fin,p[1].pos,"них яких") &&
               contient(e,q,n,e->mot[p[1].fin]) && !contient(e,q,n,"решт* залиш* не")) {
        snprintf(f->texte,sizeof f->texte,"%c*%s*%s",a,p->taux,p[1].taux);
    } else if (e->nb==1 && p[1].fin<x && x<q && contient(e,p[1].fin,x,"кожного кожної") &&
               contient(e,q,n,"разом обох загалом") && contient(e,q,n,reste)) {
        snprintf(f->texte,sizeof f->texte,"%c*(2-%s-%s)",a,p->taux,p[1].taux);
    } else if (e->nb==1 && x<p->pos && contient(e,p[1].fin,q,reste) && contient(e,q,n,"не") &&
               !contient(e,q,n,"відсот*")) {
        char fraction[256];
        solde(e,fraction);
        snprintf(f->texte,sizeof f->texte,"%c*(%s)",a,fraction);
    } else if (e->nb==1 && x<p->pos && contient(e,0,q,"куп* придба*") &&
               contient(e,p->fin,p[1].pos,"продав* прода*") &&
               parmi(e,p->pos-1,"за") && parmi(e,p[1].pos-1,"за") &&
               contient(e,q,n,"відсоток відсотків") && contient(e,q,n,"зниж*")) {
        snprintf(f->texte,sizeof f->texte,"100*(1-%s*%s)",p->taux,p[1].taux);
    } else if (e->nb==1 && x>p[1].fin && x<q && contient(e,p[1].fin,x,"останні решта залишилося") &&
               contient(e,q,n,"було мала мав") && contient(e,q,n,"спочатку до початку")) {
        char fraction[256];
        solde(e,fraction);
        snprintf(f->texte,sizeof f->texte,"%c/(%s)",a,fraction);
    } else if (e->nb==1 && q>x && x>p[1].fin && parmi(e,p[1].pos-1,"на") &&
               sens(e,p[1].fin,p[1].fin+1) && contient(e,p[1].fin,x,"решта інші") &&
               meme(e,p->fin,q+1)) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s*(2%c%s))",a,p->taux,
                 sens(e,p[1].fin,p[1].fin+1),p[1].taux);
    } else if (e->nb==1 && x<p->pos && monnaie(e,x) && contient(e,q,n,"витрати* заплати*") &&
               contient(e,p->fin,p[1].pos,"цієї") && parmi(e,p[1].fin+1,"вартості ціни") &&
               meme(e,p[1].pos-2,p[1].fin+2)) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s*(1+%s))",a,p->taux,p[1].taux);
    } else if (e->nb==1 && p->fin<x && x<p[1].pos && monnaie(e,x) &&
               contient(e,0,x,"підвищ* надбав*") && contient(e,x,p[1].pos,"бонус* премі*") &&
               contient(e,p[1].fin,q,"місячної") && contient(e,q,n,"рік")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)*(12+%s)",a,p->taux,p[1].taux);
    } else if (e->nb==2 && y<p->pos && !contient(e,q,n,"відсоток відсотків")) {
        /* Les deux taux doivent reprendre chacun un groupe distinct. */
        bool direct=meme(e,x+1,p->fin) && meme(e,y+1,p[1].fin);
        bool croise=meme(e,y+1,p->fin) && meme(e,x+1,p[1].fin);
        if (direct==croise || contient(e,q,n,e->mot[x+1]) || contient(e,q,n,e->mot[y+1])) return 2;
        const char *op=contient(e,q,n,"не залиш* решт*") ? "1-" : "";
        snprintf(f->texte,sizeof f->texte,"%c*(%s%s)+%c*(%s%s)",a,op,p[croise].taux,b,op,p[direct].taux);
    } else return 2;
    return 0;
}

/* Repérer le rôle du montant annoncé avant d'appliquer un coefficient.
   Rechercher une valeur avant correction inverse le coefficient. */
static int montant(const Enonce *e, Ligne *f)
{
    if (e->nt!=1 || !e->nb) return 2;
    const Part *p=e->parts;
    int x=e->position[0], y=e->position[1], q=e->question, n=e->n;
    char a=e->base[0], b=e->base[1];
    if (e->nb==2) {
        if (p->pos<x && y<q && contient(e,q,n,"початков* спочатку") && meme(e,x+1,y+1) &&
            contient(e,p->fin,x,"дода*") && contient(e,x,y,"остаточ* тепер") &&
            (contient(e,0,p->pos,gain)!=contient(e,0,p->pos,perte))) {
            snprintf(f->texte,sizeof f->texte,"(%c-%c)/(1%c%s)",b,a,contient(e,0,p->pos,gain)?'+':'-',p->taux);
        } else if (x<p->pos && p->fin<y && contient(e,0,p->pos,"прості простий") &&
                   contient(e,p->fin,y,"рік") && parmi(e,y+1,"роки років") &&
                   contient(e,q,n,"всього загалом разом")) {
            snprintf(f->texte,sizeof f->texte,"%c*(1+%c*%s)",a,b,p->taux);
        } else if (x<p->pos && p->fin<y && contient(e,0,p->pos,"на") &&
                   parmi(e,p->fin,"швидкістю") && meme(e,x+1,y+1) &&
                   contient(e,q,n,"час часу годин*") && non_nul(e,0)) {
            snprintf(f->texte,sizeof f->texte,"%c/(%c*%s)",b,a,p->taux);
        } else return 2;
        return 0;
    }
    if (e->nb!=1) return 2;
    if (x<p->pos && contient(e,x,p->pos,"завищ* заниз* заниж*") &&
        contient(e,q,n,"насправді дійсн* справжн*")) {
        snprintf(f->texte,sizeof f->texte,"%c/(1%c%s)",a,
                 contient(e,x,p->pos,"завищ*")?'+':'-',p->taux);
    } else if (x<p->pos && parmi(e,p->pos-1,"це") && parmi(e,p->fin,"від") &&
               contient(e,p->fin,q,"кількості вартості суми") && meme(e,x+1,q+1)) {
        snprintf(f->texte,sizeof f->texte,"%c/%s",a,p->taux);
    } else if (x<p->pos && contient(e,p->fin,q,"несправн* бракован*") &&
               contient(e,q,n,"справн* якісн*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1-%s)",a,p->taux);
    } else if (x<p->pos && contient(e,q,n,"загальн* загалом всього") &&
               parmi(e,x+1,"годин*") && parmi(e,p->fin,"часу") && contient(e,q,n,"хвилин*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)*60",a,p->taux);
    } else if (x>p->pos && parmi(e,p->fin,"дорожч* дешевш*") && monnaie(e,x) &&
               contient(e,p->fin,x,"звичай*") && contient(e,x,q,"місяць") && contient(e,q,n,"рік")) {
        snprintf(f->texte,sizeof f->texte,"12*%c*(1%c%s)",a,parmi(e,p->fin,"дорожч*")?'+':'-',p->taux);
    } else if (x<p->pos && parmi(e,x+1,"пенсів центів центи") &&
               contient(e,q,n,"долар*") && contient(e,q,p->pos,"загальн* сума суму")) {
        snprintf(f->texte,sizeof f->texte,"%c*%s/100",a,p->taux);
    } else if (x<p->pos && parmi(e,p->fin,"часу") && contient(e,q,n,"середн*") && contient(e,q,n,"обидв*")) {
        snprintf(f->texte,sizeof f->texte,"%c*(1+%s)/2",a,p->taux);
    } else if (x>p->pos && parmi(e,p->pos-1,"за") && parmi(e,p->fin,"від") &&
               contient(e,0,p->pos,"прода*") && contient(e,p->fin,x,"куп* придба*") &&
               contient(e,q,n,"прибуток прибутку")) {
        snprintf(f->texte,sizeof f->texte,"%c*(%s-1)",a,p->taux);
    } else if (x<p->pos && contient(e,x,p->pos,"парами") && contient(e,p->fin,q,"не") &&
               contient(e,q,n,"пар")) {
        snprintf(f->texte,sizeof f->texte,"floor(%c*(1-%s)/2)",a,p->taux);
    } else return 2;
    return 0;
}

int parts(const char *texte, size_t taille, Ligne *formule)
{
    Enonce e = {0};
    if (!texte || !formule || !taille || taille >= sizeof e.texte ||
        !separer(&e, texte, taille) || !classifier(&e)) return 2;
    /* Les étapes qui nomment leur prix de référence sont lues par
       le registre. Multiplier les facteurs effacerait cette distinction. */
    if (parmi(&e,0,"початкова") && parmi(&e,1,"ціна") &&
        contient(&e,2,e.question,"початкової попередньої")) return 2;
    if (e.nb==1 && e.nt==1 && parmi(&e,e.position[0]+1,"дюжини дюжин дюжину") &&
        parmi(&e,e.parts[0].pos-1,"на") && e.parts[0].pos>e.position[0] &&
        parmi(&e,e.parts[0].fin,"більше менше") && contient(&e,e.question,e.n,"всього загалом разом") &&
        !contient(&e,e.question,e.n,"дюжин*")) {
        snprintf(formule->texte,sizeof formule->texte,"12*a*(2%c%s)",
                 parmi(&e,e.parts[0].fin,"більше")?'+':'-',e.parts[0].taux);
        return 0;
    }
    if (contient(&e,0,e.n,"вдвічі удвічі втричі утричі рази разів дюжин* "
             "десять двадцять тридцять сорок п'ятдесят шістдесят сімдесят "
             "вісімдесят дев'яносто сто тисячу")) return 2;
    if (e.nt==2 && !ensembles(&e,formule)) return 0;
    if (e.nt==1 && !montant(&e,formule)) return 0;
    if (e.nb==3 && e.nt==1) return paiements(&e,formule);
    if (e.nb > 2) return effectifs(&e,formule);
    if (e.nb == 2 && e.nt > 0) {
        if (!comparaison_partielle(&e,formule)) return 0;
        if (!part_commerciale(&e,formule)) return 0;
        if (!lots_partiels(&e,formule)) return 0;
        return mouvements(&e,formule);
    }
    if (!e.nt && e.nb == 2 && contient(&e,e.question,e.n,"відсотків відсоток процент*")) {
        bool de = contient(&e,e.position[0],e.position[1],"від з із");
        bool variation = contient(&e,0,e.n,gain) || contient(&e,0,e.n,perte);
        bool sous_ensemble = de && contient(&e,e.position[0],e.position[1],"них яких");
        if (!variation && (sous_ensemble || (!de && parmi(&e,e.position[0]-1,"від") &&
            contient(&e,e.position[0],e.position[1],"станов* склада*")))) {
            if (!strpbrk(e.mot[e.position[0]],"123456789")) return 2;
            strcpy(formule->texte,"100*b/a");
            return 0;
        }
        if (!de && !variation) return 2;
        if (!strpbrk(e.mot[e.position[variation ? 0 : 1]],"123456789")) return 2;
        snprintf(formule->texte, sizeof formule->texte, "%s", variation ? "100*abs(b-a)/a" : "100*a/b");
        return 0;
    }
    if (e.nt > 0 && e.nb <= 1 && (contient(&e,0,e.n,gain) || contient(&e,0,e.n,perte)))
        return variations(&e,formule) ? 0 : 2;
    if (e.nb == 0 && e.nt > 0 && contient(&e,e.question,e.n,"відсоток відсотків процент*") &&
        contient(&e,e.question,e.n,reste) && !contient(&e,0,e.n,"більше менше")) {
        char fraction[256];
        solde(&e,fraction);
        snprintf(formule->texte,sizeof formule->texte,"100*(%s)",fraction);
        return 0;
    }
    if (e.nb != 1 || !e.nt) return 2;
    return partage(&e,formule);
}

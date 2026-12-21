/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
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
    int n, question, nb, nt, position[2];
    unsigned devises;
    bool debut[MOTS];
    char base[2];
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
    if (parmi(e, i, "половина половини половині половину половиною пів")) return 2;
    if (parmi(e, i, "третина третини третину третіх третю треті")) return 3;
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
                if (e->nb == 2) return false;
                e->position[e->nb] = i;
                e->base[e->nb++] = a;
                continue;
            }
        } else if (d) {
            unsigned n = parmi(e,i-1,"дві два") ? 2 : parmi(e,i-1,"три") ? 3 : 1;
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
        if (baisse && taux(e,p->fin-1)) {
            /* Comparaison décimale exacte, sans arrondir un excès au-delà de 100 %. */
            const char *s = e->mot[p->pos];
            while (*s == '0') ++s;
            size_t n = strspn(s, "0123456789");
            if (n > 3 || (n == 3 && (strncmp(s,"100",3) ||
                strpbrk(s+n,"123456789")))) return false;
        }
        size_t k = strlen(produit);
        snprintf(produit+k, sizeof produit-k, "%s(1%c%s)", i ? "*" : "",
                 hausse ? '+' : '-', p->taux);
    }
    bool initial = contient(e,q,e->n,"початков* спочатку первісн* первинн* раніше") ||
                   (contient(e,q,e->n,"до") && contient(e,q,e->n,"знижки зниження подорожчання підвищення збільшення"));
    if (initial && e->nb && e->position[0] < e->parts[0].pos &&
        !contient(e,0,q,"після тепер зараз нова стала став стало знижкою націнкою")) return false;
    bool ecart = contient(e,q,e->n,"зеконом* заощади* різниц*") ||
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
            if (taux(e,p[i].fin-1) && strtoul(e->mot[p[i].pos],NULL,10) > 100)
                return 2;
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

int parts(const char *texte, size_t taille, Ligne *formule)
{
    Enonce e = {0};
    if (!texte || !formule || !taille || taille >= sizeof e.texte ||
        !separer(&e, texte, taille) || !classifier(&e)) return 2;
    if (contient(&e,0,e.n,"вдвічі удвічі втричі утричі рази разів дюжин* "
             "десять двадцять тридцять сорок п'ятдесят шістдесят сімдесят "
             "вісімдесят дев'яносто сто тисячу")) return 2;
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

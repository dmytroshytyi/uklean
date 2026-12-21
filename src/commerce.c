/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Un tarif lie un prix à une unité. Un forfait est indépendant du
   nombre d'articles. Tous les nombres doivent trouver un rôle. */
enum { MAX_DONNEES = 12, QUANTITE, PRIX, TAUX };
typedef struct {
    int debut, fin, nature;
    char ref[12];
    int64_t centimes;
} Donnee;
typedef struct {
    char texte[LIGNE];
    const char *mot[MOTS];
    int n, question, devise, nb;
    bool rupture[MOTS];
    Donnee d[MAX_DONNEES];
    int q[MAX_DONNEES], p[MAX_DONNEES], t[MAX_DONNEES], nq, np, nt;
} Caisse;

static const char *mot(const Caisse *c, int i)
{
    return i >= 0 && i < c->n ? c->mot[i] : "";
}

/* Les radicaux portant un astérisque couvrent les flexions usuelles. */
static bool dans(const char *s, const char *liste)
{
    while (*liste) {
        size_t n = strcspn(liste," ");
        bool racine = n && liste[n-1] == '*';
        size_t k = n - racine;
        if (k && !strncmp(s,liste,k) && (racine || !s[k])) return true;
        liste += n + (liste[n] != 0);
    }
    return false;
}

static bool contient(const Caisse *c, int i, int fin, const char *liste)
{
    if (i < 0) i = 0;
    for (; i < fin && i < c->n; ++i)
        if (dans(c->mot[i],liste)) return true;
    return false;
}

static int devise(const char *s)
{
    if (dans(s,"$ usd долар*")) return 1;
    if (dans(s,"₴ uah гривн* гривень грн")) return 2;
    if (dans(s,"€ eur євро")) return 3;
    return 0;
}

static bool chiffre(char x) { return x >= '0' && x <= '9'; }

/* Préserver les séparateurs de milliers et de décimales du lecteur Rat. */
static bool decouper(Caisse *c, const char *s, size_t taille)
{
    bool lettre = false;
    size_t k = 0;
    mbstate_t entree = {0}, sortie = {0};
    for (size_t i = 0; i < taille;) {
        if (c->n == MOTS || k+8 >= sizeof c->texte) return false;
        if (chiffre(s[i])) {
            size_t p = i;
            while (i < taille && chiffre(s[i])) ++i;
            if (i+1 < taille && (s[i]==',' || s[i]=='.') && chiffre(s[i+1])) {
                ++i;
                while (i < taille && chiffre(s[i])) ++i;
            }
            if (lettre || k+i-p+1 >= sizeof c->texte) return false;
            c->mot[c->n++] = c->texte+k;
            memcpy(c->texte+k,s+p,i-p);
            k += i-p;
            c->texte[k++] = 0;
            continue;
        }
        wchar_t w;
        size_t lu = mbrtowc(&w,s+i,taille-i,&entree);
        if (!lu || lu > taille-i) return false;
        i += lu;
        if (w == 0x2019 || w == 0x02bc) w = L'\'';
        bool symbole = wcschr(L"$₴€%",w) != NULL;
        bool mot_en_cours = iswalpha((wint_t)w) || w == L'\'';
        if (lettre && !mot_en_cours) c->texte[k++] = 0;
        if (mot_en_cours || symbole) {
            if (!lettre || symbole) c->mot[c->n++] = c->texte+k;
            char octets[MB_LEN_MAX];
            size_t m = wcrtomb(octets,(wchar_t)towlower((wint_t)w),&sortie);
            if (m > 4) return false;
            memcpy(c->texte+k,octets,m);
            k += m;
            if (symbole) c->texte[k++] = 0;
        } else if (w == L'-') {
            size_t j=i;
            while (j<taille && s[j]==' ') ++j;
            if (j==taille || ((chiffre(s[j]) || s[j]=='$') &&
                (j==i || !c->n || dans(mot(c,c->n-1),"по за на кошту*")))) return false;
        } else if (!iswspace((wint_t)w) && !wcschr(L".!?,:;—–«»\"",w)) return false;
        if (wcschr(L".:!?;,",w) && c->n < MOTS) c->rupture[c->n]=true;
        lettre = mot_en_cours;
    }
    c->texte[k]=0;
    return c->n != 0;
}

static int64_t centimes(const char *s)
{
    int64_t v = 0;
    while (chiffre(*s)) {
        v = 10*v + (*s++-'0');
        if (v > 10000000) return -1;
    }
    if (!*s) return v*100;
    char sep=*s++;
    size_t n = strlen(s);
    if (n > 2 && !(sep == ',' && n == 3)) return -1;
    while (*s) v = 10*v + (*s++-'0');
    return n == 1 ? 10*v : n == 2 ? v : 100*v;
}

static bool relever(Caisse *c)
{
    int slot = 0, questions = 0;
    c->question = -1;
    for (int i = 0; i < c->n; ++i) {
        const char *s = mot(c,i);
        int monnaie = devise(s);
        if (monnaie && c->devise && monnaie != c->devise) return false;
        if (monnaie) c->devise = monnaie;
        if (dans(s,"скільки обчисл* визнач* знайд*")) {
            c->question = i;
            ++questions;
        } else if (dans(s,"який яка яким якою яку") && dans(mot(c,i+1),"прибут* загальн* вартість сума різниц* новий буде"))
            c->question=i;
    }
    if (!c->devise || c->question < 0 || questions > 1) return false;
    for (int i=0;i<c->n;++i) {
        const char *s=mot(c,i);
        unsigned v=0;
        int lus=chiffre(*s) ? 1 : (int)lire_numeral(c->mot+i,(unsigned)(c->n-i),&v);
        if (!lus && dans(s,"двом трьом чотирьом двох трьох чотирьох п'ятьох")) {
            v = dans(s,"двом двох") ? 2 : dans(s,"трьом трьох") ? 3 : dans(s,"п'ятьох") ? 5 : 4;
            lus = 1;
        }
        if (!lus && dans(s,"двічі тричі")) { v = dans(s,"двічі") ? 2 : 3; lus = 1; }
        if (!lus) continue;
        if (c->nb >= MAX_DONNEES) return false;
        Donnee *d = &c->d[c->nb];
        d->debut = i;
        i += lus-1;
        d->fin = i+1;
        d->nature = QUANTITE;
        if (devise(mot(c,i+1))) {
            d->nature = PRIX;
            ++d->fin;
        } else if (dans(mot(c,d->debut-1),"$ ₴ €")) {
            d->nature = PRIX;
            --d->debut;
        } else if (dans(mot(c,i+1),"% відсот* процент*")) {
            d->nature = TAUX;
            ++d->fin;
        }
        if (chiffre(*s)) {
            d->ref[0]=(char)('a'+slot++);
            d->ref[1]=0;
            d->centimes=centimes(s);
        } else {
            /* Une unité en lettres peut simplement introduire un tarif. */
            if (d->nature == QUANTITE && (v == 1 ||
                (v == 2 && (dans(mot(c,d->fin),"пропозиці* варіант*") ||
                            (dans(mot(c,d->fin),"різних") && contient(c,0,i,"порівн*")))))) continue;
            snprintf(d->ref,sizeof d->ref,"%u",v);
            d->centimes = 100*(int64_t)v;
        }
        if (d->centimes <= 0 || d->centimes > 1000000000) return false;
        if (d->nature == PRIX) c->p[c->np++] = c->nb;
        else if (d->nature == TAUX) c->t[c->nt++] = c->nb;
        else c->q[c->nq++] = c->nb;
        ++c->nb;
    }
    return slot && c->np && c->nb >= 2 && c->np <= 6;
}

static const char *const piece = "кож* штук* одиниц*";
static const char *const remise = "зниж* кешбек* купон* ваучер*";
static const char *const achat = "куп* покуп* оплат* сплат* придба* витрат* витрач*";
static const char *const vente = "продав* продаю* продає* продал* продат* продаст* перепрод* вируч* зароб*";
static const char *const avoir = "дал* дав дати дає було є має мала мав мали початк* готівк* підготув* бюджет* отримал* подарувал* переда* вручив* вручил*";
static const char *const paquet = "мішк* мішок пакет* короб* пачк* упаков* піднос* ящик* пляш*";

static int avant(const Caisse *c, int i) { return i ? c->d[i-1].fin : 0; }
static int apres(const Caisse *c, int i) { return i+1 < c->nb ? c->d[i+1].debut : c->n; }
static bool demande(const Caisse *c, const char *liste) { return contient(c,c->question,c->n,liste); }
static bool texte(const Caisse *c, const char *liste) { return contient(c,0,c->n,liste); }

static bool avant_prix(const Caisse *c, int i, const char *liste)
{
    return contient(c,avant(c,i),c->d[i].debut,liste);
}

static bool apres_prix(const Caisse *c, int i, const char *liste)
{
    return contient(c,c->d[i].fin,apres(c,i),liste);
}

/* Rattacher les désinences et les abréviations à une même unité. */
static bool cle(const char *s, char nom[64])
{
    if (dans(s,"доросл*")) strcpy(nom,"дорослий");
    else if (dans(s,"дітей дитин* дитяч* діти")) strcpy(nom,"дитина");
    else if (dans(s,"галон*")) strcpy(nom,"галон");
    else if (dans(s,"кг кілограм*")) strcpy(nom,"кілограм");
    else if (dans(s,"миль миля милю милі")) strcpy(nom,"миля");
    else if (dans(s,"год годин*")) strcpy(nom,"година");
    else if (dans(s,"день дні днів")) strcpy(nom,"день");
    else if (dans(s,"тиждень тижні тижнів")) strcpy(nom,"тиждень");
    else if (dans(s,"місяць місяці місяців щомісячн*")) strcpy(nom,"місяць");
    else if (dans(s,"пари пар пара")) strcpy(nom,"пара");
    else if (dans(s,"за на по для та і чи до з із куп* сум* кож* цін* вартост* вартіст* "
                    "плат* кошт* коли якщо від їх його її вс* одн* штук* грош* ще"))
        return false;
    else if (!nom_vesum(s,'m',nom) && !nom_vesum(s,'f',nom) &&
             !nom_vesum(s,'s',nom) && !nom_vesum(s,'l',nom)) return false;
    return true;
}

static bool correspond(const Caisse *c, int q, int p)
{
    int a = c->d[q].fin, b = c->d[p].debut, fin = c->d[p].fin;
    int gauche = avant(c,p), droite = apres(c,p);
    /* Le nom tarifé peut précéder le verbe ou suivre « за » ou « для ». */
    for (int i = b-1; i > gauche; --i)
        if (c->rupture[i] || dans(mot(c,i-1),"і та а")) { gauche = i; break; }
    if (!dans(mot(c,fin),"за для на")) droite = fin;
    else if (dans(mot(c,fin+1),"доросл* дитин* дітей кожного кожну")) gauche = fin;
    for (int i = fin+1; i < droite; ++i)
        if (c->rupture[i] || dans(mot(c,i),"і та а якщо")) { droite = i; break; }
    for (int i = a; i < a+3 && i < apres(c,q); ++i) {
        char x[64];
        if ((i > a && c->rupture[i]) || dans(mot(c,i),"і та по за на")) break;
        if (!cle(mot(c,i),x)) continue;
        for (int j = gauche; j < droite; ++j) {
            char y[64];
            if (j >= b && j < fin) continue;
            if (cle(mot(c,j),y) && !strcmp(x,y)) return true;
        }
    }
    return false;
}

typedef enum { MONTANT, RESTE, ECART, ECONOMIE, PROFIT, PERTE } But;
static But objectif(const Caisse *c)
{
    if (demande(c,"прибут* прибуток")) return PROFIT;
    if (demande(c,"втрат* збит*")) return PERTE;
    if (demande(c,"більше менше різниц* дешевш* дорожч* додаткових")) return ECART;
    if (demande(c,"заощад* економ* зеконом*")) return ECONOMIE;
    if (demande(c,"здач* решт* залиш* лишит*")) return RESTE;
    return MONTANT;
}

typedef struct {
    int p, q;
    bool forfait, argent, rabais, recette;
    char montant[64];
} Tarif;

/* Un prix fixe ne consomme aucune quantité. Un prix unitaire exige
   une quantité unique, ou un produit explicitement distribué à chacun. */
static bool lier(const Caisse *c, Tarif *t, But but, bool *utilise)
{
    int p = t->p, a = c->d[p].debut, b = c->d[p].fin;
    bool par = dans(mot(c,a-1),"по") || dans(mot(c,b),"за для на") ||
        avant_prix(c,p,piece) || contient(c,b,b+2,piece);
    t->q = -1;
    t->rabais = avant_prix(c,p,remise);
    t->argent = but == RESTE && !t->rabais && (avant_prix(c,p,avoir) ||
        (avant_prix(c,p,"заплат* сплат* оплат*") && !avant_prix(c,p,"по кошту*")));
    t->forfait = t->argent || avant_prix(c,p,"авансов* фіксован* застава оштраф* збитк*") ||
                 contient(c,b,b+3,"вхід вхідн*") || dans(mot(c,b),"здач*") ||
                 (avant_prix(c,p,"одну") && avant_prix(c,p,"ще")) ||
                 (but == ECART && !p && avant_prix(c,p,"зароб*") && !avant_prix(c,p,piece)) ||
                 avant_prix(c,p,"бере");
    if (t->forfait) return true;
    if (p && c->d[p-1].nature == QUANTITE && (par || avant_prix(c,p,"кошту* вартіст*")) &&
        (p < 2 || c->nq == 1 || c->np == 1 || c->q[1] > p || dans(mot(c,a-1),"по") ||
         c->d[p-2].nature != QUANTITE)) {
        t->q = p-1;
    } else {
        for (int j = 0; j < c->nq; ++j) {
            int q = c->q[j];
            if (!correspond(c,q,p)) continue;
            if (t->q != -1) return false;
            t->q = q;
        }
    }
    if (t->q < 0 && but == RESTE && avant_prix(c,p,"один одна одне") &&
        avant_prix(c,p,"кошту*")) par = true;
    if (t->q < 0 && par && c->nq == 1 && !t->rabais &&
        (!utilise[c->q[0]] || but == PROFIT || but == PERTE || but == ECONOMIE))
        t->q = c->q[0];
    if (t->q >= 0) utilise[t->q] = true;
    return true;
}

static bool ajouter(char *s, size_t n, const char *terme, char op)
{
    size_t i = strlen(s), k = strlen(terme);
    if (i+k+2 > n) return false;
    if (i || op == '-') s[i++] = op;
    memcpy(s+i,terme,k+1);
    return true;
}

/* Deux modes de vente. Si le prix est annoncé pour un lot indivisible,
   arrondir les achats au lot supérieur et les ventes au lot complet. */
static bool lots(const Caisse *c, But but, Ligne *f)
{
    if (!texte(c,paquet) || c->nt || c->nq != c->np+1 || c->np > 2 ||
        (c->np == 2 ? but != ECONOMIE && but != ECART : but != MONTANT)) return false;
    const Donnee *besoin = NULL, *taille[2] = {0};
    int j = 0;
    for (int i = 0; i < c->nq; ++i) {
        int q = c->q[i];
        if (dans(mot(c,c->d[q].debut-1),"по") || avant_prix(c,q,"вміщ* містить містять") ||
            (avant_prix(c,q,paquet) && avant_prix(c,q,"кожній кожному"))) {
            if (j == c->np || q > c->p[j]) return false;
            taille[j++] = &c->d[q];
        } else if (besoin) return false;
        else besoin = &c->d[q];
    }
    if (!besoin || j != c->np || dans(mot(c,besoin->fin),paquet)) return false;
    bool vendre = demande(c,"зароб* вируч*");
    if (!vendre && !demande(c,"кошту* витрат* заплат* заощад* економ* різниц*")) return false;
    if (dans(mot(c,besoin->fin),"днів дні") && !texte(c,"щодня щоночі")) return false;
    char total[180] = "";
    for (int i = 0; i < c->np; ++i) {
        char prix[64];
        snprintf(prix,sizeof prix,"%s(%s/%s)*%s",vendre ? "floor" : "ceil",
                 besoin->ref,taille[i]->ref,c->d[c->p[i]].ref);
        if (!ajouter(total,sizeof total,prix,i ? '-' : '+')) return false;
    }
    if (c->np == 1) strcpy(f->texte,total);
    else snprintf(f->texte,sizeof f->texte,"abs(%s)",total);
    return true;
}

static bool calculer(const Caisse *c, But but, Ligne *f)
{
    Tarif tarifs[6] = {0};
    bool utilise[MAX_DONNEES] = {0};
    bool reduit = c->nt == 1 && c->t[0] == c->nb-1 &&
                   avant_prix(c,c->t[0],remise) && c->d[c->t[0]].centimes <= 10000;
    if (c->nt && (!reduit || but != MONTANT)) return false;
    bool comparer = but == ECART || but == ECONOMIE;
    if (but == RESTE && (texte(c,"або решті") || c->nt)) return false;
    bool net = but == PROFIT || but == PERTE;
    int bases = 0, remises = 0, lies = 0;
    for (int i = 0; i < c->np; ++i) {
        Tarif *t = &tarifs[i];
        t->p = c->p[i];
        if (!lier(c,t,but,utilise)) return false;
        bases += t->argent;
        remises += t->rabais;
        lies += t->q >= 0;
    }
    /* Une quantité achetée puis revendue garde son unité.
       Une quantité par participant se multiplie par l'effectif. */
    if (net && c->np == 2 && c->nq == 2 && avant_prix(c,0,"кож*") &&
        avant_prix(c,c->q[1],"кож*") && apres_prix(c,c->p[0],piece) && apres_prix(c,c->p[1],piece)) {
        utilise[c->q[0]] = false;
        tarifs[0].q = tarifs[1].q = c->q[1];
        utilise[c->q[1]] = true;
    }
    int autre = -1;
    for (int i = 0; i < c->nq; ++i) {
        int q = c->q[i];
        if (utilise[q]) continue;
        if (autre >= 0) return false;
        autre = q;
    }
    /* Une distribution par personne multiplie le nombre de ventes.
       Les tarifs d'achat et de revente s'appliquent au même volume. */
    char facteur[32] = "";
    if (autre >= 0) {
        if (c->nq != 2 || !texte(c,piece)) return false;
        if ((c->np == 1 && lies == 1 && apres_prix(c,c->q[0],piece)) ||
            (net && c->np == 2 && tarifs[0].q == tarifs[1].q))
            snprintf(facteur,sizeof facteur,"*%s",c->d[autre].ref);
        else return false;
    }
    if (!lies && !reduit) return false;
    /* Pour une remise affichée en monnaie, la différence de prix
       et la réduction unitaire se cumulent sur les articles concernés. */
    if (but == ECONOMIE && c->np == 3 && c->nq == 2 && remises == 1 &&
        tarifs[0].q >= 0 && tarifs[1].q == -1 && tarifs[2].q >= 0 &&
        tarifs[2].rabais && avant_prix(c,c->p[1],"зараз тепер акційн*")) {
        snprintf(f->texte,sizeof f->texte,"(%s-%s)*%s+%s*%s",
                 c->d[c->p[0]].ref,c->d[c->p[1]].ref,c->d[tarifs[0].q].ref,
                 c->d[c->p[2]].ref,c->d[tarifs[2].q].ref);
        return true;
    }
    bool rendu = demande(c,"дал* дав переда*") && texte(c,"здач* решти");
    if (but == MONTANT && !reduit && !rendu && !*facteur &&
        !(c->np == 2 && remises && texte(c,"кешбек*")) &&
        !(c->np == 1 && texte(c,"день тиждень місяць щодня"))) return false;
    if (reduit && (demande(c,"зниж* зниз*") || texte(c,"друг* наступн*"))) return false;
    if (but == MONTANT && c->np == 1 && !*facteur && !reduit) {
        if (demande(c,"рік") && texte(c,"місяць")) strcpy(facteur,"*12");
        else if (demande(c,"тиждень") && texte(c,"день щодня") &&
                 !dans(mot(c,c->d[c->q[0]].fin),"днів дні")) strcpy(facteur,"*7");
        else if (demande(c,"травні липні серпні січні березні жовтні грудні") && texte(c,"день щодня")) strcpy(facteur,"*31");
        else if (demande(c,"квітні червні вересні листопаді") && texte(c,"день щодня")) strcpy(facteur,"*30");
        else return false;
    }
    if (*facteur && demande(c,"рік") && texte(c,"тиждень") && c->np == 1 && c->nq == 2)
        strcat(facteur,"*52");
    int64_t solde = 0;
    int cote = 0;
    bool partage = false;
    char somme[2][210] = {{0}};
    for (int i = 0; i < c->np; ++i) {
        Tarif *t = &tarifs[i];
        int p = t->p, q = t->q;
        const Donnee *prix = &c->d[p];
        int64_t montant = prix->centimes;
        if (q >= 0) {
            for (int j = 0; j < i; ++j) {
                if (tarifs[j].q == q) {
                    if (!comparer && !net && !t->rabais) return false;
                    partage = true;
                }
            }
            if (c->d[q].centimes % 100) return false;
            montant *= c->d[q].centimes/100;
            snprintf(t->montant,sizeof t->montant,"%s*%s%s",c->d[q].ref,prix->ref,facteur);
        } else strcpy(t->montant,prix->ref);
        if (but == RESTE) {
            solde += t->argent || t->rabais ? montant : -montant;
            cote = t->argent ? 0 : 1;
        } else if (net) {
            int debut = i ? c->d[c->p[i-1]].fin : 0;
            int action = prix->debut-1;
            while (action >= debut && !dans(mot(c,action),vente) && !dans(mot(c,action),achat))
                --action;
            if (action >= debut) t->recette = dans(mot(c,action),vente);
            else if (i && contient(c,debut,prix->debut,"отриму* отримав* кошту* вартіст*"))
                t->recette = true;
            else return false;
            cote = (t->recette == (but == PROFIT)) ? 0 : 1;
        } else if (comparer) {
            if (c->np == 2) cote = i;
            else if (c->np % 2 == 0 && (lies == c->np || texte(c,"авансов*"))) cote = i >= c->np/2;
            else if (c->np == 3 && tarifs[0].forfait && lies == 2) cote = i == 2;
            else if (c->np == 3 && tarifs[0].forfait && tarifs[1].forfait && lies == 1) cote = i != 0;
            else return false;
        } else if (q < 0 && !t->rabais && !t->forfait && !reduit)
            return false;
        if (!ajouter(somme[cote],sizeof somme[0],t->montant,t->rabais ? '-' : '+')) return false;
    }
    if (!*somme[0]) return false;
    if (but == RESTE) {
        if (!bases || !*somme[1] || solde < 0 || *facteur || remises) return false;
        snprintf(f->texte,sizeof f->texte,"%s-(%s)",somme[0],somme[1]);
    } else if (comparer) {
        if (!*somme[1] || remises || (but == ECONOMIE && !partage && !texte(c,"збитк*"))) return false;
        const char *duree = "";
        if (demande(c,"тиждень") && texte(c,"день щодня")) duree = "7*";
        snprintf(f->texte,sizeof f->texte,"%sabs((%s)-(%s))",duree,somme[0],somme[1]);
    } else if (net) {
        if (!*somme[1] || remises) return false;
        snprintf(f->texte,sizeof f->texte,"%s-(%s)",somme[0],somme[1]);
    } else if (reduit) {
        if (remises || (c->np > 1 && !texte(c,"все всього усі всі загальн*"))) return false;
        snprintf(f->texte,sizeof f->texte,"(%s)*(1-%s/100)",somme[0],c->d[c->t[0]].ref);
    } else {
        if (remises && *somme[0] == '-') return false;
        strcpy(f->texte,somme[0]);
    }
    return true;
}

int commerce(const char *texte_brut, size_t taille, Ligne *formule)
{
    Caisse c = {0};
    if (!texte_brut || !taille || !formule || !decouper(&c,texte_brut,taille) || !relever(&c))
        return 2;
    if (texte(&c,"половин* чверть третин* удвічі вдвічі рази разів утричі втричі дюжин* "
                 "подво* приблизн* відсотк* щомісяц* центрах центів копій*")) return 2;
    But but = objectif(&c);
    /* Un retrait périodique exige la conversion de la durée du récit. */
    if (but == RESTE && texte(&c,"знімає витрачає") && texte(&c,"кожного кожну щотижня щодня") &&
        texte(&c,"тижня тижні тижнів місяця місяці місяців років роки")) return 2;
    if (but != RESTE && texte(&c,"решту")) return 2;
    if (but == RESTE && !demande(&c,"решт* здач*") && !texte(&c,avoir)) return 2;
    if (!demande(&c,"кошту* витрат* витрач* заплат* вартіст* долар* євро грив* грош* "
                    "прибут* зароб* заощад* економ* зеконом* різниц* решт* здач* втрат*")) return 2;
    return lots(&c,but,formule) || calculer(&c,but,formule) ? 0 : 2;
}

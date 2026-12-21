/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* La caisse associe les articles à leurs prix. Les montants servent aussi à
   refuser une monnaie négative. Lean recalcule tout avec les valeurs du texte. */
enum { MAX_DONNEES = 16, MAX_ARTICLES = 6, QUANTITE, PRIX, TAUX };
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
        bool mot_en_cours = iswalpha(w) || w == L'\'';
        if (lettre && !mot_en_cours) c->texte[k++] = 0;
        if (mot_en_cours || symbole) {
            if (!lettre || symbole) c->mot[c->n++] = c->texte+k;
            char octets[MB_LEN_MAX];
            size_t m = wcrtomb(octets,(wchar_t)towlower(w),&sortie);
            if (m > 4) return false;
            memcpy(c->texte+k,octets,m);
            k += m;
            if (symbole) c->texte[k++] = 0;
        } else if (w == L'-') {
            size_t j=i;
            while (j<taille && s[j]==' ') ++j;
            if (j==taille || ((chiffre(s[j]) || s[j]=='$') &&
                (j==i || !c->n || dans(mot(c,c->n-1),"по за на кошту*")))) return false;
        } else if (!iswspace(w) && !wcschr(L".!?,:;—–«»\"",w)) return false;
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
        } else if (dans(s,"який яка якою яку") && dans(mot(c,i+1),"прибуток загальн* вартість сума"))
            c->question=i;
    }
    if (!c->devise || c->question < 0 || questions > 1) return false;
    for (int i=0;i<c->n;++i) {
        const char *s=mot(c,i);
        unsigned v=0;
        int lus=chiffre(*s) ? 1 : (int)lire_numeral(c->mot+i,(unsigned)(c->n-i),&v);
        if (!lus && dans(s,"двом трьом чотирьом")) {
            v = dans(s,"двом") ? 2 : dans(s,"трьом") ? 3 : 4;
            lus = 1;
        }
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
            d->centimes=centimes(s);
        } else {
            /* « Одна пара коштує ... » introduit le prix unitaire. */
            if (v==1 && d->nature==QUANTITE &&
                contient(c,d->fin,d->fin+4,"кошту*") && !dans(mot(c,i-1),"і та")) continue;
            snprintf(d->ref,sizeof d->ref,"%u",v);
            d->centimes = 100*(int64_t)v;
        }
        if (d->centimes <= 0 || d->centimes > 1000000000) return false;
        ++c->nb;
    }
    return slot && c->nb >= 2;
}

static const char *const piece = "кожен кожна кожне кожну кожний кожній кожного штуку одиницю";
static const char *const avoir = "має маю мав мала мали було було є почина* готівк* підготув* бюджет* рахунку";
static const char *const payer = "плат* сплат* оплат* заплат* витрат* витрач* кошту* вартіст* обійш*";
static const char *const rendre = "здач* решти решта залиш* лишил* поверне";
static const char *const vente = "продав* продаю* продає* продал* продат* продаст* перепрод* вируч*";
static const char *const achat = "куп* придба* покуп* замов*";

static int avant(const Caisse *c, int i) { return i ? c->d[i-1].fin : 0; }
static int apres(const Caisse *c, int i) { return i+1 < c->nb ? c->d[i+1].debut : c->n; }

static bool prix_unitaire(const Caisse *c, int i)
{
    const Donnee *d = &c->d[i];
    return dans(mot(c,d->debut-1),"по") ||
        contient(c,d->fin,d->fin+2,piece) ||
        (dans(mot(c,d->fin),"за на") &&
         !dans(mot(c,d->fin+1),"все обидва обидві всі") &&
         d->fin+1 < apres(c,i));
}

/* Rapprocher un article et un tarif par le nom commun, la variété ou la
   couleur. Un même prix ne peut être retenu deux fois. */
static bool meme(const char *a, const char *b)
{
    if (!strcmp(a,b)) return true;
    char x[64], y[64];
    if ((nom_vesum(a,'m',x) || nom_vesum(a,'f',x) || nom_vesum(a,'s',x)) &&
        (nom_vesum(b,'m',y) || nom_vesum(b,'f',y) || nom_vesum(b,'s',y)) &&
        !strcmp(x,y)) return true;
    size_t n = strlen(a), m = strlen(b);
    size_t k = n > m ? n : m;
    return k >= 10 && !strncmp(a,b,k-4);
}

static int correspondances(const Caisse *c, int q, int p)
{
    const Donnee *prix=c->d+p;
    int a=avant(c,p), b=prix->debut;
    if (dans(mot(c,prix->fin),"для на") && !dans(mot(c,prix->fin+1),"день тиждень")) {
        a=prix->fin+1;
        b=apres(c,p);
        for (int j=a+1;j<b;++j)
            if (c->rupture[j] || dans(mot(c,j),"і та а якщо")) { b=j; break; }
    } else {
        for (int j=b-1;j>=a;--j)
            if (c->rupture[j]) { a=j; break; }
    }
    int score=0, fin=apres(c,q);
    for (int i=c->d[q].fin; i<fin && i<c->d[q].fin+4; ++i) {
        const char *s=mot(c,i);
        if (c->rupture[i] || dans(s,"і та а чи або якщо")) break;
        if (dans(s,"фунт* кілограм* пара пари пар пакет* дюжин* кілометр* грам*")) continue;
        if ((strlen(s)<5 && !dans(mot(c,i-1),"типу")) ||
            dans(s,"для кожн* яких разом кошту* ціна все")) continue;
        for (int j=b-1; j>=a && j>=b-7; --j) {
            if (dans(mot(c,j),"і та а якщо")) break;
            if (meme(s,mot(c,j))) { ++score; break; }
        }
    }
    return score;
}

typedef struct {
    char somme[224];
    int64_t centimes;
    int articles;
} Panier;

static bool ajouter(Panier *p, const Donnee *q, const Donnee *prix)
{
    if (p->articles == MAX_ARTICLES) return false;
    int64_t valeur=prix->centimes;
    if (q) {
        if (q->centimes%100) return false;
        valeur *= q->centimes/100;
    }
    size_t n=strlen(p->somme);
    int k=snprintf(p->somme+n,sizeof p->somme-n,"%s%s%s%s",n?"+":"",
                   q?q->ref:"",q?"*":"",prix->ref);
    if (k<0 || (size_t)k>=sizeof p->somme-n) return false;
    p->centimes += valeur;
    ++p->articles;
    return true;
}

/* Deux listes distinctes, par exemple tarifs suivis du contenu du panier.
   En cas d'égalité, ne pas choisir d'après l'ordre d'apparition. */
static bool associer(const Caisse *c, int debut, int fin, Panier *p)
{
    int n = (fin-debut)/2;
    if (n < 2 || n > MAX_ARTICLES || 2*n!=fin-debut) return false;
    int q = c->d[debut].nature==QUANTITE ? debut : debut+n;
    int prix = q==debut ? debut+n : debut;
    for (int i=0;i<n;++i)
        if (c->d[q+i].nature!=QUANTITE || c->d[prix+i].nature!=PRIX) return false;

    /* Un état par ensemble de tarifs déjà associés. Conserver les ex aequo
       pour rejeter les catalogues dont les libellés restent ambigus. */
    struct Etat { int score, precedent, choix, chemins; };
    struct Etat etats[1 << MAX_ARTICLES]={{.chemins=1}};
    int dernier=(1<<n)-1;
    int accord[MAX_ARTICLES][MAX_ARTICLES];
    for (int i=0;i<n;++i)
        for (int j=0;j<n;++j) accord[i][j]=correspondances(c,q+i,prix+j);
    for (int masque=0;masque<dernier;++masque) {
        struct Etat courant=etats[masque];
        if (!courant.chemins) continue;
        int i=0;
        for (int t=masque;t;t>>=1) i+=t&1;
        for (int j=0;j<n;++j) {
            if ((masque&(1<<j)) || !accord[i][j]) continue;
            struct Etat *prochain=&etats[masque|(1<<j)];
            int score=courant.score+accord[i][j];
            if (score>prochain->score)
                *prochain=(struct Etat){score,masque,j,courant.chemins};
            else if (score==prochain->score) prochain->chemins+=courant.chemins;
        }
    }
    if (etats[dernier].chemins!=1) return false;
    int choix[MAX_ARTICLES]={0};
    for (int i=n-1;i>=0;--i) {
        choix[i]=etats[dernier].choix;
        dernier=etats[dernier].precedent;
    }
    for (int i=0;i<n;++i)
        if (!ajouter(p,&c->d[q+i],&c->d[prix+choix[i]])) return false;
    return true;
}

/* Ticket de caisse dans l'ordre des achats. Une dépense fixe est admise
   entre deux produits. Une quantité sans prix unitaire bloque le calcul. */
static bool ticket(const Caisse *c, int debut, int fin, Panier *p)
{
    const Donnee *d=c->d;
    for (int i=debut;i<fin;++i) {
        if (d[i].nature==PRIX) {
            if (dans(mot(c,d[i].debut-1),"по") || dans(mot(c,d[i].fin),piece) ||
                !(contient(c,avant(c,i),d[i].debut,payer) ||
                  contient(c,avant(c,i),d[i].debut,"ціна ціною") ||
                  contient(c,avant(c,i),d[i].debut,"за обійш* вартіст* придба* куп* ще") ||
                  (i>debut && contient(c,avant(c,i),d[i].debut,"і та а") &&
                   contient(c,0,d[i].debut,payer)))) return false;
            if (!ajouter(p,NULL,d+i)) return false;
            continue;
        }
        if (d[i].nature!=QUANTITE || i+1>=fin || d[i+1].nature!=PRIX) return false;
        if (!prix_unitaire(c,i+1) && !(d[i].centimes==100 && dans(mot(c,d[i+1].debut-1),"за")) &&
            !contient(c,d[i].fin,d[i+1].debut,piece)) return false;
        if (contient(c,d[i].fin,d[i+1].debut,"зниж* витрат* кожні зібрав*")) return false;
        for (int j=debut;j<i;++j)
            if (d[j].nature==QUANTITE && meme(mot(c,d[j].fin),mot(c,d[i].fin)) &&
                d[j].fin+1<d[j+1].debut && dans(mot(c,d[j].fin+1),"по") &&
                dans(mot(c,d[i].fin+1),"по")) return false;
        if (!ajouter(p,d+i,d+i+1)) return false;
        ++i;
    }
    return p->articles > 0;
}

static bool remplir(const Caisse *c, int debut, int fin, Panier *p)
{
    if (debut>=fin) return false;
    if (fin-debut >=4 && c->d[debut].nature==c->d[debut+1].nature &&
        c->d[debut].nature!=c->d[fin-1].nature) return associer(c,debut,fin,p);
    return ticket(c,debut,fin,p);
}

/* Refuser le cumul si plusieurs acheteurs sont évoqués sans demande de
   total commun, ou si la question ne porte que sur un article du ticket. */
static bool entier(const Caisse *c, int debut, int fin, bool ensemble)
{
    bool precedent=false;
    for (int i=0;i<c->question && !ensemble;++i) {
        if (!dans(mot(c,i),"купив купила купили купує купують придбав придбала")) continue;
        if (precedent && !dans(mot(c,i-1),"він вона також потім ще і та")) return false;
        precedent=true;
    }
    for (int i=c->question+1;i<c->n;++i) {
        if (!dans(mot(c,i),"на за")) continue;
        const char *cible=mot(c,i+1);
        if (!*cible || chiffre(*cible)) continue;
        for (int j=debut;j<fin;++j) {
            if (c->d[j].nature!=QUANTITE) continue;
            const char *article=mot(c,c->d[j].fin);
            if (*article && meme(cible,article)) return false;
        }
    }
    return true;
}

/* Somme, frais proportionnels, frais fixes, puis monnaie rendue. */
static bool facture(const Caisse *c, Ligne *f)
{
    int q=c->question, debut=0, fin=c->nb;
    const Donnee *d=c->d;
    bool monnaie=contient(c,q,c->n,rendre);
    bool gagne=contient(c,q,c->n,"зароб* вируч* зібрав* отрим*");
    bool vend=contient(c,0,q,vente) || contient(c,q,c->n,"продаж*"), achete=contient(c,0,q,achat);
    if (!monnaie && !contient(c,q,c->n,payer) && !(vend && gagne) && !contient(c,q,c->n,"рахунку рахунок")) return false;
    if (contient(c,q,q+2,"вироб* товар* речей штук днів рок* місяц* пар чого") ||
        (monnaie && !contient(c,q,c->n,"грошей решти здачі грив* грн долар* євро залишок")) ||
        contient(c,0,c->n,"менше більше інш* порівну половин* раз рази разів обмін* крім другу друге другий "
                           "прибут* залеж* тиж* день щод* годин* безкоштовн* заощадить")) return false;
    bool ensemble=contient(c,q,c->n,"всього загал* всі всіх разом обидва все");
    if (contient(c,q,c->n,"кошту*") && !ensemble &&
        !contient(c,q,c->n,"замовлен*") && d[c->nb-1].debut < q) return false;
    if (contient(c,q,c->n,"кошту*") && d[c->nb-1].nature==PRIX &&
        d[c->nb-1].debut>q && !ensemble) return false;

    const Donnee *budget=NULL,*remise=NULL,*taux=NULL,*frais=NULL;
    if (monnaie && d[fin-1].nature==PRIX &&
        contient(c,avant(c,fin-1),d[fin-1].debut,"дав дала дали дає здав здала заплат* оплат* плат* сплат* почина* касиру купюр*")) {
        budget=&d[--fin];
    } else if (d[0].nature==PRIX && contient(c,0,d[0].debut,avoir) &&
               !contient(c,0,d[0].debut,payer)) {
        if (monnaie) budget=&d[0];
        else if (!achete) return false;
        ++debut;
    }
    if (monnaie && !budget) return false;
    if (fin<=debut) return false;
    if (d[fin-1].nature==PRIX && contient(c,avant(c,fin-1),apres(c,fin-1),"чай чайов* доставк*")) frais=d+--fin;
    if (fin>debut && d[fin-1].nature==PRIX && contient(c,avant(c,fin-1),d[fin-1].debut,"купон знижк*"))
        remise=d+--fin;
    if (fin>debut && d[fin-1].nature==TAUX) taux=d+--fin;
    else if (fin>debut && d[debut].nature==TAUX) taux=d+debut++;
    bool baisse=contient(c,0,c->n,"знижк*");
    if (taux && !baisse && !contient(c,0,c->n,"подат* доставк* страхув* надбав* чайов* вища")) return false;
    if (taux && (taux->centimes>10000 || contient(c,0,c->n,"непродовольч* продовольч* харчов* нехарчов* окрем*"))) return false;
    if (fin<=debut || (fin-debut<3 && !budget && !remise && !taux)) return false;
    Panier p={0};
    if (!remplir(c,debut,fin,&p)) return false;
    bool catalogue = fin-debut>=4 && d[debut].nature==d[debut+1].nature &&
                     d[debut].nature!=d[fin-1].nature;
    if (!catalogue && vend && achete) return false;
    if (!catalogue && p.articles>1 && !entier(c,debut,fin,ensemble)) return false;
    if (!catalogue && !ensemble && !monnaie && !taux &&
        contient(c,0,q,"а") && !contient(c,q,c->n,"вже")) return false;
    if (!catalogue && contient(c,0,q,"для") && contient(c,0,q,"вартість")) return false;
    if (budget && taux && baisse && !frais && !remise && p.centimes<=1000000000) {
        if (budget->centimes*10000 < p.centimes*(10000-taux->centimes)) return false;
        snprintf(f->texte,sizeof f->texte,"%s-(%s)*(1-%s/100)",budget->ref,p.somme,taux->ref);
        return true;
    }
    if (budget && (taux || frais || remise || budget->centimes < p.centimes)) return false;
    if (remise && (taux || frais || remise->centimes > p.centimes)) return false;
    if (taux) {
        if (p.articles==1 && !frais && fin-debut<2) return false;
        snprintf(f->texte,sizeof f->texte,"(%s)*(1%c%s/100)%s%s",p.somme,
                 baisse?'-':'+',taux->ref,frais?"+":"",frais?frais->ref:"");
    } else if (budget) snprintf(f->texte,sizeof f->texte,"%s-(%s)",budget->ref,p.somme);
    else if (remise) snprintf(f->texte,sizeof f->texte,"(%s)-%s",p.somme,remise->ref);
    else snprintf(f->texte,sizeof f->texte,"%s%s%s",p.somme,frais?"+":"",frais?frais->ref:"");
    return true;
}

/* Constituer les entrées et les dépenses avant de calculer le solde. */
static bool mouvements(const Caisse *c, Ligne *f)
{
    int q=c->question, n=c->nb;
    const Donnee *d=c->d;
    bool manque=contient(c,q,c->n,"потрібно бракує вистачає") && contient(c,q,c->n,"ще");
    bool profit=contient(c,q,c->n,"прибут*");
    bool solde=contient(c,q,c->n,"грошей долар* гривн* грн євро") &&
               contient(c,q,c->n,"залиш* лишил*");
    if (n<3 || (!manque && !profit && !solde) || d[n-1].debut>=q) return false;
    if (solde && !contient(c,q,q+5,"грошей долар* гривн* грн євро")) return false;
    if (contient(c,0,c->n,"раніше кожного двічі вдвічі більше менше половин* щод* "
                         "годин* кожною насправді рази разів обмін* тиж* кредит* зниж*")) return false;
    Panier actifs={0}, passifs={0};
    Panier *sens=NULL;
    for (int i=0;i<n;++i) {
        const Donnee *quantite=NULL;
        int a=avant(c,i), b=d[i].debut;
        if (d[i].nature==QUANTITE) {
            quantite=d+i++;
            if (i>=n || !prix_unitaire(c,i)) return false;
        }
        if (d[i].nature!=PRIX) return false;
        if (contient(c,a,b,vente) || contient(c,a,b,"отрима* зароби* заощадив заощадила")) sens=&actifs;
        else if (contient(c,a,b,"витрат* витрач* куп* придба* заплат* відда* замов*")) sens=&passifs;
        else if (contient(c,a,b,avoir) && !quantite) sens=&actifs;
        else if (contient(c,a,b,"дав дала дали подарува*")) {
            if (quantite && !contient(c,d[i].fin,d[i].fin+2,"кожній кожному")) return false;
            sens=quantite ? &passifs : &actifs;
        } else if (contient(c,a,b,"кошту*")) sens=&passifs;
        else if (!contient(c,a,b,"і та ще потім")) return false;
        if (!sens || !ajouter(sens,quantite,d+i)) return false;
    }
    if (!actifs.articles || !passifs.articles) return false;
    if (manque)
        snprintf(f->texte,sizeof f->texte,"max(0,(%s)-(%s))",passifs.somme,actifs.somme);
    else if (solde && actifs.centimes < passifs.centimes) return false;
    else snprintf(f->texte,sizeof f->texte,"(%s)-(%s)",actifs.somme,passifs.somme);
    return true;
}

/* Deux tarifs explicites pour le même lot. Retirer le coût d'acquisition
   une seule fois, même si les articles ont été revendus en plusieurs fois. */
static bool marge(const Caisse *c, Ligne *f)
{
    const Donnee *d=c->d;
    int q=c->question, n=c->nb;
    if (!contient(c,0,c->n,"прибут*") || !contient(c,0,c->n,vente)) return false;
    if (n==4 && d[0].nature==PRIX && d[1].nature==PRIX &&
        d[2].nature==PRIX && d[3].nature==PRIX &&
        contient(c,d[1].fin,d[2].debut,"прибут*") &&
        contient(c,d[2].fin,d[3].debut,"продаж* продав* прода*") &&
        prix_unitaire(c,0) && prix_unitaire(c,3) &&
        contient(c,d[0].fin,d[1].debut,piece) && d[3].centimes>d[0].centimes+d[1].centimes &&
        d[2].centimes%(d[3].centimes-d[0].centimes-d[1].centimes)==0)
        snprintf(f->texte,sizeof f->texte,"%s/(%s-%s-%s)",d[2].ref,d[3].ref,d[0].ref,d[1].ref);
    else if (n==3 && d[0].nature==PRIX && d[1].nature==PRIX && d[2].nature==TAUX &&
        contient(c,d[0].fin,d[1].debut,"витрат* витрач*") &&
        contient(c,avant(c,2),d[2].debut,"підвищ* зрос* збільши*") &&
        contient(c,avant(c,2),d[2].debut,"вартість ціну ціна"))
        snprintf(f->texte,sizeof f->texte,"%s*%s/100-%s",d[0].ref,d[2].ref,d[1].ref);
    else if (n==3 && d[0].nature==QUANTITE && d[1].nature==PRIX && d[2].nature==TAUX &&
        contient(c,d[1].fin,d[2].debut,"прибут*") && contient(c,q,c->n,piece) &&
        contient(c,q,c->n,"кошту*") && !prix_unitaire(c,1))
        snprintf(f->texte,sizeof f->texte,"%s*(1+%s/100)/%s",d[1].ref,d[2].ref,d[0].ref);
    else if (n==4 && d[0].nature==QUANTITE && d[1].nature==QUANTITE &&
        d[2].nature==PRIX && d[3].nature==PRIX && dans(mot(c,d[1].debut-1),"по") &&
        contient(c,avant(c,3),d[3].debut,vente) && prix_unitaire(c,2) && prix_unitaire(c,3))
        snprintf(f->texte,sizeof f->texte,"%s*%s*(%s-%s)",d[0].ref,d[1].ref,d[3].ref,d[2].ref);
    else if (n==3 && d[0].nature==QUANTITE && d[1].nature==PRIX && d[2].nature==PRIX &&
        contient(c,d[1].fin,d[2].debut,vente) && prix_unitaire(c,2) &&
        contient(c,0,d[0].debut,achat))
        snprintf(f->texte,sizeof f->texte,"%s*%s-%s%s%s",d[0].ref,d[2].ref,
                 prix_unitaire(c,1)?d[0].ref:"",prix_unitaire(c,1)?"*":"",d[1].ref);
    else if (n==5 && d[0].nature==QUANTITE && d[1].nature==PRIX && d[2].nature==QUANTITE &&
        d[3].nature==PRIX && d[4].nature==PRIX && contient(c,d[1].fin,d[2].debut,vente) &&
        contient(c,d[3].fin,d[4].debut,"решт* залиш*") && d[0].centimes>=d[2].centimes &&
        prix_unitaire(c,4))
        snprintf(f->texte,sizeof f->texte,"%s*%s+(%s-%s)*%s-%s%s%s",
                 d[2].ref,d[3].ref,d[0].ref,d[2].ref,d[4].ref,
                 prix_unitaire(c,1)?d[0].ref:"",prix_unitaire(c,1)?"*":"",d[1].ref);
    else return false;
    return true;
}

/* Quand le reçu donne le total et que le prix ou la quantité d'un article
   manque, commencer par isoler sa contribution au total. */
static bool inconnu(const Caisse *c, Ligne *f)
{
    int n=c->nb, q=c->question;
    if (n<3 || contient(c,0,c->n,"рази разів менше більше порівну половин* зниж*")) return false;
    const Donnee *d=c->d;
    Panier p={0};
    if (d[n-1].nature==PRIX && d[n-2].nature==PRIX && d[n-2].debut<q && q<d[n-1].debut &&
        contient(c,avant(c,n-2),d[n-2].debut,"загалом всього разом") &&
        contient(c,avant(c,n-2),d[n-2].debut,payer) &&
        contient(c,q,d[n-1].debut,piece) && contient(c,q,d[n-1].debut,"кошту*") &&
        remplir(c,0,n-2,&p) && d[n-2].centimes >= p.centimes &&
        (d[n-2].centimes-p.centimes)%d[n-1].centimes==0) {
        snprintf(f->texte,sizeof f->texte,"(%s-(%s))/%s",d[n-2].ref,p.somme,d[n-1].ref);
        return true;
    }
    if (d[n-1].nature==PRIX && d[n-2].nature==QUANTITE && d[n-1].debut<q &&
        contient(c,avant(c,n-1),d[n-1].debut,"загалом всього цілому") &&
        contient(c,q,c->n,"продати") && contient(c,q,c->n,piece) &&
        remplir(c,0,n-2,&p) && d[n-1].centimes >= p.centimes) {
        snprintf(f->texte,sizeof f->texte,"(%s-(%s))/%s",d[n-1].ref,p.somme,d[n-2].ref);
        return true;
    }
    if (d[0].nature==PRIX && contient(c,0,d[0].debut,"витратив витратила сплатив сплатила") &&
        contient(c,d[0].fin,d[1].debut,achat) &&
        dans(mot(c,q+1),"коштував коштувала коштувало") &&
        !contient(c,q,c->n,"все всього разом") && remplir(c,1,n,&p) &&
        d[0].centimes >= p.centimes) {
        snprintf(f->texte,sizeof f->texte,"%s-(%s)",d[0].ref,p.somme);
        return true;
    }
    return false;
}

/* Pour financer une dépense, distinguer la somme déjà mise de côté
   du montant épargné à chaque période. */
static bool epargne(const Caisse *c, Ligne *f)
{
    int n=c->nb, q=c->question;
    const Donnee *d=c->d;
    if (n!=3 || d[0].nature!=PRIX || d[1].nature!=PRIX || d[2].nature!=PRIX ||
        !dans(mot(c,q+1),"днів тижнів місяців років") ||
        !contient(c,0,c->n,"відклад* заощад*")) return false;
    int periode=-1, prix=-1, reserve=-1;
    for (int i=0;i<n;++i) {
        if (contient(c,d[i].fin,d[i].fin+2,"щодня щотижня щомісяця щороку день тиждень місяць рік"))
            periode=i;
        else if (contient(c,avant(c,i),d[i].debut,"кошту* вартіст* ціна")) prix=i;
        else if (contient(c,avant(c,i),d[i].debut,avoir)) reserve=i;
    }
    if (periode<0 || prix<0 || reserve<0) return false;
    const char *attendu = dans(mot(c,q+1),"днів") ? "день щодня" :
                          dans(mot(c,q+1),"тижнів") ? "тиждень щотижня" :
                          dans(mot(c,q+1),"місяців") ? "місяць щомісяця" : "рік щороку";
    if (!contient(c,d[periode].fin,d[periode].fin+2,attendu)) return false;
    snprintf(f->texte,sizeof f->texte,"ceil(max(0,%s-%s)/%s)",d[prix].ref,d[reserve].ref,d[periode].ref);
    return true;
}

/* Une somme permet d'acheter un nombre entier de lots.
   À l'inverse, une demande peut nécessiter un dernier lot incomplet. */
static bool lots(const Caisse *c, Ligne *f)
{
    int n=c->nb, q=c->question;
    const Donnee *d=c->d;
    if (n<3 || d[n-1].nature!=PRIX || contient(c,0,c->n,"більше менше відсот* половин* "
        "вдвічі зниж* щод* безкоштовн* прибут*")) return false;
    Panier p={0};
    if (dans(mot(c,q+1),"разів") && contient(c,q,c->n,"може можна можу") &&
        contient(c,avant(c,n-1),d[n-1].debut,avoir) && remplir(c,0,n-1,&p)) {
        snprintf(f->texte,sizeof f->texte,"floor(%s/(%s))",d[n-1].ref,p.somme);
        return true;
    }
    if (n==3 && d[0].nature==PRIX && d[1].nature==PRIX && d[1].centimes>=d[0].centimes &&
        contient(c,d[0].fin,d[1].debut,avoir) && contient(c,d[1].fin,d[2].debut,"решту залишок") &&
        prix_unitaire(c,2) && contient(c,q,c->n,"купив купила придбав придбала")) {
        snprintf(f->texte,sizeof f->texte,"floor((%s-%s)/%s)",d[1].ref,d[0].ref,d[2].ref);
        return true;
    }
    if (n==3 && d[0].nature==QUANTITE && d[1].nature==QUANTITE &&
        contient(c,d[0].fin,d[1].debut,"упаков* короб* пач*") &&
        contient(c,d[0].fin,d[1].debut,"містить по вміщує") && contient(c,q,c->n,payer) &&
        meme(mot(c,d[0].fin),mot(c,d[1].fin)))
        snprintf(f->texte,sizeof f->texte,"ceil(%s/%s)*%s",d[0].ref,d[1].ref,d[2].ref);
    else if (n==5 && d[0].nature==QUANTITE && d[1].nature==QUANTITE &&
             d[2].nature==QUANTITE && d[3].nature==QUANTITE &&
             contient(c,d[0].fin,d[1].debut,"кожен кожн*") && contient(c,d[1].fin,d[2].debut,"залиш* є має") &&
             contient(c,d[2].fin,d[3].debut,"упаков* короб* пач*") && contient(c,q,c->n,payer) &&
             meme(mot(c,d[1].fin),mot(c,d[2].fin)) && meme(mot(c,d[1].fin),mot(c,d[3].fin)))
        snprintf(f->texte,sizeof f->texte,"ceil(max(0,%s*%s-%s)/%s)*%s",
                 d[0].ref,d[1].ref,d[2].ref,d[3].ref,d[4].ref);
    else return false;
    return true;
}

/* Deux paniers à prix unitaires, comparés en monnaie ou en pourcentage. */
static bool comparer(const Caisse *c, Ligne *f)
{
    int q=c->question;
    const Donnee *d=c->d;
    int debut = c->nb==5 && d[0].nature==QUANTITE && d[0].centimes==200 &&
        contient(c,d[0].fin,d[1].debut,"разом обидва обидві") ? 1 : 0;
    d+=debut;
    if (c->nb-debut!=4 || d[0].nature!=QUANTITE || d[1].nature!=PRIX ||
        d[2].nature!=QUANTITE || d[3].nature!=PRIX || d[3].debut>=q ||
        !prix_unitaire(c,debut+1) || !prix_unitaire(c,debut+3) ||
        !contient(c,q,c->n,"більше менше різниц*") ||
        !contient(c,q,c->n,"витрат* заплат* зароб*") ||
        contient(c,0,q,"більше менше щодн* зниж* удвічі")) return false;
    if (contient(c,q,c->n,"відсот* процент*")) {
        if (!contient(c,0,d[0].debut,"раніше раніш*") || !contient(c,q,c->n,"тепер зараз")) return false;
        snprintf(f->texte,sizeof f->texte,"100*abs(%s*%s-%s*%s)/(%s*%s)",
                 d[0].ref,d[1].ref,d[2].ref,d[3].ref,d[0].ref,d[1].ref);
    } else snprintf(f->texte,sizeof f->texte,"abs(%s*%s-%s*%s)",
                    d[0].ref,d[1].ref,d[2].ref,d[3].ref);
    return true;
}

/* Plusieurs lots identiques, ou un effectif ventilé en groupes. */
static bool lots_identiques(const Caisse *c, Ligne *f)
{
    int n=c->nb, q=c->question;
    const Donnee *d=c->d;
    if (n<3 || d[0].nature!=QUANTITE || d[1].nature!=QUANTITE ||
        (!contient(c,0,c->n,achat) && !contient(c,0,c->n,"запроси* замов*")) ||
        contient(c,0,c->n,"зниж* націнк* половин* двічі тиж* день")) return false;
    bool monnaie=contient(c,q,c->n,"здачі решти");
    if (!monnaie && !contient(c,q,c->n,payer)) return false;
    if (n==3+monnaie && d[2].nature==PRIX &&
        contient(c,d[0].fin,d[1].debut,"кожен кожн* по") &&
        contient(c,d[1].fin,d[2].debut,"кожен кожн* один одна одне") &&
        contient(c,d[1].fin,d[2].debut,"кошту*") &&
        (correspondances(c,0,2) || correspondances(c,1,2))) {
        if (monnaie && (d[3].nature!=PRIX || !contient(c,d[2].fin,d[3].debut,"оплат* заплат* дав дала") ||
            d[0].centimes%100 || d[1].centimes%100 || d[0].centimes/100*d[1].centimes/100 >
            d[3].centimes/d[2].centimes)) return false;
        snprintf(f->texte,sizeof f->texte,"%s%s%s*%s*%s",monnaie?d[3].ref:"",monnaie?"-":"",
                 d[0].ref,d[1].ref,d[2].ref);
        return true;
    }
    if (!monnaie && n>=5 && n%2 && contient(c,q,c->n,"всього загал* всі всіх разом обидва все")) {
        int64_t total=0;
        for (int i=1;i<n;i+=2) {
            if (d[i].nature!=QUANTITE || d[i+1].nature!=PRIX ||
                !meme(mot(c,d[0].fin),mot(c,d[i].fin))) return false;
            total+=d[i].centimes;
        }
        Panier p={0};
        if (total!=d[0].centimes || !ticket(c,1,n,&p)) return false;
        strcpy(f->texte,p.somme);
        return true;
    }
    return false;
}

/* Premier exercice bénéficiaire après amortissement des frais initiaux. */
static bool amortissement(const Caisse *c, Ligne *f)
{
    const Donnee *d=c->d;
    if (c->nb!=4 || d[0].nature!=PRIX || d[1].nature!=QUANTITE || d[2].nature!=PRIX ||
        d[3].nature!=PRIX || d[1].centimes%100 || d[1].centimes/100*d[2].centimes<=d[3].centimes ||
        !prix_unitaire(c,2) || !contient(c,d[0].fin,d[1].debut,"щорічн* щороку") ||
        !contient(c,d[2].fin,d[3].debut,"щорічн* щороку") ||
        !contient(c,d[1].fin,d[2].debut,vente) || !contient(c,d[2].fin,d[3].debut,"витрат*") ||
        !dans(mot(c,c->question+1),"років") || !contient(c,c->question,c->n,"зароб* прибут*"))
        return false;
    snprintf(f->texte,sizeof f->texte,"floor(%s/(%s*%s-%s))+1",d[0].ref,d[1].ref,d[2].ref,d[3].ref);
    return true;
}

/* Le prix total moins l'épargne donne la somme à gagner.
   Sans taux horaire, conserver un paramètre libre après le dernier montant. */
static bool financement(const Caisse *c, Ligne *f)
{
    int q = c->question;
    if (!dans(mot(c,q+1),"годин години") ||
        !contient(c,q,c->n,"працюва* відпрацюва* попрацюва*") ||
        !contient(c,0,c->n,achat) || contient(c,0,c->n,"зниж* щод* щотиж* позич* подат*")) return false;
    int64_t total = 0, epargne = 0;
    char somme[2*MAX_DONNEES+1], mise = 0, taux = 0;
    int n = 0;
    for (int i = 0; i < c->nb; ++i) {
        const Donnee *d = &c->d[i];
        if (d->nature != PRIX || d->ref[0] != 'a'+i || d->debut >= q) return false;
        if (dans(mot(c,d->fin),"за на") && dans(mot(c,d->fin+1),"годину")) {
            if (taux) return false;
            taux = d->ref[0];
        } else if (contient(c,avant(c,i),d->debut,"заощади* заощадж* відклав відклала накопич*")) {
            if (mise) return false;
            mise = d->ref[0];
            epargne = d->centimes;
        } else {
            if (!contient(c,avant(c,i),d->debut,"за кошту* вартіст* ціна") ||
                prix_unitaire(c,i)) return false;
            if (n) somme[n++] = '+';
            somme[n++] = d->ref[0];
            total += d->centimes;
        }
    }
    if (total <= epargne || !mise) return false;
    somme[n] = 0;
    snprintf(f->texte,sizeof f->texte,"%s(%s-%c)/%c",
             taux ? "" : "?libre ",somme,mise,taux ? taux : 'a'+c->nb);
    return true;
}

int achats(const char *texte, size_t taille, Ligne *formule)
{
    Caisse c={0};
    if (!texte || !formule || !taille || taille>=LIGNE || !decouper(&c,texte,taille) || !relever(&c)) return 2;
    if (contient(&c,0,c.n,"округл* цілих інші половин* вдвічі утричі подвій* безкоштовн* "
                         "не ані відсоткова або чи")) return 2;
    return (financement(&c,formule) || amortissement(&c,formule) || comparer(&c,formule) || lots(&c,formule) ||
            lots_identiques(&c,formule) || epargne(&c,formule) || marge(&c,formule) ||
            inconnu(&c,formule) || mouvements(&c,formule) || facture(&c,formule)) ? 0 : 2;
}

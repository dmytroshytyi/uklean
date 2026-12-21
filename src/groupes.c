/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Chaque quantité porte une unité issue de VESUM. Les rôles permettent
   de distinguer trois boîtes de quatre feutres et trois feutres de plus. */
enum { FAITS = 12 };
typedef struct {
    int debut, fin;
    const char *nom;
    char val[8];
    long long valeur;
} Quantite;

typedef struct {
    char texte[LIGNE], nom[MOTS][64];
    const char *m[MOTS], *cible;
    int n, nb, q;
    unsigned nombres[FAITS];
    Quantite f[FAITS];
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

static bool meme(const char *a, const char *b)
{
    return *a && !strcmp(a,b);
}

static bool cite(const Enonce *e, int debut, int fin, const char *nom)
{
    if (!*nom) return false;
    for (int i = debut; i < fin && i < e->n; ++i)
        if (meme(e->nom[i],nom)) return true;
    return false;
}

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

/* Conserver les frontières des phrases et les cardinaux en lettres.
   Les montants, fractions et pourcentages ont leurs propres lecteurs. */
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
                if (s[i++] != ',' || v >= 1000) return false;
                for (int j = 0; j < 3; ++j) {
                    if (i >= taille || !chiffre(s[i])) return false;
                    v = 10*v+(unsigned)(s[i++]-'0');
                }
                if (i < taille && chiffre(s[i])) return false;
            }
            if (slot == FAITS) return false;
            e->nombres[slot++] = v;
            continue;
        }
        wchar_t c;
        size_t lu = mbrtowc(&c,s+i,taille-i,&entree);
        if (!lu || lu > taille-i) return false;
        i += lu;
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

static void identifier(const char *s, char nom[64])
{
    if (est(s,"останній останнє останні останнього своїми столові загальну кількість "
              "своїх свої його їх її по ще є було були має мали однаков* різн* "
              "звичайн* окрем* нових нові старих зелені сині червоні маленьк* "
              "велик* інші кож* і й та в у на з із для до між всього разом усього загалом")) return;
    if (est(s,"осіб особа особи люди людина людей людини")) strcpy(nom,"людина");
    else if (est(s,"дітей дитина діти дитині дітьми")) strcpy(nom,"дитина");
    else if (est(s,"троє двоє чотирма трьом двом")) return;
    else if (est(s,"курка курки курей курчат курча")) strcpy(nom,"курка");
    else if (est(s,"пара пари пар")) strcpy(nom,"пара");
    else if (est(s,"квіти квітів квітки квітка")) strcpy(nom,"квітка");
    else if (est(s,"частини частина частин")) strcpy(nom,"частина");
    else if (est(s,"учень учні учнів учневі учням учнями")) strcpy(nom,"учень");
    else if (est(s,"ніжками")) strcpy(nom,"ніжка");
    else if (est(s,"пелюстками")) strcpy(nom,"пелюстка");
    else if (est(s,"бочки бочок бочка")) strcpy(nom,"бочка");
    else if (est(s,"цукерок цукерка цукерки цукерку")) strcpy(nom,"цукерка");
    else if (!nom_vesum(s,'m',nom) && !nom_vesum(s,'f',nom) && !nom_vesum(s,'s',nom))
        nom_vesum(s,'l',nom);
}

/* Autoriser quelques adjectifs entre le nombre et le nom, sans franchir
   une proposition, un nouveau nombre ou une préposition. */
static const char *objet(const Enonce *e, int i)
{
    for (int j = i; j < i+4 && j < e->n; ++j) {
        if (est(e->m[j],", . : 1 і та й а до у в на з із для між по якщо")) break;
        if (*e->nom[j]) return e->nom[j];
        if (nom_vesum(e->m[j],'v',NULL) && !est(e->m[j],"має мають було є")) break;
    }
    return "";
}

static bool decouper(Enonce *e, const char *texte, size_t taille)
{
    if (!separer(e,texte,taille)) return false;
    e->q = -1;
    for (int i = 0; i < e->n; ++i) {
        const char *s = e->m[i];
        if (est(s,"відсот* процент* частк* половин* пів* третин* чверт* удвічі вдвічі "
                  "більш* менш* стільки подво* рази разів двічі втричі утричі "
                  "долар* гривн* гривень грн євро центів копій* годин* хвилин* тижні "
                  "щодня щотиж* щорок* років року щомісяц* прибут* ціну кошту* "
                  "січні лютому березні квітні травні червні липні серпні вересні жовтні "
                  "листопаді грудні або кілька комусь невідом* приблизно різниц* десятків дюжин*")) return false;
        if (est(s,"скільки обчисліть розрахуйте")) {
            if (e->q >= 0 && !est(e->m[e->q],"обчисліть розрахуйте")) return false;
            e->q = i;
        }
        identifier(s,e->nom[i]);
    }
    if (e->q < 0) return false;
    e->cible = objet(e,e->q+1);
    if (!*e->cible) return false;
    int slot = 0;
    for (int i = 0; i < e->n; ++i) {
        unsigned v = 0;
        int n = (int)lire_numeral(e->m+i,(unsigned)(e->n-i),&v);
        if (!n && est(e->m[i],"двом двоє трьом троє чотирма")) {
            v = est(e->m[i],"двом двоє") ? 2 : est(e->m[i],"трьом троє") ? 3 : 4;
            n = 1;
        }
        if (!n) continue;
        if (e->nb == FAITS) return false;
        Quantite *a = e->f + e->nb++;
        a->debut = i;
        a->fin = i + n;
        a->nom = objet(e,a->fin);
        if (chiffre(*e->m[i])) {
            a->valeur = e->nombres[slot];
            a->val[0] = (char)('a'+slot++);
        } else {
            a->valeur = v;
            snprintf(a->val,sizeof a->val,"%u",v);
        }
        i += n-1;
    }
    /* Une restriction sur la couleur ou le rang exclut un simple total. */
    if (contient(e,e->q,e->n,"першому першій другому другій одному одній")) return false;
    static const char *const couleurs[] = {"червон*","зелен*","синіх сині","жовт*","чорн*","біл*"};
    for (unsigned j = 0; j < sizeof couleurs / sizeof *couleurs; ++j) {
        if (!contient(e,e->q,e->n,couleurs[j])) continue;
        for (int i = 0; i < e->nb; ++i)
            if (meme(e->f[i].nom,e->cible) &&
                !est(mot(e,e->f[i].fin),couleurs[j])) return false;
    }
    return e->nb >= 2 && slot > 0;
}

static const char chacun[] = "кожен кожна кожну кожне кожному кожній кожного кожної кожним";
static const char restants[] = "залиш* лишил* тепер зараз решту решта залишок";
static const char sortie[] =
    "відда* відділ* видав* дарува* подару* витрати* розда* прода* загуб* "
    "з'ї* втра* вийш* виход* ховаю* відправ* відвантаж* позбу* втаї* використа* роздав* "
    "забра* взял* зняв* списа* викин* прибра* відня* забрав* відправ*";
static const char entree[] =
    "отрим* купи* купу* додав* додал* надійш* зайш* заход* поверн* привез* "
    "приніс принесли здобу* знайш* набира* замови* спек* спік придба*";

/* Un nom au datif peut suivre la quantité. Si le pronom précède le
   nombre, le don est une entrée pour le bénéficiaire du récit. */
static int action(const Enonce *e, int debut, int fin)
{
    for (int i = fin-1; i >= debut; --i) {
        const char *s = mot(e,i);
        if (est(s,". ,")) break;
        if (est(s,entree)) return 1;
        if (est(s,"дав дала дали дає передав передала"))
            return contient(e,i+1,fin,"їй йому мені ще їм") ? 1 : -1;
        if (est(s,sortie)) return contient(e,i+1,fin,"із з") && est(s,"виход*") ? 1 : -1;
    }
    return 0;
}

/* Le modèle attribue à chaque espèce un nombre de pattes usuel.
   Ne compter les pattes que si la question les mentionne explicitement. */
static int pattes(const char *animal)
{
    if (est(animal,"птах курка гуска качка страус півень")) return 2;
    if (est(animal,"собака кіт кішка кінь вівця коза корова кролик свиня")) return 4;
    if (est(animal,"комаха мураха бджола")) return 6;
    if (est(animal,"павук")) return 8;
    return 0;
}

static bool attributs(const Enonce *e, Ligne *f)
{
    bool pieds = est(e->cible,"нога лапа");
    bool animaux = est(e->cible,"тварина");
    bool semaine = contient(e,e->q,e->n,"день") && contient(e,0,e->q,"тижня") &&
                   contient(e,0,e->q,"рівномірно порівну");
    if ((!pieds && !animaux) || contient(e,0,e->q,"по без не") ||
        (!semaine && contient(e,e->q,e->n,chacun)) || contient(e,e->q,e->n,restants)) return false;
    char somme[192] = "";
    for (int i = 0; i < e->nb; ++i) {
        const Quantite *a = e->f+i;
        int n = pattes(a->nom);
        if (!n || a->debut >= e->q || cite(e,e->q,e->n,a->nom) ||
            (i && action(e,e->f[i-1].fin,a->debut) < 0))
            return false;
        size_t k = strlen(somme);
        snprintf(somme+k,sizeof somme-k,"%s%s*%d",i ? "+" : "",a->val,pieds ? n : 1);
    }
    if (!semaine && !contient(e,e->q,e->n,"всього загалом разом усього")) return false;
    if (semaine) snprintf(f->texte,sizeof f->texte,"(%s)/7",somme);
    else strcpy(f->texte,somme);
    return true;
}

/* Calculer le stock au fil du récit. Une sortie supérieure au stock
   disponible rend cette lecture impossible, même après un ajout futur. */
static bool mouvements(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f;
    if (!meme(a->nom,e->cible) || a[e->nb-1].debut > e->q) return false;
    /* L'acquisition d'un autre propriétaire ne modifie pas ce stock. */
    char sujet[64] = "";
    for (int i = 0; i < e->q; ++i) {
        char nom[64];
        bool possession = est(mot(e,i-1),"у в");
        if (!nom_vesum(mot(e,i),possession ? 'p' : 'n',nom)) continue;
        if (i < a->debut) strcpy(sujet,nom);
        if (est(mot(e,i+1),entree) && !meme(sujet,nom)) return false;
    }
    if (contient(e,e->q,e->n,"з'їсти віддати використати передати")) return false;
    bool objectif = contient(e,0,a->debut,"мета потрібно необхідно") &&
                    contient(e,e->q,e->n,"ще мети") && !contient(e,e->q,e->n,restants);
    bool reste = contient(e,e->q,e->n,restants) || contient(e,e->q,e->n,"пропусти*");
    if (contient(e,e->q,e->n,"всього загалом всіх") && !reste) return false;
    if (est(mot(e,0),"в у") && nom_vesum(mot(e,1),'l',NULL) &&
        !nom_vesum(mot(e,1),'p',NULL) && contient(e,e->q,e->n,"нього неї")) return false;
    bool absence = contient(e,0,e->q,"не") && !contient(e,0,e->q,"працював працювала");
    if ((!reste && !objectif) || absence || contient(e,0,e->n,chacun) ||
        contient(e,0,e->n,"порівну по однаков* пари решт* середн* поділ* "
                            "спочатку жодного планує хоче разом кілька")) return false;
    bool deduit = false;
    int ancien = 0;
    long long stock = a->valeur;
    char resultat[240] = "";
    strcpy(resultat,a->val);
    for (int i = 1; i < e->nb; ++i) {
        const Quantite *b = a+i;
        bool paire = est(b->nom,"пара");
        int debut = b[-1].fin;
        int fin = i+1 == e->nb ? e->q : b[1].debut;
        int signe = action(e,debut,b->debut);
        if (!signe) {
            int limite = b->fin;
            while (limite < fin && !est(mot(e,limite),". , але потім а та і й")) ++limite;
            signe = action(e,b->fin,limite);
        }
        /* Un verbe postposé peut régir une énumération entière. */
        if (!signe && i+1 < e->nb && contient(e,b->fin,fin,"та і й") &&
            !contient(e,b->fin,fin,". ,") && contient(e,debut,b->debut,".")) {
            int limite = b[1].fin;
            while (limite < e->q && !est(mot(e,limite),". , але потім а та і й 1")) ++limite;
            signe = action(e,b[1].fin,limite);
        }
        if (!signe && contient(e,debut,b->debut,"та і й ,") &&
            !contient(e,debut,b->debut,".")) signe = ancien;
        if (objectif || contient(e,debut,b->debut,"виправ випрала випрали")) signe = -1;
        if (!signe && contient(e,debut,b->debut,"ще")) signe = 1;
        if (!signe && contient(e,debut,b->debut,"у в має мав мала його її")) return false;
        if (!signe && i > 1 && deduit) return false;
        if (!signe && contient(e,debut,b->debut,".")) return false;
        if (!signe && !contient(e,debut,b->debut,"та і й")) return false;
        if (!meme(b->nom,e->cible)) {
            if (paire) {
                if (!contient(e,0,e->n,"шкарпет* черевик* рукавиц* взутт*")) return false;
            } else if (*b->nom || !signe || (!contient(e,b->fin,fin,"з із для") &&
                       !est(mot(e,b->fin),". , та і й"))) return false;
        }
        if (signe < 0) deduit = true;
        ancien = signe;
        long long v = b->valeur * (paire ? 2 : 1);
        stock += signe < 0 ? -v : v;
        if (stock < 0 && !objectif) return false;
        size_t k = strlen(resultat);
        snprintf(resultat+k,sizeof resultat-k,"%c%s%s",signe < 0 ? '-' : '+',
                 paire ? "2*" : "",b->val);
    }
    if (!deduit && !ancien) return false;
    if (!deduit && contient(e,e->q,e->n,"залиш* лишил*")) return false;
    if (objectif) snprintf(f->texte,sizeof f->texte,"max(0,%s)",resultat);
    else strcpy(f->texte,resultat);
    return true;
}

/* Une relation « chaque boîte contient » désigne le dernier lot de
   boîtes, même si d'autres objets se trouvent entre les deux nombres.
   Un autre nom après « chaque » interdit cette association. */
static int parent(const Enonce *e, int i)
{
    const Quantite *a = e->f+i;
    int debut = i ? a[-1].fin : 0;
    for (int j = a->debut-1; j >= debut; --j) {
        const char *s = mot(e,j);
        if (est(s,".")) break;
        if (!est(s,chacun)) continue;
        const char *nom = e->nom[j+1];
        if (!*nom || est(mot(e,j+1),"з із у в має по")) return i-1;
        /* Les adjectifs après le nom distinguent les lots de même nature. */
        const char *qualificatif = mot(e,j+2);
        if (j+2 < a->debut && !est(qualificatif,". , по у в є")) {
            for (int k = i-1; k >= 0; --k)
                if (meme(nom,e->f[k].nom) && meme(qualificatif,mot(e,e->f[k].fin+1))) return k;
        }
        for (int k = i-1; k >= 0; --k)
            if (meme(nom,e->f[k].nom)) return k;
        return -2;
    }
    if (!i) return -1;
    if (est(mot(e,a->debut-1),"по") ||
        contient(e,debut,a->debut,"вмістити вміщують містить містять")) return i-1;
    if (est(mot(e,a->debut-1),"з із") && a->debut-debut == 2 &&
        (contient(e,a->fin,a->fin+4,chacun) || est(mot(e,a->fin),"ніжками пелюстками"))) return i-1;
    if (a->debut-debut <= 4 && contient(e,debut,a->debut,"мали мало мав мала") &&
        a[-1].valeur == 1) return i-1;
    return -1;
}

static bool lots(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f;
    if (a[e->nb-1].debut > e->q || contient(e,0,e->n,"порівну розділи* щоденно "
            "однаков* протягом кожні одночасно менша більша відсот* решту без") ||
        (contient(e,e->q,e->n,chacun) && !contient(e,e->q,e->n,"дня"))) return false;
    int lien[FAITS] = {0};
    bool utilise[FAITS] = {false};
    bool relation = false;
    for (int i = 0; i < e->nb; ++i) {
        int p = parent(e,i);
        if (p == -2) return false;
        lien[i] = p;
        if (p < 0) continue;
        if (!*a[p].nom || meme(a[p].nom,a[i].nom)) return false;
        utilise[p] = true;
        relation = true;
    }
    if (!relation) return false;
    long long total = 0;
    bool retrait = false;
    char somme[360] = "";
    for (int i = 0; i < e->nb; ++i) {
        if (utilise[i]) continue;
        if (!meme(a[i].nom,e->cible)) return false;
        int debut = i ? a[i-1].fin : 0;
        bool moins = false, inverse = false;
        if (*somme && lien[i] < 0) {
            int signe = action(e,debut,a[i].debut);
            bool reste = contient(e,debut,a[i].debut,restants);
            inverse = contient(e,e->q,e->n,restants) && contient(e,0,debut,"потрібно треба") &&
                      contient(e,debut,a[i].debut,"є має було");
            if (!reste && !inverse && !signe && !contient(e,debut,a[i].debut,"і та й ще")) return false;
            moins = signe < 0 || reste || inverse;
        } else if (lien[i] >= 0) {
            moins = contient(e,debut,a[i].debut,"роздає роздав віддав видав") ||
                    (contient(e,debut,a[i].debut,"дає давав дали") &&
                     contient(e,debut,a[i].debut,"кожному кожній"));
            if (!*somme && moins) return false;
        }
        if (moins) retrait = true;
        char produit[128] = "";
        long long valeur = 1;
        for (int k = i; k >= 0; k = lien[k]) {
            if (valeur * a[k].valeur > INT_MAX) return false;
            valeur *= a[k].valeur;
            if (*produit) strcat(produit,"*");
            strcat(produit,a[k].val);
        }
        if (inverse) {
            total = valeur-total;
            snprintf(f->texte,sizeof f->texte,"%s-(%s)",produit,somme);
            return total >= 0 && i == e->nb-1;
        }
        total += moins ? -valeur : valeur;
        if (total < 0 || total > INT_MAX) return false;
        if (strlen(somme)+strlen(produit)+2 > sizeof somme) return false;
        if (*somme) strcat(somme,moins ? "-" : "+");
        strcat(somme,produit);
    }
    if (!*somme || (!retrait && contient(e,e->q,e->n,"залиш* не ще")) ||
        (!retrait && ((contient(e,0,e->q,"не") && !contient(e,0,e->q,"пов'язані")) ||
                      contient(e,0,e->q,"віддали віддав")))) return false;
    strcpy(f->texte,somme);
    return true;
}

/* Une série de possesseurs met ses objets en commun. Le nombre de
   bénéficiaires vaut ici celui des stocks explicitement énumérés. */
static bool commun(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f;
    if (!contient(e,0,e->q,"порівну") || !contient(e,e->q,e->n,chacun) ||
        contient(e,0,e->n,"не без") || a[e->nb-1].debut >= e->q) return false;
    int n = e->nb;
    if (n >= 2 && meme(a->nom,a[1].nom) &&
        (meme(a->nom,e->cible) || (a->fin+1 < e->n && meme(e->nom[a->fin+1],e->cible))) &&
        contient(e,a[n-1].fin,e->q,"поділ* об'єднати") &&
        contient(e,e->q,e->n,"них")) {
        long long total = 0;
        char somme[128] = "";
        for (int i = 0; i < n; ++i) {
            if (!meme(a->nom,a[i].nom) || (i && !contient(e,a[i-1].fin,a[i].debut,"у в має мав мала"))) return false;
            if (i) strcat(somme,"+");
            strcat(somme,a[i].val);
            total += a[i].valeur;
        }
        if (total%n) return false;
        snprintf(f->texte,sizeof f->texte,"(%s)/%d",somme,n);
        return true;
    }
    /* Une personne accompagnée de ses amis compte aussi dans le partage. */
    if (n == 3 && est(a->nom,"друг подруга") && meme(a[2].nom,e->cible) &&
        parent(e,2) == 1 && a->debut == 2 && est(mot(e,1),"і та й") &&
        contient(e,a[2].fin,e->q,mot(e,0)) && contient(e,a[2].fin,e->q,"друзі подруги")) {
        if ((a[1].valeur*a[2].valeur)%(a->valeur+1)) return false;
        snprintf(f->texte,sizeof f->texte,"%s*%s/(%s+1)",a[1].val,a[2].val,a->val);
        return true;
    }
    if (n == 4 && meme(a->nom,a[2].nom) && meme(a[1].nom,e->cible) &&
        parent(e,1) == 0 && contient(e,a[1].fin,a[2].debut,"залиш* зберег*") &&
        contient(e,a[2].fin,a[3].debut,"решту") && a->valeur >= a[2].valeur &&
        a[3].valeur && !(((a->valeur-a[2].valeur)*a[1].valeur)%a[3].valeur)) {
        snprintf(f->texte,sizeof f->texte,"(%s-%s)*%s/%s",a->val,a[2].val,a[1].val,a[3].val);
        return true;
    }
    if (n == 5 && meme(a[3].nom,a[4].nom) && meme(a[3].nom,e->cible) &&
        parent(e,3) == 2 && parent(e,4) == 0 && a[1].valeur &&
        cite(e,e->q,e->n,a[1].nom) && contient(e,a[4].fin,e->q,"решта решту")) {
        long long solde = a[2].valeur*a[3].valeur - a->valeur*a[4].valeur;
        if (solde < 0 || solde%a[1].valeur) return false;
        snprintf(f->texte,sizeof f->texte,"(%s*%s-%s*%s)/%s",
                 a[2].val,a[3].val,a->val,a[4].val,a[1].val);
        return true;
    }
    if (n == 3 && meme(a->nom,e->cible)) {
        int j = meme(a[1].nom,a->nom) ? 2 : 1;
        int k = 3-j;
        const Quantite *g = a+j, *r = a+k;
        if (!meme(a->nom,r->nom) || meme(g->nom,a->nom) || !g->valeur ||
            !contient(e,g[-1].fin,g->debut,"порівну") ||
            !contient(e,r[-1].fin,r->debut,"залишив залишила залишили втаї* забра* взял* з'ї* "
                         "відда* відня* видав* втра* викин* забрав* подару*")) return false;
        if (a->valeur < r->valeur || (a->valeur-r->valeur)%g->valeur) return false;
        snprintf(f->texte,sizeof f->texte,"(%s-%s)/%s",a->val,r->val,g->val);
        return true;
    }
    return false;
}

/* Le même nombre peut désigner une partie, un total ou une capacité.
   Le nom cherché doit correspondre à un terme de la relation. */
static bool capacite(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f, *b = a+1, *c = b+1, *d = c+1;
    if (e->nb < 3 || a[e->nb-1].debut >= e->q) return false;
    if (e->nb == 3 && meme(a->nom,c->nom) && meme(a->nom,e->cible) &&
        contient(e,a->fin,b->debut,"між") && contient(e,b->fin,c->debut,chacun) &&
        contient(e,e->q,e->n,"залиш* не") && contient(e,b->fin,c->debut,"отрима* дає дають")) {
        if (a->valeur < b->valeur*c->valeur) return false;
        snprintf(f->texte,sizeof f->texte,"%s-%s*%s",a->val,b->val,c->val);
        return true;
    }
    if (e->nb == 3 && meme(a->nom,b->nom) && meme(a->nom,e->cible) &&
        contient(e,0,a->debut,"вмістити вміщує") &&
        contient(e,0,a->debut,chacun) && contient(e,e->q,e->n,"не залиш*") &&
        *c->nom && contient(e,0,a->debut,c->nom)) {
        snprintf(f->texte,sizeof f->texte,"max(0,%s-%s*%s)",b->val,a->val,c->val);
        return true;
    }
    if (e->nb == 3 && meme(a->nom,b->nom) && meme(c->nom,e->cible) &&
        parent(e,2) == 1 && contient(e,a->fin,b->debut,"і та й") &&
        !contient(e,0,e->n,"не порівну") && !contient(e,0,b->debut,sortie)) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)*%s",a->val,b->val,c->val);
        return true;
    }
    if (e->nb == 4 && meme(a->nom,b->nom) && meme(b->nom,c->nom) &&
        meme(d->nom,e->cible) && contient(e,a->fin,b->debut,sortie) &&
        contient(e,b->fin,c->debut,"і та й") && contient(e,c->fin,d->debut,"одному одній") &&
        contient(e,e->q,e->n,sortie) && a->valeur >= b->valeur+c->valeur) {
        snprintf(f->texte,sizeof f->texte,"(%s+%s)*%s",b->val,c->val,d->val);
        return true;
    }
    if (e->nb == 3 && parent(e,1) == 0 && c->valeur &&
        contient(e,b->fin,c->debut,"вміщує містить нарізаними нарізані") &&
        contient(e,e->q,e->n,"потрібно треба знадобиться") &&
        (meme(b->nom,c->nom) || (est(b->nom,"шматочок шматок порція") &&
         est(c->nom,"шматочок шматок порція"))) && cite(e,b->fin,c->debut,e->cible)) {
        snprintf(f->texte,sizeof f->texte,"ceil(%s*%s/%s)",a->val,b->val,c->val);
        return true;
    }
    if (e->nb == 4 && meme(a->nom,b->nom) && !meme(a->nom,e->cible) &&
        meme(c->nom,e->cible) && d->debut < e->q &&
        meme(d->nom,e->cible) && a->valeur >= b->valeur &&
        contient(e,b->fin,c->debut,"мали мають мало має") &&
        contient(e,c->fin,d->debut,"решта інші")) {
        snprintf(f->texte,sizeof f->texte,"%s*%s+(%s-%s)*%s",b->val,c->val,a->val,b->val,d->val);
        return true;
    }
    return false;
}

/* Retrouver l'effectif initial. Les mouvements inverses sont appliqués
   dans l'ordre opposé, afin de contrôler chaque effectif intermédiaire. */
static bool initial(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f;
    int n = e->nb;
    if (contient(e,0,e->n,"по разом не порівну") || contient(e,0,e->n,chacun) ||
        a[n-1].debut > e->q) return false;
    int k = -1;
    for (int i = 0; i < n; ++i) {
        if (!meme(a[i].nom,e->cible) && (*a[i].nom || !i ||
            !est(mot(e,a[i].debut-1),"ще"))) return false;
        if (contient(e,i ? a[i-1].fin : 0,a[i].debut,"залиш* лишило* стало тепер зараз цілому")) {
            if (k >= 0) return false;
            k = i;
        }
    }
    if (k != 0 && k != n-1) return false;
    long long total = a[k].valeur;
    strcpy(f->texte,a[k].val);
    for (int i = n-1; i >= 0; --i) {
        if (i == k) continue;
        int sens = *a[i].nom ? action(e,i ? a[i-1].fin : 0,a[i].debut) : 0;
        if (!sens) {
            int limite = a[i].fin;
            while (limite < e->q && !est(mot(e,limite),". , але а та і й 1")) ++limite;
            sens = action(e,a[i].fin,limite);
        }
        if (!sens) return false;
        total -= sens*a[i].valeur;
        if (total < 0) return false;
        strcat(f->texte,sens > 0 ? "-" : "+");
        strcat(f->texte,a[i].val);
    }
    return true;
}

/* Le total est suivi d'une énumération de sous-groupes disjoints.
   La question désigne le groupe complémentaire. */
static bool complement(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f, *b = a+1, *c = b+1, *d = c+1;
    int n = e->nb;
    if (a[n-1].debut >= e->q || contient(e,0,e->n,chacun) ||
        contient(e,0,e->n,"по не порівну середн* одночасно")) return false;
    if (n == 4 && est(a->nom,"учень дитина студент") &&
        contient(e,b->fin,c->debut,"відсутні відсутніми") &&
        cite(e,b->fin,c->debut,c->nom) && meme(d->nom,e->cible) &&
        ((est(c->nom,"дівчина дівчинка") && est(d->nom,"хлопець хлопчик")) ||
         (est(d->nom,"дівчина дівчинка") && est(c->nom,"хлопець хлопчик"))) &&
        c->valeur <= b->valeur && a->valeur >= b->valeur+d->valeur) {
        snprintf(f->texte,sizeof f->texte,"%s-%s-%s",a->val,b->val,d->val);
        return true;
    }
    if (!meme(a->nom,e->cible) && contient(e,a->fin,b->debut+2,"них яких") &&
        contient(e,a[n-1].fin,e->q,"решт* інші") && cite(e,a[n-1].fin,e->q,e->cible)) {
        long long total = a->valeur;
        strcpy(f->texte,a->val);
        for (int i = 1; i < n; ++i) {
            if (!*a[i].nom || meme(a[i].nom,e->cible)) return false;
            for (int j = 0; j < i; ++j)
                if (meme(a[i].nom,a[j].nom)) return false;
            total -= a[i].valeur;
            if (total < 0) return false;
            strcat(f->texte,"-");
            strcat(f->texte,a[i].val);
        }
        return true;
    }
    const Quantite *reste = a+n-1;
    if (meme(a->nom,e->cible) &&
        contient(e,reste->fin,e->q,"з із") &&
        contient(e,reste->fin,e->q,"них") &&
        contient(e,reste->fin,e->q,"тріснут* зіпсован* розбит* пошкоджен*") &&
        contient(e,e->q,e->n,"хорош* цілих придатн* неушкоджен*")) {
        long long total = 0;
        *f->texte = 0;
        for (int i = 0; i < n-1; ++i) {
            if (!meme(a[i].nom,a->nom) || (i && action(e,a[i-1].fin,a[i].debut) != 1)) return false;
            total += a[i].valeur;
            if (i) strcat(f->texte,"+");
            strcat(f->texte,a[i].val);
        }
        if (reste->valeur > total) return false;
        strcat(f->texte,"-");
        strcat(f->texte,reste->val);
        return true;
    }
    return false;
}

/* Certains objets sont demandés par paires ou par lots indivisibles.
   Le nombre de lots complets est la partie entière du quotient. */
static bool emballer(const Enonce *e, Ligne *f)
{
    const Quantite *a = e->f, *b = a+1, *c = b+1;
    if (a[e->nb-1].debut >= e->q || !meme(a->nom,b->nom) || a->valeur < b->valeur)
        return false;
    bool retire = action(e,a->fin,b->debut) < 0 ||
                  contient(e,a->fin,b->debut,"бракує") ||
                  (contient(e,a->fin,b->debut,"не") && contient(e,a->fin,b->debut,"вистачає"));
    if (retire && e->nb == 2 && est(e->cible,"пара") && cite(e,e->q,e->n,a->nom)) {
        snprintf(f->texte,sizeof f->texte,"floor((%s-%s)/2)",a->val,b->val);
        return true;
    }
    if (retire && (e->nb == 3 || (e->nb == 4 && e->f[3].valeur == 1)) &&
        meme(c->nom,a->nom) && c->valeur && est(mot(e,c->debut-1),"по") &&
        cite(e,c->fin,e->q,e->cible) && contient(e,e->q,e->n,"заповн* повн*")) {
        snprintf(f->texte,sizeof f->texte,"floor((%s-%s)/%s)",a->val,b->val,c->val);
        return true;
    }
    return false;
}

int groupes(const char *texte, size_t taille, Ligne *formule)
{
    Enonce e = {0};
    if (!texte || !formule || !taille || taille >= LIGNE ||
        !decouper(&e,texte,taille)) return 2;
    if (contient(&e,e.q,e.n,"спочатку початков*") ||
        (contient(&e,0,e.f[0].debut,"деякі декілька") && contient(&e,e.q,e.n,"сіло сіли зайшли")))
        return !contient(&e,e.q,e.n,"зараз тепер") && initial(&e,formule) ? 0 : 2;
    return complement(&e,formule) || emballer(&e,formule) ||
           capacite(&e,formule) || commun(&e,formule) || lots(&e,formule) ||
           attributs(&e,formule) || mouvements(&e,formule) ? 0 : 2;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include "ferme.h"
#include "prose.h"
#include "calcul.h"
#include "noms.h"
#include "numeraux.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les rôles proviennent du lexique. La position du nombre dans une phrase
   libre varie. On conserve donc ses voisins et les limites des propositions. */
enum { MAX_MOTS = 4096 };
typedef struct {
    const char *mots[MAX_MOTS];
    unsigned n;
    char texte[65536];
} Texte;

typedef struct {
    unsigned debut, fin, valeur;
    char objet[64], acteur[64], action;
    bool par, ajouter, relatif, ensemble, transfert;
    const char *destinataire, *lemme;
} Donnee;

typedef struct {
    Donnee faits[PHRASES];
    unsigned n;
    char objet[64], acteur[64], autre[64];
    bool filtre, total, ecart, partage, reste, avant, groupe, chacun, comparaison, calcul, manger;
    unsigned question, fin_question;
} Lecture;

static bool est(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    for (const char *s = liste; *s;) {
        size_t k = strcspn(s, " ");
        if (k == n && !memcmp(s, mot, n))
            return true;
        s += k;
        if (*s) ++s;
    }
    return false;
}

static char action(const char *mot, const char **lemme)
{
    static const struct { const char *mot; char signe; const char *lemme; } table[] = {
#include "verbes.inc"
    };
    size_t a = 0, b = sizeof table / sizeof table[0];
    while (a < b) {
        size_t i = a + (b - a) / 2;
        int sens = strcmp(mot, table[i].mot);
        if (!sens) {
            if (lemme) *lemme = table[i].lemme;
            return table[i].signe;
        }
        if (sens > 0) a = i + 1;
        else b = i;
    }
    if (est(mot, "плюс додай додати збільшити збільш запалила запалив")) return '+';
    if (est(mot, "мінус відніми відняти зменш зменшити полетіли пригостила пригостив")) return '-';
    if (est(mot, "поділи розділи")) return '/';
    if (est(mot, "помнож")) return '*';
    return 0;
}

static char verbe(const char *mot)
{
    return action(mot, NULL);
}

static const char *mot(const Texte *t, unsigned i)
{
    return i < t->n ? t->mots[i] : "";
}

/* Rejeter les décimales, les signes isolés et les fragments de code.
   Les guillemets, incises et espaces typographiques restent autorisés. */
static int decouper(Texte *t, const char *s, size_t n)
{
    mbstate_t lecture = {0}, ecriture = {0};
    size_t k = 0;
    bool debut = true, chiffre = false;
    while (n) {
        wchar_t c;
        size_t lu = mbrtowc(&c, s, n, &lecture);
        if (!lu || lu > n || k + 6 >= sizeof t->texte || t->n >= MAX_MOTS)
            return 3;
        s += lu;
        n -= lu;
        if (c == 0x2019 || c == 0x2018 || c == 0x02bc) c = 39;
        if (c == 0x00a0 || c == 0x202f || c == 0x2009) c = ' ';
        bool nombre = c >= '0' && c <= '9';
        if (nombre || iswalpha((wint_t)c) || c == 39) {
            if (debut)
                t->mots[t->n++] = t->texte + k;
            else if (chiffre != nombre)
                return 3;
            chiffre = nombre;
            debut = false;
            size_t longueur = wcrtomb(t->texte + k, (wchar_t)towlower((wint_t)c), &ecriture);
            if (longueur == (size_t)-1) return 3;
            k += longueur;
            continue;
        }
        /* « 1 234 » est un seul entier. Une plage ou une décimale ne
           fournit jamais deux stocks à additionner. */
        if (chiffre && c == ' ' && n >= 3 && t->texte + k - t->mots[t->n - 1] == 1 &&
            s[0] >= '0' && s[0] <= '9' && s[1] >= '0' && s[1] <= '9' &&
            s[2] >= '0' && s[2] <= '9')
            continue;
        if (chiffre && wcschr(L",.…–—", c) && n && *s >= '0' && *s <= '9')
            return 3;
        if (c == L'–' && n && *s >= '0' && *s <= '9') return 3;
        if (!debut) t->texte[k++] = 0;
        debut = true;
        chiffre = false;
        if (iswspace((wint_t)c) || wcschr(L"«»“”\"", c)) continue;
        if (!wcschr(L".?!…？,;:—–", c)) return 3;
        t->mots[t->n++] = wcschr(L".?!…？;", c) ? "." : ",";
    }
    t->texte[k] = 0;
    return t->n ? 0 : 2;
}

/* Les formes obliques sont courantes après « між » et « пригостити ». */
static unsigned quantite(const Texte *t, unsigned i, unsigned *v)
{
    unsigned k = lire_numeral(t->mots + i, t->n - i, v);
    if (k) return k;
    /* La matière première suit « з » au génitif. */
    if (est(mot(t, i-1), "з із зі")) {
        static const char *const genitifs[] = {
            "", "однієї одного", "двох", "трьох", "чотирьох", "п'яти", "шести",
            "семи", "восьми", "дев'яти", "десяти", "одинадцяти", "дванадцяти",
            "тринадцяти", "чотирнадцяти", "п'ятнадцяти", "шістнадцяти",
            "сімнадцяти", "вісімнадцяти", "дев'ятнадцяти", "двадцяти"
        };
        for (unsigned j = 1; j < sizeof genitifs / sizeof genitifs[0]; ++j)
            if (est(mot(t, i), genitifs[j])) {
                *v = j;
                return 1;
            }
    }
    static const char *const variantes[] = {
        "", "одним однією одному одній", "двома двом двоє", "трьома трьом троє",
        "чотирма чотирьом четверо", "п'ятьма п'ятьом п'ятеро", "шістьма шістьом шестеро",
        "сьома сімома сімом семеро", "вісьмома вісьмом восьмеро", "дев'ятьма дев'ятьом дев'ятеро",
        "десятьма десятьом десятеро"
    };
    for (unsigned j = 1; j <= 10; ++j)
        if (est(mot(t, i), variantes[j])) {
            *v = j;
            return 1;
        }
    return 0;
}

static bool prenom(const Texte *t, unsigned i, char acteur[64])
{
    if (est(mot(t, i), "я мене мені")) {
        strcpy(acteur, "я");
        return true;
    }
    bool possession = est(mot(t, i-1), "у в");
    if (nom_vesum(mot(t, i), possession ? 'p' : 'n', acteur)) return true;
    return possession && genitif_precise(mot(t,i),t->mots,t->n,acteur);
}

bool genitif_precise(const char *forme, const char *const *mots, unsigned n, char acteur[64])
{
    /* Un génitif commun à plusieurs prénoms exige une mention explicite
       unique du sujet dans le reste du texte. */
    static const struct { const char *forme, *nom; } table[] = {
#include "genitifs.inc"
    };
    const char *choix = NULL;
    for (unsigned j = 0; j < sizeof table / sizeof table[0]; ++j) {
        if (strcmp(forme, table[j].forme)) continue;
        for (unsigned k = 0; k < n; ++k)
            if (!strcmp(mots[k], table[j].nom) && (!k || !est(mots[k-1], "у в"))) {
                if (choix && strcmp(choix, table[j].nom)) return false;
                choix = table[j].nom;
            }
    }
    if (choix) strcpy(acteur, choix);
    return choix != NULL;
}

/* Le datif désigne le bénéficiaire. Un nom commun homonyme ne
   remplace pas un prénom dans ce rôle. */
const char *destinataire(const char *s)
{
    static const struct { const char *forme, *nom; } table[] = {
#include "destinataires.inc"
    };
    size_t a = 0, b = sizeof table / sizeof table[0];
    while (a < b) {
        size_t i = a + (b - a) / 2;
        int sens = strcmp(s, table[i].forme);
        if (!sens) return table[i].nom;
        if (sens > 0) a = i + 1;
        else b = i;
    }
    return NULL;
}

static bool repere_temps(const char *s)
{
    return est(s, "років роки році року січня лютого березня квітня травня червня липня серпня вересня жовтня листопада грудня");
}

static bool pluriel(const char *s, char lemme[64])
{
    return nom_vesum(s, 'm', lemme) || nom_vesum(s, 'f', lemme);
}

static int question(const Texte *t, Lecture *r)
{
    /* Une question de polarité sans quantité appartient au discours.
       La présence de « не » seule ne suffit pas à rejeter la phrase. */
    unsigned valeur;
    bool mesure = false;
    for (unsigned i = 0; i < t->n && !mesure; ++i)
        mesure = quantite(t, i, &valeur) != 0;
    if (!mesure) return 2;
    r->question = t->n;
    for (unsigned i = 0; i < t->n; ++i) {
        const char *s = mot(t, i);
        if (est(s, "не немає ні або чи десь майже близько приблизно щонайменше щонайбільше кілька декілька комусь хтось невідомо половина половину третину решту відсотків відсотки") ||
            est(s, "можливо може мабуть напевно понад орієнтовно зо приблизний приблизна приблизну"))
            return 3;
        if (est(s, "скільки наскільки") || (r->question == t->n &&
            (verbe(s) == '?' || est(s, "яка який яке знайди визнач порахуй обчисли обчисліть")))) {
            if (r->question < t->n && est(mot(t, r->question), "скільки наскільки"))
                return 3;
            r->question = i;
        }
        if (est(s, "з'їв з'їла з'їли з'їсти їсть їли")) r->manger = true;
        if (est(s, "порівну нарівно")) r->partage = true;
    }
    if (r->question == t->n) return 2;
    r->fin_question = t->n;
    for (unsigned i = r->question; i < t->n; ++i) {
        const char *s = mot(t, i);
        unsigned v;
        if (est(s, ". якщо коли") || (!est(s, "одній одному") && quantite(t, i, &v))) {
            r->fin_question = i;
            break;
        }
        if (est(s, "тільки лише саме")) r->filtre = true;
        if (est(s, "разом всього усього загалом загальна загальну обох обидва обидві всіх усіх сумарно суму сума")) r->total = true;
        if (est(s, "різниця різницю наскільки") || (est(s, "більше менше") && est(mot(t, r->question), "скільки"))) r->ecart = true;
        if (est(s, "кожен кожна кожному кожній кожного кожну одному одній")) r->chacun = true;
        if (est(s, "залишилося залишилось лишилось лишилося залишиться решта залишку")) r->reste = true;
        if (est(s, "спочатку початку початкова початкову") ||
            (est(s, "до") && est(mot(t, i+1), "цього того"))) r->avant = true;
        if (est(s, "число чисел результат значення буде вийде")) r->calcul = true;
        if (est(s, "першому першій другому другій")) r->groupe = true;
        if (i == r->question || est(s, ", у в на ще вже їх ним них неї нього усіх всіх решта обох стільки саме тільки тепер більше менше")) continue;
        char nom[64];
        /* Dans « у Маші й Василя », la préposition régit les deux génitifs. */
        bool lien = *r->acteur && est(mot(t, i-1), "й і та");
        if ((lien && nom_vesum(s, 'p', nom)) || prenom(t, i, nom)) {
            if (!*r->acteur)
                strcpy(r->acteur, nom);
            else if (strcmp(r->acteur, nom) && !*r->autre && (lien || r->ecart ||
                     (est(mot(t, i-1), "у в") && est(mot(t, i-2), "й і та"))))
                strcpy(r->autre, nom);
            else
                return 3;
        } else if (lien)
            return 3;
        else if (!*r->objet && !verbe(s) && !repere_temps(s) && pluriel(s, nom))
            strcpy(r->objet, nom);
        else if (repere_temps(s)) return 3;
    }
    return 0;
}

static char accord(unsigned v)
{
    if (v % 100 >= 11 && v % 100 <= 14) return 'm';
    if (v % 10 == 1) return 's';
    return v % 10 >= 2 && v % 10 <= 4 ? 'f' : 'm';
}

static bool appartient_question(const Lecture *r, unsigned i)
{
    return i >= r->question && i < r->fin_question;
}

/* Chaque nombre ouvre un fait. Une date ou un âge explicite est un repère
   si la question porte sur autre chose. Les autres nombres restent visibles. */
static int relever(const Texte *t, Lecture *r)
{
    for (unsigned i = 0; i < t->n;) {
        unsigned valeur;
        unsigned n = quantite(t, i, &valeur);
        const char *s = mot(t, i);
        if (!n) {
            if (*s >= '0' && *s <= '9') return 3;
            ++i;
            continue;
        }
        if (i && *s >= '0' && *s <= '9') {
            unsigned j = i;
            while (j && !strcmp(mot(t, j-1), ",")) --j;
            const char *precedent = mot(t, j-1);
            if (*precedent >= '0' && *precedent <= '9') return 3;
        }
        if (repere_temps(mot(t, i+n)) && est(mot(t, i-1), "за через кожні на протягом"))
            return 3;
        if (repere_temps(mot(t, i+n)) ||
            (appartient_question(r, i) && est(s, "одній одному"))) {
            i += n;
            continue;
        }
        if (r->n >= PHRASES) return 3;
        Donnee *f = &r->faits[r->n++];
        f->debut = i;
        f->fin = i + n;
        f->valeur = valeur;
        i = f->fin;
    }
    return r->n >= 2 ? 0 : 2;
}

static int decrire(const Texte *t, Lecture *r, unsigned k)
{
    Donnee *f = &r->faits[k];
    unsigned a = k ? r->faits[k-1].fin : 0;
    unsigned b = k+1 < r->n ? r->faits[k+1].debut : t->n;
    for (unsigned i = f->debut; i > a;) {
        const char *s = mot(t, --i);
        if (!strcmp(s, ".") || appartient_question(r, i)) break;
        if (est(s, "ще додатково також плюс")) f->ajouter = true;
        if (!strcmp(s, "по")) f->par = true;
        if (est(s, "разом всього загалом усього")) f->ensemble = true;
        if (est(s, "віддала віддав подарував подарувала передав передала дав дала")) {
            f->transfert = true;
            f->action = '-';
        }
        if (!f->destinataire && !est(mot(t, i-1), "у в"))
            f->destinataire = destinataire(s);
        if (!*f->acteur) prenom(t, i, f->acteur);
        const char *lemme = NULL;
        char op = action(s, &lemme);
        if (!f->action && op && op != '?') {
            f->action = op;
            f->lemme = lemme;
        }
        if (i + 1 < f->debut && est(s, ", а потім згодом тоді")) break;
    }
    char role = f->valeur > 1 && est(mot(t, f->debut-1), "з із зі")
              ? 'm' : accord(f->valeur);
    for (unsigned i = f->fin; i < b; ++i) {
        const char *s = mot(t, i);
        if (appartient_question(r, i) || est(s, ". , а але потім ще та і й по")) break;
        if (est(s, "більше менше")) {
            bool fois = est(mot(t, i-1), "раз рази разів");
            f->action = !strcmp(s, "більше") ? (fois ? '*' : '+') : (fois ? '/' : '-');
            f->relatif = r->comparaison = true;
            break;
        }
        if (est(s, "раз рази разів")) continue;
        const char *lemme = NULL;
        char op = action(s, &lemme);
        if (op) {
            /* Un verbe après le nom peut précéder la quantité suivante. */
            if (i + 1 == b && k + 1 < r->n) break;
            if ((!f->action || f->action == '=') && op != '?') {
                f->action = op;
                f->lemme = lemme;
            }
            break;
        }
        if (est(s, "в у на до між за з із")) break;
        if (f->transfert && !f->destinataire && (f->destinataire = destinataire(s)))
            continue;
        char candidat[64];
        if (nom_vesum(s, role, candidat)) {
            if (!*f->objet || !strcmp(candidat, r->objet)) strcpy(f->objet, candidat);
            continue;
        }
        if (!*f->objet &&
            est(mot(t, f->debut), "два дві один одна одне одну") &&
            (nom_vesum(s, 's', f->objet) || pluriel(s, f->objet)))
            return 3;
    }
    if (f->transfert && !*f->acteur && !f->destinataire)
        for (unsigned i = f->debut; i > a && strcmp(mot(t, i-1), "."); --i)
            if (est(mot(t, i-1), "їй йому їм нам вам")) return 3;
    if (!f->action && f->ajouter)
        f->action = k && r->faits[k-1].action == '-' && r->reste ? '-' : '+';
    return 0;
}

/* Construire la formule sans recopier de mot de l'utilisateur. Une somme
   précède parfois une répartition. Les parenthèses conservent cet ordre. */
static bool relier(Ligne *l, char signe, const char *nombre)
{
    Ligne avant = *l;
    int n = (signe == '/' || signe == '*') && strpbrk(avant.texte, "+-")
        ? snprintf(l->texte, sizeof l->texte, "( %s ) %c %s", avant.texte, signe, nombre)
        : snprintf(l->texte, sizeof l->texte, "%s %c %s", avant.texte, signe, nombre);
    return n > 0 && n < (int)sizeof l->texte;
}

static int deux(Ligne *l, unsigned a, char op, unsigned b)
{
    if ((op == '-' && b > a) || (op == '/' && (!b || a % b))) return 3;
    snprintf(l->texte, sizeof l->texte, "%u %c %u", a, op, b);
    return 0;
}

static bool meme_objet(const Donnee *a, const Donnee *b)
{
    return !*a->objet || !*b->objet || !strcmp(a->objet, b->objet);
}

static int relation(const Lecture *r, Ligne *l)
{
    const Donnee *x = r->faits, *y = x + 1;
    unsigned a = x->valeur, b = y->valeur;
    if ((r->ecart || r->comparaison || r->avant || r->groupe || r->partage)
        && *r->objet && *x->objet && strcmp(r->objet, x->objet)) return 3;
    if (r->comparaison && (r->ecart || x->action == '/' || x->action == '*')) return 3;
    if (r->ecart && r->n == 2 && meme_objet(x, y) && !y->relatif) {
        return deux(l, a > b ? a : b, '-', a > b ? b : a);
    }
    if (r->avant && r->n == 2 && meme_objet(x, y) && (x->action == '+' || x->action == '-'))
        return deux(l, b, x->action == '+' ? '-' : '+', a);
    if (r->groupe && r->n == 2 && meme_objet(x, y) && !r->comparaison && !r->total)
        return x->ensemble ? deux(l, a, '-', b) : 2;
    if (r->comparaison) {
        if (r->n != 2 || !y->relatif || !meme_objet(x, y) || r->total || r->ecart) return 2;
        if (*r->acteur && strcmp(r->acteur, y->acteur)) return 3;
        return deux(l, a, y->action, b);
    }
    if (r->ecart || r->avant || r->partage || y->par) {
        if (r->n == 2 && (r->partage || (y->par && *x->objet && *y->objet && !strcmp(x->objet, y->objet)))) {
            if (!r->chacun && !y->par) return 2;
            return deux(l, a, '/', b);
        }
        if (r->ecart || r->avant) return 2;
    }
    return 1;
}

/* Un déplacement interne débite un compte et crédite l'autre. Le calcul
   du total garde les deux opérations afin de rendre la conservation visible. */
static int transfert(const Lecture *r, Ligne *l)
{
    unsigned soldes[PHRASES] = {0};
    unsigned termes = 0, personnes = 0;
    Ligne comptes[PHRASES] = {0};
    const char *objet = r->objet;
    for (unsigned i = 0; i < r->n; ++i) {
        const Donnee *f = &r->faits[i];
        if (!*objet && *f->objet) objet = f->objet;
        if (!*f->acteur || (*f->objet && strcmp(objet, f->objet)) || f->par || f->relatif)
            return 3;
        unsigned a = 0, b = 0;
        while (a < i && strcmp(r->faits[a].acteur, f->acteur)) ++a;
        if (!f->transfert) {
            if (a != i || f->action == '-') return 3;
            soldes[a] = f->valeur;
        } else {
            if (!f->destinataire || a == i || soldes[a] < f->valeur) return 3;
            while (b < i && strcmp(r->faits[b].acteur, f->destinataire)) ++b;
            if (b == i || a == b) return 3;
            soldes[a] -= f->valeur;
            soldes[b] += f->valeur;
        }
        char v[16];
        snprintf(v, sizeof v, "%u", f->valeur);
        if (f->transfert) {
            if (!relier(&comptes[a], '-', v) || !relier(&comptes[b], '+', v)) return 3;
        } else {
            ++personnes;
            strcpy(comptes[a].texte, v);
        }
        if (r->avant && f->transfert) continue;
        if (!*r->acteur || !strcmp(r->acteur, f->acteur)) {
            if (!termes) strcpy(l->texte, v);
            else if (!relier(l, f->transfert ? '-' : '+', v)) return 3;
            ++termes;
        }
        if (f->transfert && (!*r->acteur || !strcmp(r->acteur, f->destinataire))) {
            if (!termes || !relier(l, '+', v)) return 3;
            ++termes;
        }
    }
    if (!termes || termes > PHRASES || !*objet) return 3;
    if (r->ecart) {
        if (personnes != 2 || r->avant) return 3;
        unsigned a = soldes[0] >= soldes[1] ? 0 : 1;
        int n = snprintf(l->texte, sizeof l->texte, "( %s ) - ( %s )",
                         comptes[a].texte, comptes[1-a].texte);
        if (n <= 0 || n >= (int)sizeof l->texte) return 3;
    }
    return 0;
}

static int construire(Lecture *r, Ligne *l)
{
    /* Une question portant sur deux personnes couvre le stock entier
       seulement si les faits nomment ces deux personnes et elles seules. */
    if (*r->autre) {
        bool premier = false, second = false;
        for (unsigned i = 0; i < r->n; ++i) {
            const char *nom = r->faits[i].acteur;
            if (!strcmp(nom, r->acteur)) premier = true;
            else if (!strcmp(nom, r->autre)) second = true;
            else return 3;
        }
        if (!premier || !second) return 3;
        *r->acteur = 0;
        if (!r->ecart) r->total = true;
    }
    for (unsigned i = 0; i < r->n; ++i) {
        if (!r->faits[i].transfert || !r->faits[i].destinataire) continue;
        /* Un seul stock connu exige le journal des rôles. Une expression
           arithmétique seule ne justifie pas le choix du signe. */
        return r->n > 2 ? transfert(r, l) : 3;
    }
    int special = relation(r, l);
    if (special != 1) return special;
    /* Détecter un bénéficiaire indéterminé avant de filtrer par personne. */
    const char *premier = NULL;
    bool collectif = false;
    for (unsigned i = 0; i < r->n; ++i) {
        const Donnee *f = &r->faits[i];
        if (*f->acteur) {
            if (!premier) premier = f->acteur;
            else if (strcmp(premier, f->acteur)) collectif = true;
        } else if (collectif && *r->acteur && (f->action == '+' || f->action == '-'))
            return 3;
    }
    unsigned retenus = 0;
    char objet[64] = "", acteur[64] = "";
    bool plusieurs = false, changement = false;
    int64_t solde = 0;
    for (unsigned i = 0; i < r->n; ++i) {
        const Donnee *f = &r->faits[i];
        /* Un total annoncé est une contrainte à vérifier, jamais un ajout. */
        if (f->ensemble && retenus && f->action != '+' && f->action != '-') {
            if (i + 1 != r->n || f->valeur != solde ||
                (*objet && *f->objet && strcmp(objet, f->objet))) return 3;
            continue;
        }
        if (r->partage && i + 1 == r->n) {
            if (!r->chacun || !retenus || !f->valeur || solde % f->valeur) return 3;
            char valeur[16];
            snprintf(valeur, sizeof valeur, "%u", f->valeur);
            return relier(l, '/', valeur) ? 0 : 3;
        }
        if (f->par) return 2;
        char terme[80];
        int64_t v = f->valeur;
        const char *unite = f->objet;
        snprintf(terme, sizeof terme, "%u", f->valeur);
        /* Les facteurs d'un lot restent liés avant tout ajout ou retrait. */
        while (i+1 < r->n && r->faits[i+1].par) {
            const Donnee *g = &r->faits[++i];
            if (!*unite || !*g->objet || !strcmp(unite, g->objet) ||
                g->transfert || g->action == '-') return 3;
            size_t k = strlen(terme);
            int n = snprintf(terme + k, sizeof terme - k, " * %u", g->valeur);
            if (n < 0 || (size_t)n >= sizeof terme - k) return 3;
            v *= g->valeur;
            if (v > INT32_MAX) return 3;
            unite = g->objet;
        }
        if (*r->objet && *unite && strcmp(r->objet, unite)) {
            /* Un filtre explicite autorise une autre catégorie. Un prix
               ou une capacité liés au calcul ne sont pas un autre stock. */
            if ((!r->filtre && !*r->acteur) || f->action == '-' || r->total ||
                est(unite, "кілограм метр літр година гривня")) return 3;
            continue;
        }
        if (*objet && *unite && strcmp(objet, unite)) return 3;
        if (*unite) strcpy(objet, unite);
        if (r->manger && est(objet, "книга книжка олівець")) return 3;
        if (*r->acteur && *f->acteur && strcmp(r->acteur, f->acteur)) {
            /* Un geste d'autrui peut changer le solde demandé. Seul le
               journal des transferts peut départager les deux rôles. */
            if (f->transfert) return 3;
            continue;
        }
        if (*f->acteur) {
            if (*acteur && strcmp(acteur, f->acteur)) plusieurs = true;
            strcpy(acteur, f->acteur);
        } else if (*r->acteur && !*acteur && r->n > 1 && !r->reste) return 2;
        char op = f->action;
        if (op == '/' || op == '*') return 2;
        if (op == '-' && (!retenus || plusieurs || v > solde)) return 3;
        if (retenus && op != '+' && op != '-' && !r->total && !plusieurs) return 2;
        if (retenus && (op == '+' || op == '-')) changement = true;
        if (!retenus) strcpy(l->texte, terme);
        else if (!relier(l, op == '-' ? '-' : '+', terme)) return 3;
        solde += op == '-' ? -v : v;
        if (solde > INT32_MAX) return 3;
        ++retenus;
    }
    if (!retenus || (r->reste && !changement && !r->total)) return 2;
    if (!*objet && !r->calcul && !r->total) return 2;
    if (*r->acteur && !*acteur && !r->reste) return 2;
    if (retenus == 1 && !*r->objet && !*r->acteur && !strchr(l->texte, '*')) return 2;
    return 0;
}

/* Avec un stock initial et un seul mouvement, la question peut désigner
   l'un de ces deux faits. « Додали » et « додала » ont le même lemme.
   Une demande sur un autre verbe ne justifie aucun calcul de solde. */
static int fait_demande(const Texte *t, const Lecture *r, Ligne *l)
{
    const Donnee *a = r->faits, *b = a + 1;
    if (r->partage || r->calcul || r->comparaison || r->ecart) return 1;
    const char *cible = NULL;
    for (unsigned i = r->question; i < r->fin_question; ++i) {
        const char *lemme = NULL;
        char op = action(mot(t, i), &lemme);
        if (op != '+' && op != '-') continue;
        if (cible || !lemme || !*lemme) return 3;
        cible = lemme;
    }
    if (a->action != '=' || (r->avant && r->n > 2)) return 1;
    if (!r->avant && !cible) return 1;
    if (r->n != 2 || r->reste || (cible && r->avant) || b->par || b->relatif ||
        (b->action != '+' && b->action != '-') || (b->action == '-' && b->valeur > a->valeur) ||
        !*r->objet || strcmp(r->objet, a->objet) || !meme_objet(a, b) ||
        *r->acteur || *b->acteur || b->destinataire) return 3;
    if (cible && (!b->lemme || strcmp(cible, b->lemme))) return 3;
    snprintf(l->texte, sizeof l->texte, "%u", cible ? b->valeur : a->valeur);
    return 0;
}

/* Un prix, une fraction ou une périodicité modifie le rôle d'une quantité.
   Tant qu'une opération ne les consomme pas, refuser le bilan de stock. */
static bool compatible(const Texte *t, const Lecture *r)
{
    unsigned comparaisons = 0;
    for (unsigned i = 0; i < t->n; ++i) {
        const char *s = mot(t, i);
        /* Une durée et un débit ne s'additionnent pas comme deux stocks. */
        if (r->n >= 2 && est(s, "на за") &&
            est(mot(t,i+1), "годину день тиждень хвилину місяць рік")) return false;
        /* Les paires et les durées simultanées demandent leur propre unité. */
        if (est(s, "пара пари пар одночасно паралельно")) return false;
        if (appartient_question(r, i) && est(s, "спочатку") && r->n >= 2 &&
            est(mot(t, 0), "зараз тепер")) return false;
        if (est(s, "удвічі вдвічі утричі втричі двічі тричі удвоє вдвоє втроє утроє "
                   "відсоток відсотка відсотків відсотки відсотку процент процентів "
                   "дюжина дюжини дюжин півтора півтори половини третина третини чверть "
                   "середній середня середнє середньому однаково однакову однакові "
                   "щодня щороку щотижня щомісяця щогодини щохвилини")) return false;
        if (est(s, "більше менше більша менша більший менший більшу меншу"))
            ++comparaisons;
        if (est(s, "раз рази разів") && !est(mot(t, i+1), "більше менше")) return false;
        if (est(s, "один одна одне одні") &&
            est(mot(t, i+1), "одного одної одне одній одних іншої іншого")) return false;
        if (appartient_question(r, i) &&
            (est(s, "понеділок вівторок середу четвер п'ятницю суботу неділю") ||
             (verbe(s) == '-' && r->faits[0].action != '=')))
            return false;
        if (est(s, "з із серед") && est(mot(t, i+1), "них яких")) return false;
    }
    return !comparaisons || (comparaisons == 1 && (r->comparaison || r->ecart));
}

/* Pour une cadence constante, les trois unités doivent suivre A, B, A.
   La question porte sur B. La division doit fournir un entier exact. */
static int proportion(const Texte *t, const Lecture *r, Ligne *l)
{
    if (r->n != 3 || r->total || r->reste || r->partage || r->comparaison ||
        r->ecart || r->avant || r->groupe || *r->acteur || !*r->objet)
        return 1;
    const Donnee *a = r->faits, *b = a + 1, *c = b + 1;
    if (!*a->objet || !strcmp(a->objet, b->objet) || strcmp(a->objet, c->objet) ||
        strcmp(b->objet, r->objet)) return 1;
    for (unsigned i = 0; i < 3; ++i) {
        const Donnee *f = &r->faits[i];
        if (!f->valeur || f->par || f->ensemble ||
            (f->action && f->action != '=') || (*f->acteur && strcmp(a->acteur, f->acteur)))
            return 3;
    }
    bool cadence = est(mot(t, a->debut-1), "кожні кожен кожну кожний кожне");
    if (est(mot(t, b->debut-1), "за") && est(b->objet, "година хвилина секунда"))
        for (unsigned i = b->fin; i < t->n; ++i)
            if (est(mot(t, i), "швидкості швидкістю темпом темпі") &&
                est(mot(t, i-1), "самою самій же ж однаковою однаковій сталому однаковому самому"))
                cadence = true;
    bool origine = est(mot(t, a->debut-1), "з із зі") && est(mot(t, c->debut-1), "з із зі");
    for (unsigned i = a->fin; i < b->debut; ++i) {
        if (!strcmp(mot(t, i), ".")) return 3;
        if (origine && est(mot(t, i), "виходить виходять вийде виготовити отримують"))
            cadence = true;
    }
    if (!cadence) return 1;
    if ((b->valeur * c->valeur) % a->valeur) return 3;
    snprintf(l->texte, sizeof l->texte, "%u * %u / %u", b->valeur, c->valeur, a->valeur);
    return 0;
}

/* « У кожному ящику » peut introduire un facteur sans « по ».
   Vérifier le nom du contenant au locatif avant de lier deux valeurs. */
static bool lots(const Texte *t, Lecture *r)
{
    if (r->partage) return true;
    /* Un total de paquets suivi de leur répartition ne peut pas
       s'ajouter au contenu. Le registre contrôle les sous-groupes. */
    if (r->n >= 5 && est(mot(t, r->faits[0].fin), "пачки пачок") &&
        est(mot(t, r->faits[1].fin), "пачки пачок") &&
        est(mot(t, r->faits[3].fin), "пачки пачок") &&
        r->faits[2].par && r->faits[4].par) return false;
    for (unsigned i = 0; i < t->n; ++i) {
        const char *s = mot(t, i);
        if (!est(s, "кожен кожна кожне кожні кожний кожного кожної кожній кожному кожну"))
            continue;
        if (appartient_question(r, i)) return false;
        unsigned k = 0;
        while (k < r->n && r->faits[k].debut < i) ++k;
        if (!k) return false;
        Donnee *avant = &r->faits[k-1];
        if (k < r->n && est(s, "кожному кожній") && est(mot(t, i-1), "в у")) {
            char nom[64];
            if (nom_vesum(mot(t, i+1), 'l', nom)) {
                if (strcmp(avant->objet, nom)) return false;
                r->faits[k].par = true;
            }
        }
        if (!avant->par && (k == r->n || !r->faits[k].par)) return false;
    }
    return true;
}

/* Une salutation seule ne décrit aucun stock. Le calcul qui suit doit être
   entièrement reconnu par la même grammaire que la question sans salutation. */
static bool calcul_apres_salutation(const char *texte, size_t taille, Ligne *formule)
{
    if (taille >= LONGUEUR || memchr(texte, 0, taille)) return false;
    char copie[LONGUEUR];
    memcpy(copie, texte, taille);
    copie[taille] = 0;
    char *suite = strpbrk(copie, "!.,");
    if (!suite) return false;
    *suite++ = 0;
    Ligne salutation, demande;
    if (normaliser_calcul(copie, &salutation) ||
        (strcmp(salutation.texte, "добрий день") && strcmp(salutation.texte, "вітаю") &&
         strcmp(salutation.texte, "привіт") && strcmp(salutation.texte, "добрий вечір")))
        return false;
    suite += strspn(suite, "!. \r\n\t");
    char *fin = suite + strlen(suite);
    while (fin > suite && (fin[-1] == '\n' || fin[-1] == '\r')) *--fin = 0;
    if (normaliser_calcul(suite, &demande)) return false;
    const char prefixe[] = "скільки буде ";
    if (strncmp(demande.texte, prefixe, sizeof prefixe - 1)) return false;
    const char *expression = demande.texte + sizeof prefixe - 1;
    Expression e;
    int resultat;
    if (analyser_calcul(expression, UK, &e) || e.affirmation || evaluer_calcul(&e, &resultat))
        return false;
    strcpy(formule->texte, expression);
    return true;
}

/* La dernière étape visitée explique le refus du lecteur de prose.
   Les autres lecteurs restent libres de proposer leur propre analyse. */
int examiner_prose(const char *texte, size_t taille, Ligne *formule, const char **etape)
{
    *etape="entrée";
    if (!texte || !taille || !formule) return 2;
    if (calcul_apres_salutation(texte, taille, formule)) return 0;
    *etape="âges ou tarifs";
    int special = ages(texte, taille, formule);
    if (special == 2) special = tarifs(texte, taille, formule);
    if (special != 2) return special;
    Texte *t = calloc(1, sizeof *t);
    if (!t) return 5;
    Lecture r = {0};
    *etape="découpage";
    int code = decouper(t, texte, taille);
    if (!code) {
        *etape="question";
        code = question(t, &r);
    }
    if (!code) {
        *etape="quantités";
        code = relever(t, &r);
    }
    for (unsigned i = 0; !code && i < r.n; ++i) {
        *etape="rôles";
        code = decrire(t, &r, i);
    }
    Ligne proposition = {0};
    if (!code) {
        *etape="compatibilité";
        if (!compatible(t, &r)) code=3;
        else {
            *etape="cible";
            code=fait_demande(t, &r, &proposition);
        }
        if (code == 1) {
            *etape="proportion";
            code = proportion(t, &r, &proposition);
        }
        if (code == 1) {
            *etape="lots";
            if (!lots(t, &r)) code=3;
            else {
                *etape="composition";
                code=construire(&r, &proposition);
            }
        }
    }
    if (!code) {
        *etape="évaluation";
        Expression e;
        int resultat;
        if (analyser_calcul(proposition.texte, UK, &e) || evaluer_calcul(&e, &resultat))
            code = 3;
        else
            *formule = proposition;
    }
    free(t);
    return code;
}

int extraire_prose(const char *texte, size_t taille, Ligne *formule)
{
    const char *etape;
    return examiner_prose(texte, taille, formule, &etape);
}

typedef int (*Lecteur)(const char *, size_t, Ligne *);

static int confronter(const Lecteur *liste, size_t n, const char *texte,
                      size_t taille, Ligne *formule)
{
    bool trouve = false;
    for (size_t i = 0; i < n; ++i) {
        Ligne autre = {0};
        int code = liste[i](texte, taille, &autre);
        if (code == 2) continue;
        if (code) return code;
        if (trouve && strcmp(formule->texte, autre.texte)) return 3;
        *formule = autre;
        trouve = true;
    }
    return trouve ? 0 : 2;
}

/* Les règles spécialisées précèdent les lectures plus générales.
   Des lectures concurrentes à un même niveau imposent un refus. */
int grandeurs(const char *texte, size_t taille, Ligne *formule)
{
    if (!texte || !taille || memchr(texte, 0, taille)) return 2;
    if (memchr(texte, '#', taille)) return composer_recit(texte,taille,formule,NULL);
    /* Même priorité pour les appels directs depuis l'atelier. */
    int don=mouvements_explicites(texte,taille,formule);
    if (don!=2) return don;
    int ferme=ferme_autonome(texte,taille,formule,NULL);
    if (ferme!=2) return ferme;
    Ligne prix = {0}, fraction = {0};
    bool a = ventes(texte, taille, &prix) == 0;
    bool b = parts(texte, taille, &fraction) == 0;
    if (!a && !b) {
        /* Les expressions de prix et les parts ont déjà été analysées.
           Chercher ensuite une relation entre les autres grandeurs. */
        static const Lecteur lecteurs[] = {
            comparaisons, achats, durees, groupes, moyennes, mesures
        };
        static const Lecteur relations[] = {
            reformuler, transferts, repartition, cadences, commerce
        };
        int code = confronter(lecteurs, sizeof lecteurs / sizeof *lecteurs, texte, taille, formule);
        if (code != 2) return code;
        /* Une comparaison entre personnes conserve toutes ses contraintes. */
        code = reseau(texte, taille, formule);
        if (code != 2) return code;
        code = confronter(relations, sizeof relations / sizeof *relations, texte, taille, formule);
        return code == 2 ? composer_recit(texte, taille, formule, NULL) : code;
    }
    if (a && b && strcmp(prix.texte, fraction.texte)) return 3;
    *formule = a ? prix : fraction;
    return 0;
}

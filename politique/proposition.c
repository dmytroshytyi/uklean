/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "proposition.h"
#include <string.h>

/* Grammaire de proposition uniquement. Aucun mot de l'entrée ne devient
   du code. On refuse toute phrase dont il reste une partie inexpliquée. */
enum { MAX_TEXTE = 1024, MAX_MOTS = 96, MAX_MOT = 40 };
typedef struct {
    char mots[MAX_MOTS + 1][MAX_MOT];
    unsigned n, position, ambiguites;
    bool strict;
} Lecture;

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

/* Deux octets par lettre ukrainienne. Même casse en C natif et en WASM,
   sans changer la locale du processus. */
static bool ukrainien(const char *s, char *resultat)
{
    static const char haut[] = "АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
    static const char bas[]  = "абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";
    if ((unsigned char)*s < 128 || !s[1]) return false;
    for (size_t i = 0; i < sizeof haut - 1; i += 2)
        if (!memcmp(s,haut+i,2) || !memcmp(s,bas+i,2)) {
            memcpy(resultat,bas+i,2);
            return true;
        }
    return false;
}

static bool decouper(Lecture *l, const char *s)
{
    static const char *const signes[] = {
        "<=", ">=", "==", "..", "≤", "≥", "…", "–", "—", "‑", "-", "=", "<", ">", ":", ",", "."
    };
    for (size_t i = 0; s[i]; ++i) if (i >= MAX_TEXTE) return false;
    while (*s) {
        if (*s == ' ' || *s == '\t') { ++s; continue; }
        if (!strncmp(s,"\xC2\xA0",2)) { s += 2; continue; }
        if (l->n == MAX_MOTS) return false;
        char *mot = l->mots[l->n++];
        size_t n = 0;
        if (chiffre(*s)) {
            if (*s == '0' && chiffre(s[1])) return false;
            while (chiffre(*s)) {
                if (n == 5) return false;
                mot[n++] = *s++;
            }
        } else {
            for (size_t i = 0; i < sizeof signes/sizeof *signes; ++i) {
                size_t k = strlen(signes[i]);
                if (!strncmp(s,signes[i],k)) {
                    memcpy(mot,signes[i],k);
                    s += k;
                    n = k;
                    break;
                }
            }
            if (n) continue;
            for (;;) {
                if (n+2 >= MAX_MOT) return false;
                if (*s >= 'A' && *s <= 'Z') mot[n++] = (char)(*s++ + 'a' - 'A');
                else if ((*s >= 'a' && *s <= 'z') || chiffre(*s)) mot[n++] = *s++;
                else if (ukrainien(s,mot+n)) { n += 2; s += 2; }
                else break;
            }
            if (!n) return false;
        }
    }
    return l->n != 0;
}

/* Chaque appel consomme au plus un mot entier. La dernière case vide
   sert de sentinelle, y compris si la phrase est incomplète. */
static bool prendre(Lecture *l, const char *choix)
{
    const char *mot = l->mots[l->position];
    size_t n = strlen(mot);
    if (!n) return false;
    while (*choix) {
        size_t k = strcspn(choix," ");
        if (k == n && !memcmp(mot,choix,n)) { ++l->position; return true; }
        choix += k + (choix[k] != 0);
    }
    return false;
}

static bool nombre(Lecture *l, unsigned *n)
{
    const char *mot = l->mots[l->position];
    if (!chiffre(*mot)) return false;
    unsigned v = 0;
    while (*mot) {
        v = 10u*v + (unsigned)(*mot++ - '0');
        if (v > 65535) return false;
    }
    *n = v;
    ++l->position;
    return true;
}

typedef enum { SANS_CHAMP, TTL, LONGUEUR } Champ;
typedef enum { ABSENT, EGAL, INF, SUP, INF_EGAL, SUP_EGAL, INVALIDE } Comparaison;
typedef struct { unsigned bas, haut; bool vu; } Intervalle;

static Champ champ(Lecture *l)
{
    prendre(l,"його їх");
    prendre(l,"значення");
    prendre(l,"поле поля полем");
    if (prendre(l,"ttl")) return TTL;
    if (prendre(l,"час часом")) {
        if (!prendre(l,"життя")) return SANS_CHAMP;
        prendre(l,"пакета пакету");
        return TTL;
    }
    prendre(l,"загальна загальною повна повною");
    if (!prendre(l,"довжина довжиною розмір розміром")) return SANS_CHAMP;
    prendre(l,"пакета пакету");
    return LONGUEUR;
}

static bool octets(Lecture *l) { return prendre(l,"байт байти байта байтів байтами"); }

static Comparaison signe(Lecture *l)
{
    if (prendre(l,"= ==")) return EGAL;
    if (prendre(l,"<")) return INF;
    if (prendre(l,">")) return SUP;
    if (prendre(l,"<= ≤")) return INF_EGAL;
    if (prendre(l,">= ≥")) return SUP_EGAL;
    return ABSENT;
}

static Comparaison comparaison(Lecture *l)
{
    Comparaison op = signe(l);
    if (op != ABSENT) return op;
    if (prendre(l,"дорівнює рівно")) return EGAL;
    if (prendre(l,"щонайменше принаймні мінімум")) return SUP_EGAL;
    if (prendre(l,"до максимум щонайбільше")) return INF_EGAL;
    if (prendre(l,"понад перевищує")) return SUP;
    bool negation = prendre(l,"не");
    if (negation && prendre(l,"перевищує")) return INF_EGAL;
    if (prendre(l,"менш менше менший менша меншим меншою нижче нижчий нижча нижчим нижчою"))
        op = negation ? SUP_EGAL : INF;
    else if (prendre(l,"більш більше більший більша більшим більшою вище вищий вища вищим вищою"))
        op = negation ? INF_EGAL : SUP;
    else return negation ? INVALIDE : ABSENT;
    if (prendre(l,",")) {
        if (!prendre(l,"ніж")) return INVALIDE;
    } else prendre(l,"за від ніж");
    return op;
}

/* Les intervalles sont fermés. Une inégalité stricte décale la borne
   d'une unité. L'intersection de contraintes incompatibles est refusée. */
static bool borner(Intervalle *r, Champ c, Comparaison op, unsigned v)
{
    unsigned limite = c == TTL ? 255u : 65535u;
    if (v > limite || (op == INF && !v) || (op == SUP && v == limite)) return false;
    if (op == INF) { --v; op = INF_EGAL; }
    if (op == SUP) { ++v; op = SUP_EGAL; }
    if (op != EGAL && op != SUP_EGAL && op != INF_EGAL) return false;
    if (op != INF_EGAL && v > r->bas) r->bas = v;
    if (op != SUP_EGAL && v < r->haut) r->haut = v;
    r->vu = true;
    return r->bas <= r->haut;
}

static bool valeur(Lecture *l, Champ c, unsigned *v)
{
    return nombre(l,v) && (!octets(l) || c == LONGUEUR);
}

/* Lecture de gauche à droite de « 2 ≤ TTL < 64 ». À gauche du champ,
   on inverse le sens de la première comparaison. */
static bool inverse(Lecture *l, Intervalle r[], Champ *dernier)
{
    static const Comparaison miroir[] = {ABSENT, EGAL, SUP, INF, SUP_EGAL, INF_EGAL};
    unsigned v;
    if (!nombre(l,&v)) return false;
    bool unite = octets(l);
    Comparaison gauche = signe(l);
    Champ c = champ(l);
    if (!c || (unite && c != LONGUEUR) || !borner(&r[c],c,miroir[gauche],v)) return false;
    *dernier = c;
    Comparaison droite = signe(l);
    if (droite == ABSENT) return true;
    if (gauche == EGAL || droite == EGAL ||
        ((gauche == INF || gauche == INF_EGAL) != (droite == INF || droite == INF_EGAL))) return false;
    return valeur(l,c,&v) && borner(&r[c],c,droite,v);
}

/* Dans la prose, « до » sans « включно » laisse ouverte la question
   de la borne. Repérer le mot lors de sa consommation, avant toute
   intersection. Un deuxième passage donne la lecture stricte. */
static Comparaison plafond(Lecture *l, bool ambigu)
{
    if (prendre(l,"включно") || !ambigu) return INF_EGAL;
    ++l->ambiguites;
    return l->strict ? INF : INF_EGAL;
}

static bool condition(Lecture *l, Intervalle r[], Champ *dernier, bool reprise)
{
    if (chiffre(l->mots[l->position][0])) return inverse(l,r,dernier);
    unsigned debut = l->position;
    bool minimum = prendre(l,"мінімальний мінімальна мінімальним мінімальною");
    bool maximum = !minimum && prendre(l,"максимальний максимальна максимальним максимальною");
    Champ c = champ(l);
    if (!c) {
        if (!reprise || l->position != debut) return false;
        c = *dernier;
    } else {
        *dernier = c;
        if (prendre(l,"має")) {
            if (!prendre(l,"бути значення")) return false;
        } else prendre(l,"становить :");
    }
    unsigned a, b;
    if (minimum || maximum)
        return valeur(l,c,&a) && borner(&r[c],c,minimum ? SUP_EGAL : INF_EGAL,a);
    bool plage = prendre(l,"у в");
    if (plage && !prendre(l,"межах діапазоні інтервалі")) return false;
    bool entre = prendre(l,"між");
    bool depuis = !entre && prendre(l,"від з");
    if (entre || depuis || plage || (l->position > debut && chiffre(l->mots[l->position][0]))) {
        if (!valeur(l,c,&a)) return false;
        bool ambigu = depuis && !strcmp(l->mots[l->position],"до");
        bool deux = entre ? prendre(l,"та і й") : depuis ? prendre(l,"до по") : prendre(l,"- – — .. …");
        if (deux) {
            if (!valeur(l,c,&b) || !borner(&r[c],c,SUP_EGAL,a) || !borner(&r[c],c,plafond(l,ambigu),b))
                return false;
            return true;
        }
        if (plage || entre) return false;
        if (depuis) prendre(l,"включно");
        return borner(&r[c],c,depuis ? SUP_EGAL : EGAL,a);
    }
    bool ambigu = !strcmp(l->mots[l->position],"до");
    Comparaison op = comparaison(l);
    if (!valeur(l,c,&a)) return false;
    if (op == INF_EGAL) op = plafond(l,ambigu);
    else if (op == SUP_EGAL) prendre(l,"включно");
    return borner(&r[c],c,op,a);
}

static bool paquet(Lecture *l)
{
    if (prendre(l,"ipv4")) {
        prendre(l,"- ‑");
        return prendre(l,"пакет пакети");
    }
    if (!prendre(l,"пакет пакети")) return false;
    prendre(l,"протоколу");
    return prendre(l,"ipv4");
}

static bool action(Lecture *l)
{
    return prendre(l,"прийняти прийми приймай прийміть приймайте приймати "
                     "пропустити пропускай пропусти пропустіть пропускайте пропускати "
                     "дозволь дозвольте дозволити дозволяй дозволяти дозволяйте");
}

static bool commande(Lecture *l)
{
    if (action(l)) {
        prendre(l,"лише тільки");
        return paquet(l);
    }
    return paquet(l) && action(l);
}

static bool si(Lecture *l)
{
    if (prendre(l,"за")) {
        if (!prendre(l,"умови")) return false;
        prendre(l,",");
        return prendre(l,"що");
    }
    return prendre(l,"якщо коли");
}

static bool liaison(Lecture *l)
{
    if (prendre(l,":")) return true;
    prendre(l,",");
    prendre(l,"лише тільки");
    if (prendre(l,"з із зі")) return true;
    if (prendre(l,"у в для")) return prendre(l,"якого яких");
    if (prendre(l,"що які")) return prendre(l,"має мають");
    return si(l);
}

static bool analyser(const char *texte, bool strict, Politique *sortie, unsigned *ambigu)
{
    Lecture l = {.strict=strict};
    Intervalle r[] = {{0}, {0,255,false}, {0,65535,false}};
    Champ precedent = SANS_CHAMP;
    if (!texte || !sortie || !decouper(&l,texte)) return false;
    if (prendre(&l,"будь") && !prendre(&l,"ласка")) return false;
    if (l.position) prendre(&l,",");
    unsigned debut = l.position;
    bool apres = si(&l);
    if (!apres && (l.position != debut || !commande(&l) || !liaison(&l))) return false;
    if (!condition(&l,r,&precedent,false)) return false;
    while (l.position < l.n) {
        bool virgule = prendre(&l,",");
        bool et = prendre(&l,"і та й а");
        if (!et && !virgule) break;
        if (apres && virgule && !et) break;
        if (et) prendre(&l,"також");
        bool avec = prendre(&l,"з із зі");
        if (!condition(&l,r,&precedent,et && !avec)) return false;
    }
    if (apres) {
        prendre(&l,"то");
        if (!commande(&l)) return false;
    }
    prendre(&l,".");
    if (l.position != l.n || !r[TTL].vu || !r[LONGUEUR].vu) return false;
    *ambigu = l.ambiguites;
    *sortie = (Politique){r[TTL].bas,r[TTL].haut,r[LONGUEUR].bas,r[LONGUEUR].haut};
    return true;
}

unsigned proposer(const char *texte, Politique *a, Politique *b)
{
    unsigned n;
    Politique incluse, exclue;
    if (!analyser(texte,false,&incluse,&n)) return 0;
    if (n && !analyser(texte,true,&exclue,&n)) return 0;
    *a = incluse;
    if (!n || (incluse.ttl_max == exclue.ttl_max &&
               incluse.longueur_max == exclue.longueur_max)) return 1;
    *b = exclue;
    /* Les contraintes de TTL et de longueur sont des intersections
       indépendantes. Les deux extrêmes de chaque axe suffisent. */
    return incluse.ttl_max != exclue.ttl_max &&
           incluse.longueur_max != exclue.longueur_max ? 4 : 2;
}

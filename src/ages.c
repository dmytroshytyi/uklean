/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Les deux âges sont rapportés à aujourd'hui. Une relation signifie
   âge(a) + date_a = (âge(b) + date_b) * facteur + écart.
   Une date future est positive, une date passée négative. */
enum { PERSONNES = 6, DATES = 9999 };
typedef struct {
    int a, b, date_a, date_b, facteur, ecart;
} Lien;
typedef struct {
    char noms[PERSONNES][64];
    char genres[PERSONNES];
    int n, nb_liens, connu, valeur, date, cible, quand;
    bool incoherent;
    Lien liens[PERSONNES];
} ProblemeAge;

typedef struct {
    const char *mots[MOTS];
    unsigned i, n;
    int sujet, objet;
} Suite;


static bool parmi(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    for (const char *s = liste; *s;) {
        size_t k = strcspn(s, " ");
        if (n == k && !memcmp(mot, s, n)) return true;
        s += k;
        if (*s) ++s;
    }
    return false;
}

static bool lire_mot(Suite *s, const char *liste)
{
    if (s->i >= s->n || !parmi(s->mots[s->i], liste)) return false;
    ++s->i;
    return true;
}

static int nombre_age(Suite *s)
{
    unsigned v;
    unsigned lus = lire_numeral(s->mots + s->i, s->n - s->i, &v);
    if (!lus || v > DATES) return -1;
    s->i += lus;
    return (int)v;
}

static int temps(Suite *s)
{
    if (lire_mot(s, "буде виповниться")) return 1;
    return lire_mot(s, "було був була") ? -1 : 0;
}

/* « Через три роки » et « три роки тому » ont des signes opposés. */
static bool instant(Suite *s, int *t)
{
    if (lire_mot(s, "зараз наразі сьогодні тепер нині")) {
        *t = 0;
        return true;
    }
    Suite essai = *s;
    bool futur = lire_mot(&essai, "через за");
    int n = nombre_age(&essai);
    if (n < 0 || !lire_mot(&essai, "років роки рік літ") || (!futur && !lire_mot(&essai, "тому"))) return false;
    *t = futur ? n : -n;
    *s = essai;
    return true;
}

/* Les prénoms étrangers peuvent manquer dans VESUM. Accepter une flexion
   régulière seulement si elle désigne un unique participant déjà identifié. */
bool meme_racine_age(const char *a, const char *b)
{
    size_t n = 0;
    while (a[n] && a[n] == b[n]) ++n;
    if (n < 4) return false;
    while (n && ((unsigned char)a[n] & 0xc0) == 0x80) --n;
    return (!a[n] || parmi(a + n, "а я і у и ї ю ові еві")) &&
           (!b[n] || parmi(b + n, "а я і у и ї ю ові еві"));
}

/* L'index de prénoms ne conserve pas le genre. Ne pas le déduire
   de la seule terminaison du nom (par exemple « Микола »). */
static char genre(const char *nom)
{
    if (parmi(nom, "сестра мама донька олена оля ольга марія марійка анна ганна "
                   "тетяна світлана ірина наталія наталя юлія софія катерина катя "
                   "оксана леся галина надія любов маша дарина віра алла лілія")) return 'f';
    if (parmi(nom, "брат тато син друг племінник марко микола ілля петро павло "
                   "іван тарас андрій дмитро максим антон василь сергій богдан "
                   "олександр олексій артем данило ярослав юрій володимир")) return 'm';
    return 0;
}

static int personne(Suite *s, ProblemeAge *p, int autre)
{
    static const char *const famille[] = {
        "брат брата брату братові", "сестра сестри сестрі сестру",
        "мама мамі маму мами мати матір матері", "тато татові тата батько батькові батька батьку",
        "син сина сину синові", "донька доньки доньці доньку дочка дочки дочці дочку",
        "племінник племінника племіннику племінникові", "друг друга другові другу"
    };
    lire_mot(s, "вік віку");
    bool possession = lire_mot(s, "свою свого своєї її його мій моя моїй моєму");
    if (s->i >= s->n) return -1;
    const char *mot = s->mots[s->i++];
    char nom[64];
    if (parmi(mot, "він вона їй йому нього неї")) {
        int i = -1;
        if (autre >= 0 && p->n == 2) i = 1 - autre;
        else if (s->sujet >= 0 && s->sujet == p->cible) i = s->sujet;
        else if (p->n == 1) i = 0;
        char g = parmi(mot, "вона їй неї") ? 'f' : 'm';
        if (i < 0 || i == autre || parmi(p->noms[i], "я ти тобі тебе") ||
            (p->genres[i] && p->genres[i] != g)) {
            p->incoherent = p->connu >= 0;
            return -1;
        }
        p->genres[i] = g;
        return i;
    }
    if (strlen(mot) >= sizeof nom || (unsigned char)*mot < 128 ||
        parmi(mot, "не скільки буде було років на через або можливо приблизно десь більше менше хтось комусь невідомо ніхто")) return -1;
    const char *d = destinataire(mot);
    if (parmi(mot, "я мені мене")) strcpy(nom, "я");
    else if (d) strcpy(nom, d);
    else if (!nom_vesum(mot, autre >= 0 ? 'p' : 'n', nom) &&
             !nom_vesum(mot, autre >= 0 ? 'n' : 'p', nom)) strcpy(nom, mot);
    for (size_t j = 0; j < sizeof famille / sizeof *famille; ++j)
        if (parmi(mot, famille[j])) {
            size_t k = strcspn(famille[j], " ");
            memcpy(nom, famille[j], k);
            nom[k] = 0;
            /* Un nom de parenté suivi d'un prénom garde son possesseur. */
            if (!possession && s->i < s->n) {
                const char *x = s->mots[s->i];
                unsigned v;
                if (!parmi(x, "в у на за була був буде було удвічі вдвічі втричі утричі має сьогодні зараз через наразі років , і та") &&
                    !lire_numeral(s->mots + s->i, s->n - s->i, &v) &&
                    strlen(x) + k + 1 < sizeof nom) {
                    strcat(nom, " ");
                    strcat(nom, x);
                    ++s->i;
                }
            }
        }
    int choix = -1;
    for (int i = 0; i < p->n; ++i) {
        if (!strcmp(nom, p->noms[i])) return i;
        if (meme_racine_age(nom, p->noms[i])) {
            if (choix >= 0) return -1;
            choix = i;
        }
    }
    if (choix >= 0) return choix;
    if (p->n == PERSONNES) return -1;
    strcpy(p->noms[p->n], nom);
    nom[strcspn(nom, " ")] = 0;
    p->genres[p->n] = genre(nom);
    return p->n++;
}

static bool proposition(Suite *s, ProblemeAge *p)
{
    bool meme = s->sujet >= 0 && lire_mot(s, "і та");
    bool relatif = s->objet >= 0 && lire_mot(s, "який яка");
    lire_mot(s, "а то якщо");
    int t = 0;
    bool date = instant(s, &t);
    bool question = lire_mot(s, "скільки");
    bool unite = false;
    if (question) {
        unite = lire_mot(s, "років літ");
        if (!date) date = instant(s, &t);
    }
    int sens = temps(s);
    int a = meme ? s->sujet : relatif ? s->objet : personne(s, p, -1);
    s->sujet = a;
    s->objet = -1;
    if (a < 0) return false;
    if (!date) date = instant(s, &t);
    if (!sens) sens = temps(s);
    if (!date) date = instant(s, &t);
    if (question) {
        if (!unite) unite = lire_mot(s, "років літ");
        if (!date) date = instant(s, &t);
        if (p->cible >= 0 || (!unite && !date) || (sens && t * sens <= 0)) return false;
        p->cible = a;
        p->quand = t;
        return true;
    }
    int facteur = 1, ecart = 0;
    if (lire_mot(s, "вдвічі удвічі двічі")) facteur = 2;
    else if (lire_mot(s, "втричі утричі тричі")) facteur = 3;
    else if (lire_mot(s, "у в")) {
        facteur = nombre_age(s);
        if (facteur < 2 || !lire_mot(s, "рази разів")) return false;
    } else if (lire_mot(s, "на")) {
        ecart = nombre_age(s);
        if (ecart <= 0 || !lire_mot(s, "років роки рік літ")) return false;
    } else {
        lire_mot(s, "має виповнилося");
        int v = nombre_age(s);
        if (v < 0 || !lire_mot(s, "років роки рік літ")) return false;
        if (!date) date = instant(s, &t);
        if (sens && t * sens <= 0) return false;
        if (p->connu >= 0) {
            p->incoherent = a == p->connu && v - t != p->valeur - p->date;
            return false;
        }
        p->connu = a;
        p->valeur = v;
        p->date = t;
        return true;
    }
    bool jeune = lire_mot(s, "молодший молодша менший менша");
    if (!jeune && !lire_mot(s, "старший старша більший більша")) return false;
    lire_mot(s, ",");
    if (!lire_mot(s, "за від ніж") || (sens && t * sens <= 0)) return false;
    int b = personne(s, p, a), autre = t;
    s->objet = b;
    if (b < 0 || p->nb_liens == PERSONNES) return false;
    int repere = temps(s);
    instant(s, &autre);
    if (repere && autre * repere <= 0) return false;
    Lien l = {a, b, t, autre, facteur, ecart};
    if (jeune) l = (Lien){b, a, autre, t, facteur, ecart};
    p->liens[p->nb_liens++] = l;
    return true;
}

/* Conserver l'expression qui justifie le résultat, y compris les décalages
   temporels. La grammaire des calculs et Lean la vérifieront ensuite. */
static bool appliquer(Ligne *f, int *v, char op, int n)
{
    if (n == 0 || (n == 1 && (op == '*' || op == '/'))) return true;
    if (n < 0) {
        op = '-';
        n = -n;
    }
    if (op == '/') {
        if (*v % n) return false;
        *v /= n;
    } else if (op == '*') *v *= n;
    else *v += op == '+' ? n : -n;
    if (*v < 0 || *v > DATES) return false;
    Ligne copie = *f;
    int k = snprintf(f->texte, sizeof f->texte,
                     op == '*' || op == '/' ? "( %s ) %c %d" : "%s %c %d",
                     copie.texte, op, n);
    return k > 0 && k < LONGUEUR;
}

static int calcul_age(const ProblemeAge *p, Ligne *f)
{
    if (p->cible < 0 || p->connu < 0) return 2;
    if (p->nb_liens != p->n - 1) return 3;
    Ligne ages_connus[PERSONNES] = {0};
    int valeurs[PERSONNES] = {0};
    Ligne *debut = &ages_connus[p->connu];
    snprintf(debut->texte, sizeof debut->texte, "%d", p->valeur);
    valeurs[p->connu] = p->valeur;
    if (!appliquer(debut, &valeurs[p->connu], '+', -p->date)) return 3;
    for (int i = 0; i < p->nb_liens; ++i) {
        bool change = false;
        for (int j = 0; j < p->nb_liens; ++j) {
            Lien l = p->liens[j];
            bool inverse = ages_connus[l.a].texte[0] != 0;
            int a = inverse ? l.b : l.a, b = inverse ? l.a : l.b;
            if (ages_connus[a].texte[0] || !ages_connus[b].texte[0]) continue;
            Ligne *x = &ages_connus[a];
            *x = ages_connus[b];
            int v = valeurs[b];
            if (!appliquer(x, &v, '+', inverse ? l.date_a : l.date_b) ||
                !appliquer(x, &v, '+', inverse ? -l.ecart : 0) ||
                !appliquer(x, &v, inverse ? '/' : '*', l.facteur) ||
                !appliquer(x, &v, '+', inverse ? -l.date_b : l.ecart) ||
                (!inverse && !appliquer(x, &v, '+', -l.date_a)))
                return 3;
            valeurs[a] = v;
            change = true;
        }
        if (!change) break;
    }
    for (int i = 0; i < p->n; ++i) if (!ages_connus[i].texte[0]) return 3;
    int v = valeurs[p->cible];
    Ligne resultat = ages_connus[p->cible];
    if (!appliquer(&resultat, &v, '+', p->quand)) return 3;
    *f = resultat;
    return 0;
}

int ages(const char *texte, size_t taille, Ligne *formule)
{
    char copie[2048];
    if (!texte || !formule || !taille || taille >= sizeof copie || memchr(texte, 0, taille))
        return 2;
    memcpy(copie, texte, taille);
    copie[taille] = 0;
    ProblemeAge p = {.connu = -1, .cible = -1};
    char *suite = NULL;
    for (char *phrase = strtok_r(copie, ".?!;\r\n", &suite); phrase;
         phrase = strtok_r(NULL, ".?!;\r\n", &suite)) {
        Ligne l;
        if (normaliser_calcul(phrase, &l)) return 2;
        Suite s = {.sujet = -1, .objet = -1};
        char *reste = NULL;
        for (char *m = strtok_r(l.texte, " ", &reste); m; m = strtok_r(NULL, " ", &reste)) {
            if (s.n == MOTS) return 2;
            s.mots[s.n++] = m;
        }
        while (s.i < s.n) {
            if (!proposition(&s, &p)) return p.incoherent ? 3 : 2;
            if (s.i < s.n && !lire_mot(&s, ",") && !parmi(s.mots[s.i], "і та")) return 2;
        }
    }
    return calcul_age(&p, formule);
}

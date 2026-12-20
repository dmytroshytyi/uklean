/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "semantique.h"
#include <stdlib.h>
#include <string.h>

enum { PATRONS = 128, NOMBRES = 128, OBJETS = 64 };
enum { VALEUR = 1, OBJET = 2 };

typedef struct {
    char nom[32];
    Evenement evenement;
    Ligne exemples[LANGUES];
    unsigned parametres, autre_valeur;
} Patron;

typedef struct { unsigned valeur; char mots[LANGUES][64]; } Numeral;

typedef struct { char id[32], mots[LANGUES][64]; } Objet;

struct Banque {
    Objet objets[OBJETS];
    Patron patrons[PATRONS];
    Numeral nombres[NOMBRES];
    Contrainte contraintes[TRAITS];
    unsigned np, nn, nc, no;
};

static const char *const actions[] = {
    [DEBUT] = "debut", [AJOUT] = "ajout", [ETAPES] = "etapes", [CARRE] = "carre",
    [TOTAL] = "total", [CIBLE] = "cible", [REPRISE] = "reprise", [ENSEMBLE] = "ensemble",
    [UNIQUE] = "unique", [RESULTAT] = "resultat"
};

const char *nom_action(Action action)
{
    return (unsigned)action <= RESULTAT ? actions[action] : NULL;
}

static bool entier(const char *s, unsigned *n)
{
    size_t k = strlen(s);
    if (!k || k > 4 || (k > 1 && *s == '0') || strspn(s, "0123456789") != k)
        return false;
    *n = (unsigned)strtoul(s, NULL, 10);
    return true;
}

static bool copier(char *dest, size_t taille, const char *s)
{
    if (!*s || strlen(s) >= taille)
        return false;
    strcpy(dest, s);
    return true;
}

static bool identifiant(const char *s)
{
    return *s && strspn(s, "abcdefghijklmnopqrstuvwxyz0123456789_-") == strlen(s);
}

/* Les mots du dictionnaire sont normalisés comme les phrases. */
static bool groupe(const char *s, char *dest, size_t taille)
{
    char texte[LONGUEUR];
    Ligne ligne;
    if (strlen(s) + 2 > sizeof texte)
        return false;
    strcpy(texte, s);
    strcat(texte, ".");
    if (normaliser(texte, &ligne))
        return false;
    ligne.texte[strlen(ligne.texte) - 1] = 0;
    return copier(dest, taille, ligne.texte);
}

/* Éviter deux segmentations possibles au début d'un même groupe. */
static bool prefixe(const char *a, const char *b)
{
    size_t n = strlen(a);
    return !strncmp(a, b, n) && (!b[n] || b[n] == ' ');
}

static bool objet(Banque *b, char **champs)
{
    if (b->no == OBJETS)
        return false;
    Objet *o = &b->objets[b->no];
    if (!identifiant(champs[1]) || !strcmp(champs[1], "-") ||
        !copier(o->id, sizeof o->id, champs[1]))
        return false;
    for (unsigned l = 0; l < LANGUES; ++l) {
        char *mot = o->mots[l];
        if (!groupe(champs[l + 2], mot, sizeof o->mots[l]) || strpbrk(mot, " 0123456789"))
            return false;
        for (unsigned i = 0; i < b->no; ++i)
            if (!strcmp(b->objets[i].id, o->id) || !strcmp(b->objets[i].mots[l], mot))
                return false;
        for (unsigned i = 0; i < b->nn; ++i)
            if (prefixe(mot, b->nombres[i].mots[l]))
                return false;
    }
    ++b->no;
    return true;
}

static bool nombre(Banque *b, char **champs)
{
    if (b->nn == NOMBRES)
        return false;
    Numeral *n = &b->nombres[b->nn];
    if (!entier(champs[1], &n->valeur))
        return false;
    for (unsigned l = 0; l < LANGUES; ++l) {
        if (!groupe(champs[l + 2], n->mots[l], sizeof n->mots[l]) ||
            strpbrk(n->mots[l], "0123456789"))
            return false;
        for (unsigned i = 0; i < b->nn; ++i) {
            const char *a = b->nombres[i].mots[l], *c = n->mots[l];
            if ((prefixe(a, c) || prefixe(c, a)) &&
                (strcmp(a, c) || b->nombres[i].valeur != n->valeur))
                return false;
        }
        for (unsigned i = 0; i < b->no; ++i)
            if (prefixe(b->objets[i].mots[l], n->mots[l]))
                return false;
    }
    ++b->nn;
    return true;
}

static bool contrainte(Banque *b, char **champs)
{
    if (b->nc == TRAITS)
        return false;
    Contrainte *c = &b->contraintes[b->nc];
    if (!groupe(champs[1], c->forme, sizeof c->forme) || strchr(c->forme, ' ') ||
        !groupe(champs[2], c->lemme, sizeof c->lemme) || strchr(c->lemme, ' ') ||
        !copier(c->traits, sizeof c->traits, champs[3]))
        return false;
    for (unsigned i = 0; i < b->nc; ++i)
        if (!strcmp(b->contraintes[i].forme, c->forme))
            return false;
    ++b->nc;
    return true;
}

/* Lire un nombre entier ou le plus long groupe attesté au début du mot. */
static size_t quantite(const Banque *b, const char *s, unsigned l, unsigned *v)
{
    size_t n = strspn(s, "0123456789");
    if (n) {
        char chiffres[5];
        if (n >= sizeof chiffres || (s[n] != ' ' && s[n] != '.'))
            return 0;
        memcpy(chiffres, s, n);
        chiffres[n] = 0;
        return entier(chiffres, v) ? n : 0;
    }
    for (unsigned i = 0; i < b->nn; ++i) {
        const char *mot = b->nombres[i].mots[l];
        size_t k = strlen(mot);
        if (k > n && !strncmp(mot, s, k) && (s[k] == ' ' || s[k] == '.')) {
            *v = b->nombres[i].valeur;
            n = k;
        }
    }
    return n;
}

/* Un même paramètre répété conserve sa valeur, même si sa position
   change entre les langues. Les autres mots restent littéraux. */
static bool abstraire(const Banque *b, const Ligne *ligne, unsigned l,
                      unsigned parametres, Ligne *modele, Evenement *e, bool *en_lettres)
{
    const char *s = ligne->texte;
    char *d = modele->texte;
    unsigned trouves = 0;
    while (*s) {
        unsigned v = 0;
        size_t k = (parametres & VALEUR) ? quantite(b, s, l, &v) : 0;
        if (k) {
            if ((trouves & VALEUR) && e->valeur != v)
                return false;
            if (en_lettres && (*s < '0' || *s > '9'))
                *en_lettres = true;
            trouves |= VALEUR;
            e->valeur = v;
            *d++ = '#';
        } else {
            k = strcspn(s, " .");
            const Objet *o = NULL;
            if (parametres & OBJET) {
                for (unsigned i = 0; i < b->no; ++i) {
                    const char *mot = b->objets[i].mots[l];
                    if (strlen(mot) == k && !memcmp(s, mot, k)) {
                        o = &b->objets[i];
                        break;
                    }
                }
            }
            if (o) {
                if ((trouves & OBJET) && strcmp(e->objet, o->id))
                    return false;
                trouves |= OBJET;
                strcpy(e->objet, o->id);
                *d++ = '@';
            } else {
                memcpy(d, s, k);
                d += k;
            }
        }
        s += k;
        if (*s)
            *d++ = *s++;
    }
    *d = 0;
    return trouves == parametres;
}

static bool concorde(const Banque *b, const Patron *p, unsigned l, unsigned params, Ligne *ligne)
{
    Evenement e = p->evenement;
    return abstraire(b, &p->exemples[l], l, params, ligne, &e, NULL) &&
           e.valeur == p->evenement.valeur && !strcmp(e.objet, p->evenement.objet);
}

static bool ajouter(Banque *b, char **c, bool trace)
{
    Patron p = {0};
    if (!identifiant(c[0]) || !copier(p.nom, sizeof p.nom, c[0]) ||
        !identifiant(c[2]) || !copier(p.evenement.objet, sizeof p.evenement.objet, c[2]))
        return false;
    unsigned a = 0;
    while (a <= RESULTAT && strcmp(c[1], actions[a]))
        ++a;
    if (a > RESULTAT || (a == DEBUT && !strcmp(c[2], "-")))
        return false;
    p.evenement.action = (Action)a;
    bool numerique = a <= TOTAL || a == RESULTAT;
    if (numerique ? !entier(c[3], &p.evenement.valeur) : strcmp(c[3], "-") != 0)
        return false;
    for (unsigned l = 0; l < LANGUES; ++l) {
        if (normaliser(c[l + 4], &p.exemples[l]))
            return false;
        Ligne essai;
        if (numerique && !concorde(b, &p, l, VALEUR, &essai))
            return false;
    }
    for (unsigned i = 0; i < b->np; ++i) {
        Patron *ancien = &b->patrons[i];
        if (strcmp(ancien->nom, p.nom))
            continue;
        if (ancien->parametres || ancien->evenement.action != p.evenement.action)
            return false;
        unsigned params = 0;
        if (ancien->evenement.valeur != p.evenement.valeur)
            params |= VALEUR;
        if (strcmp(ancien->evenement.objet, p.evenement.objet))
            params |= OBJET;
        if (!params)
            return false;
        for (unsigned l = 0; l < LANGUES; ++l) {
            Ligne x, y;
            if (!concorde(b, ancien, l, params, &x) || !concorde(b, &p, l, params, &y)
                || strcmp(x.texte, y.texte))
                return false;
            ancien->exemples[l] = x;
        }
        ancien->autre_valeur = p.evenement.valeur;
        ancien->parametres = params;
        if (trace)
            fprintf(stderr, "  Règle %s, %s\n", ancien->nom, ancien->exemples[UK].texte);
        return true;
    }
    if (b->np == PATRONS)
        return false;
    b->patrons[b->np++] = p;
    return true;
}

static bool enregistrer(Banque *b, char *ligne, bool trace)
{
    char *c[7] = {ligne};
    unsigned n = 1;
    for (char *s = ligne; *s; ++s) {
        if (*s != '\t')
            continue;
        if (n == 7 || s == c[n - 1])
            return false;
        *s = 0;
        c[n++] = s + 1;
    }
    if (!*c[n - 1])
        return false;
    if (!strcmp(c[0], "objet"))
        return !b->np && n == 5 && objet(b, c);
    if (!strcmp(c[0], "nombre"))
        return !b->np && n == 5 && nombre(b, c);
    if (!strcmp(c[0], "trait"))
        return !b->np && n == 4 && contrainte(b, c);
    return n == 7 && ajouter(b, c, trace);
}

Banque *charger_regles(const char *chemin, bool trace)
{
    FILE *f = fopen(chemin, "rb");
    if (!f) {
        perror("Règles sémantiques");
        return NULL;
    }
    Banque *b = calloc(1, sizeof *b);
    char ligne[2048];
    unsigned rang = 0;
    bool ok = b != NULL;
    while (ok && fgets(ligne, sizeof ligne, f)) {
        ++rang;
        char *fin = strchr(ligne, '\n');
        if (!fin || rang > 512) {
            ok = false;
            break;
        }
        if (fin > ligne && fin[-1] == '\r')
            --fin;
        *fin = 0;
        if (*ligne && *ligne != '#')
            ok = enregistrer(b, ligne, trace);
    }
    if (ferror(f) || !b || !b->np)
        ok = false;
    if (fclose(f) || !ok) {
        fprintf(stderr, "Règles invalides, ligne %u.\n", rang);
        free(b);
        return NULL;
    }
    return b;
}

void liberer_regles(Banque *b)
{
    free(b);
}

int verifier_lexique(const Banque *b, const Recit *r, const char *chemin, bool trace)
{
    return verifier_mots(r, chemin, trace, b->contraintes, b->nc);
}

int interpreter(const Banque *b, const Ligne *ligne, unsigned l, Evenement *e, bool trace)
{
    if (!b || !ligne || !e || l >= LANGUES)
        return 2;
    /* Calculer au plus une fois chacune des trois formes paramétrées. */
    Ligne formes[4];
    Evenement captures[4] = {0};
    bool valides[4] = {true}, en_lettres[4] = {false};
    formes[0] = *ligne;
    for (unsigned j = 1; j <= (VALEUR | OBJET); ++j)
        valides[j] = abstraire(b, ligne, l, j, &formes[j], &captures[j], &en_lettres[j]);

    const Patron *choix = NULL;
    for (unsigned i = 0; i < b->np; ++i) {
        const Patron *p = &b->patrons[i];
        unsigned j = p->parametres;
        if (!valides[j] || strcmp(p->exemples[l].texte, formes[j].texte))
            continue;
        /* Les valeurs nouvelles se saisissent en chiffres. Un nombre en
           lettres peut exiger un autre accord dans le même contexte. */
        if (en_lettres[j] && captures[j].valeur != p->evenement.valeur &&
            captures[j].valeur != p->autre_valeur)
            continue;
        if (choix) {
            fprintf(stderr, "Règles concurrentes, %s et %s.\n", choix->nom, p->nom);
            return 3;
        }
        choix = p;
    }
    if (!choix)
        return 2;
    *e = choix->evenement;
    unsigned j = choix->parametres;
    if (j & VALEUR) e->valeur = captures[j].valeur;
    if (j & OBJET) strcpy(e->objet, captures[j].objet);
    if (trace)
        fprintf(stderr, "  %s  %s  %s  %u\n", choix->nom, actions[e->action], e->objet, e->valeur);
    return 0;
}

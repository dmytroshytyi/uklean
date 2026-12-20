/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "dag.h"
#include "preuve.h"
#include "semantique.h"
#include <string.h>

typedef struct {
    FILE *entree, *sortie;
    const char *regles, *vesum;
    bool dernier, trace;
    Banque *banque;
    Recit recit;
    Traductions lectures;
    Modele modele;
} Scenario;

static int charger(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    s->banque = charger_regles(s->regles, s->trace);
    return s->banque ? 0 : 5;
}

static int lire_blocs(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    int code = lire_recit(s->entree, &s->recit);
    s->lectures.n = s->recit.n;
    return code;
}

static int lexique(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    return verifier_lexique(s->banque, &s->recit, s->vesum, s->trace);
}

static const char *const langues[] = {"ukrainien", "français", "anglais"};

static int traduire_bloc(void *ptr, size_t voie)
{
    Scenario *s = ptr;
    for (unsigned i = 0; i < s->recit.n; ++i) {
        int code = interpreter(s->banque, &s->recit.phrases[voie][i],
                               voie, &s->lectures.faits[voie][i], s->trace);
        if (code) {
            fprintf(stderr, "Lecture impossible en %s, phrase %u.\n", langues[voie], i + 1);
            return code;
        }
    }
    return 0;
}

static int comparer(void *ptr, size_t voie)
{
    Scenario *s = ptr;
    for (unsigned i = 0; i < s->recit.n; ++i) {
        const Evenement *a = &s->lectures.faits[UK][i], *b = &s->lectures.faits[voie][i];
        if (a->action != b->action || a->valeur != b->valeur || strcmp(a->objet, b->objet)) {
            fprintf(stderr, "Désaccord avec l'ukrainien en %s, phrase %u.\n", langues[voie], i + 1);
            return 3;
        }
    }
    return 0;
}

/* Deux termes fixent le pas. Le troisième le contrôle avant toute extension.
   Une suite finie sans indication de longueur reste une simple liste. */
static bool calculer(Modele *m)
{
    uint64_t somme = 0;
    if (m->etapes) {
        if (m->n < 3 || m->etapes < m->n || m->termes[1] < m->termes[0])
            return false;
        uint64_t a = m->termes[0], d = m->termes[1] - a, n = m->etapes;
        for (unsigned i = 2; i < m->n; ++i)
            if (m->termes[i] != a + i * d)
                return false;
        somme = n * (2 * a + (n - 1) * d) / 2;
    } else {
        for (unsigned i = 0; i < m->n; ++i)
            somme += m->termes[i];
    }
    if (!somme || somme > 9999)
        return false;
    m->total = (unsigned)somme;
    return true;
}

static int refuser(const char *raison)
{
    fprintf(stderr, "%s\n", raison);
    return 3;
}

static int resoudre(Modele *m, bool dernier)
{
    if (m->ambigu) {
        if (m->observe) {
            bool tout = m->resultat == m->total;
            bool un = m->resultat == 1;
            if (un == tout)
                return refuser(un ? "Deux portées expliquent le résultat."
                                  : "Aucune portée n'explique le résultat.");
            m->portee = un ? UN : TOUT;
        } else if (dernier) {
            m->portee = UN;
            fputs("Convention explicite de reprise de la dernière cible.\n", stderr);
        } else {
            return refuser("Reprise ambiguë. Préciser la portée ou le résultat.");
        }
    }
    if (!m->observe)
        m->resultat = m->portee == UN ? 1 : m->total;
    return 0;
}

static int construire(void *ptr, size_t voie)
{
    Scenario *s = ptr;
    Modele *m = &s->modele;
    const Evenement *e = s->lectures.faits[voie];
    unsigned n = s->recit.n;
    if (e[0].action != DEBUT || !e[0].valeur)
        return refuser("Premier lot positif attendu.");
    for (unsigned i = 1; i < n; ++i)
        if (strcmp(e[i].objet, "-") && strcmp(e[i].objet, e[0].objet))
            return refuser("Changement d'objet au cours du récit.");

    unsigned i = 0;
    do {
        if (m->n == TERMES)
            return refuser("Trop de lots.");
        m->termes[m->n++] = e[i++].valeur;
    } while (i < n && e[i].action == AJOUT);
    if (i < n && (e[i].action == ETAPES || e[i].action == CARRE)) {
        m->carre = e[i].action == CARRE;
        m->etapes = e[i++].valeur;
        if (!m->etapes)
            return refuser("Nombre d'étapes nul.");
    }
    if (!calculer(m))
        return refuser("Progression invalide ou total hors limites.");
    /* Un total annoncé devient une obligation de preuve dans Lean. */
    if (i < n && e[i].action == TOTAL) {
        m->annonce = true;
        m->total = e[i++].valeur;
        if (!m->total)
            return refuser("Le total doit être positif.");
    }
    if (i < n && e[i].action == CIBLE) {
        m->cible = true;
        ++i;
    }
    m->demande = ABSENTE;
    if (i < n) {
        m->demande = e[i++].action;
        switch (m->demande) {
        case REPRISE: m->ambigu = m->cible; break;
        case ENSEMBLE: m->portee = TOUT; break;
        case UNIQUE:
            if (!m->cible)
                return refuser("Cible absente.");
            m->portee = UN;
            break;
        default: return refuser("Décompte attendu.");
        }
        if (i < n && e[i].action == RESULTAT) {
            m->observe = true;
            m->resultat = e[i++].valeur;
        }
    } else if (m->cible) {
        return refuser("Cible sans décompte.");
    }
    if (i != n)
        return refuser("Événement inattendu après le décompte.");
    int code = resoudre(m, s->dernier);
    if (!code && s->trace)
        fprintf(stderr, "  Objet %s, portée %s, résultat %u.\n", e[0].objet,
                m->portee == UN ? "cible" : "ensemble", m->resultat);
    return code;
}

static int generer(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    return deduire(s->sortie, &s->modele, &s->lectures);
}

static int controler(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    return verifier(s->sortie);
}

static int emettre(void *ptr, size_t voie)
{
    (void)voie;
    Scenario *s = ptr;
    return publier(s->sortie);
}

enum { REGLES, TEXTE, MOTS_UK, UKR, FRA, ANG, ACCORD_FR, ACCORD_EN, SENS, ECRIRE, LEAN, SORTIR };

static const Noeud graphe[] = {
    [REGLES]    = {"Construction des règles", 0, charger, 0},
    [TEXTE]     = {"Lecture du récit", 0, lire_blocs, 0},
    [MOTS_UK]   = {"Morphologie VESUM", BIT(TEXTE)|BIT(REGLES), lexique, UK},
    [UKR]       = {"Référence ukrainienne", BIT(MOTS_UK), traduire_bloc, UK},
    [FRA]       = {"Contrôle français", BIT(TEXTE)|BIT(REGLES), traduire_bloc, FR},
    [ANG]       = {"Contrôle anglais", BIT(TEXTE)|BIT(REGLES), traduire_bloc, EN},
    [ACCORD_FR] = {"Accord français", BIT(UKR)|BIT(FRA), comparer, FR},
    [ACCORD_EN] = {"Accord anglais", BIT(UKR)|BIT(ANG), comparer, EN},
    [SENS]      = {"Interprétation du récit", BIT(UKR), construire, UK},
    [ECRIRE]    = {"Production Lean", BIT(ACCORD_FR)|BIT(ACCORD_EN)|BIT(SENS), generer, 0},
    [LEAN]      = {"Vérification Lean", BIT(ECRIRE), controler, 0},
    [SORTIR]    = {"Publication", BIT(LEAN), emettre, 0}
};

int semantique(FILE *entree, FILE *sortie, const char *regles, const char *vesum,
               bool dernier, bool trace)
{
    Scenario s = {.entree = entree, .sortie = sortie, .regles = regles, .vesum = vesum,
                  .dernier = dernier, .trace = trace};
    int code = executer(graphe, sizeof graphe / sizeof *graphe, &s, trace);
    liberer_regles(s.banque);
    return code;
}

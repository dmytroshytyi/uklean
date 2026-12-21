/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "calcul.h"
#include "dag.h"
#include "geometrie.h"
#include "inventaire.h"
#include "probleme.h"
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
    Geometrie figures[LANGUES];
    Probleme problemes[LANGUES];
    Inventaire inventaires[LANGUES];
    Expression expressions[LANGUES];
    int resultat;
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
    int code = lire_recit(s->entree, &s->recit, s->banque);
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
    if (s->recit.geometrie) {
        const Ligne *bloc = s->recit.phrases[voie];
        return voie == UK ? lire_figure(bloc, s->recit.n, &s->figures[UK]) :
            lire_controle_figure(bloc, s->recit.n, voie, &s->figures[voie]);
    }
    if (s->recit.calcul || s->recit.probleme) {
        const Ligne *lignes = s->recit.phrases[voie];
        const char *texte = lignes[0].texte;
        if (s->recit.probleme) {
            Probleme *p = &s->problemes[voie];
            int code = s->recit.inventaire
                ? inventaire_lire(lignes, s->recit.n, voie, &s->inventaires[voie], p)
                : lire_probleme(lignes, s->recit.n, voie, p);
            if (code)
                return code;
            texte = p->expression;
        }
        int code = analyser_calcul(texte, voie, &s->expressions[voie]);
        if (code)
            fprintf(stderr, "Calcul incomplet ou non reconnu en %s.\n", langues[voie]);
        return code;
    }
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

/* La suggestion n'est jamais une validation. La compilation relit les trois textes. */
int suggerer(FILE *entree, FILE *sortie, bool original)
{
    Scenario scenario = {.entree = entree, .sortie = sortie};
    Scenario *s = &scenario;
    int code = lire_original(s->entree, &s->recit);
    if (code)
        return code;
    if (!s->recit.calcul && !s->recit.probleme && !s->recit.geometrie) {
        fputs("Phrase non reconnue dans le vocabulaire de l'atelier.\n", stderr);
        return 2;
    }
    code = traduire_bloc(s, UK);
    if (code)
        return code;
    if (original)
        for (unsigned i = 0; i < s->recit.n; ++i)
            fprintf(sortie, "%s\n", s->recit.phrases[UK][i].texte);
    if (s->recit.geometrie)
        return proposer_figure(sortie, &s->figures[UK], s->recit.n);
    if (s->recit.inventaire)
        return inventaire_proposer(sortie, &s->inventaires[UK]);
    if (s->recit.probleme)
        return proposer_probleme(s->sortie, &s->problemes[UK]);
    return proposer_calcul(s->sortie, &s->expressions[UK]);
}

static int comparer(void *ptr, size_t voie)
{
    Scenario *s = ptr;
    if (s->recit.geometrie) {
        const Geometrie *a = &s->figures[UK], *b = &s->figures[voie];
        if (a->forme == b->forme && a->ordre == b->ordre &&
            a->mesure == b->mesure && a->nombre == b->nombre)
            return 0;
        fprintf(stderr, "Désaccord avec l'ukrainien en %s. Vérifier la figure et la mesure.\n",
                langues[voie]);
        return 3;
    }
    if (s->recit.calcul || s->recit.probleme) {
        const Probleme *a = &s->problemes[UK], *b = &s->problemes[voie];
        if ((!s->recit.inventaire || inventaire_accord(&s->inventaires[UK], &s->inventaires[voie])) &&
            meme_calcul(&s->expressions[UK], &s->expressions[voie]) &&
            (!s->recit.probleme || (a->present == b->present && !strcmp(a->objet, b->objet) &&
                                    !memcmp(a->actions, b->actions, sizeof a->actions))))
            return 0;
        fprintf(stderr, "Désaccord avec l'ukrainien en %s. Vérifier les objets et les opérations.\n",
                langues[voie]);
        return 3;
    }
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
    if (s->recit.calcul || s->recit.probleme)
        return evaluer_calcul(&s->expressions[UK], &s->resultat);
    if (s->recit.geometrie) return 0;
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
    if (s->recit.geometrie) {
        int code = prouver_figure(s->sortie, s->figures);
        if (code == 3) fputs("Géométrie. Mesure non déterminée pour cette figure.\n", stderr);
        return code;
    }
    if (s->recit.calcul || s->recit.probleme)
        return produire_calcul(s->sortie, s->expressions, s->resultat,
                               s->recit.probleme ? &s->problemes[UK] : NULL);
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
    [TEXTE]     = {"Lecture du récit", BIT(REGLES), lire_blocs, 0},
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

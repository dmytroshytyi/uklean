/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "geometrie.h"
#include <ctype.h>
#include <string.h>

/* Les deux contrôles portent sur le modèle de la figure. Le nom d'un
   appartement ou d'une pièce ne change pas la géométrie de son contour. */
static const struct {
    Forme forme;
    unsigned ordre;
    const char *fr, *en;
} noms[] = {
    {TRIANGLE, 3, "triangle", "triangle"},
    {CARRE_GEO, 4, "carré", "square"},
    {RECTANGLE, 4, "rectangle", "rectangle"},
    {LOSANGE, 4, "losange", "rhombus"},
    {TRAPEZE, 4, "trapèze", "trapezoid"},
    {PARALLELOGRAMME, 4, "parallélogramme", "parallelogram"},
    {CERCLE, 0, "cercle", "circle"},
    {OVALE, 0, "ovale", "oval"},
    {CUBE, 0, "cube", "cube"},
    {PAVE, 0, "pavé droit", "cuboid"},
    {TETRAEDRE, 0, "tétraèdre", "tetrahedron"},
    {POLYGONE, 4, "quadrilatère", "quadrilateral"},
    {POLYGONE, 5, "pentagone", "pentagon"},
    {POLYGONE, 6, "hexagone", "hexagon"},
    {POLYGONE, 7, "heptagone", "heptagon"},
    {POLYGONE, 8, "octogone", "octagon"},
    {POLYGONE, 9, "ennéagone", "nonagon"},
    {POLYGONE, 10, "décagone", "decagon"},
    {POLYGONE, 11, "hendécagone", "hendecagon"},
    {POLYGONE, 12, "dodécagone", "dodecagon"},
    {RECTANGLE, 4, "appartement rectangulaire", "rectangular apartment"},
    {RECTANGLE, 4, "pièce rectangulaire", "rectangular room"},
    {RECTANGLE, 4, "salle rectangulaire", "rectangular flat"},
    {RECTANGLE, 4, "table rectangulaire", "rectangular table"},
    {CARRE_GEO, 4, "pièce carrée", "square room"},
    {PAVE, 0, "parallélépipède rectangle", "rectangular prism"},
    {TRIANGLE, 3, "triangle rectangle", "right triangle"}
};

static const struct {
    Mesure mesure;
    const char *fr, *en;
} demandes[] = {
    {ANGLES_DROITS, "combien d'angles droits", "how many right angles"},
    {ANGLES, "combien de coins", "how many corners"},
    {ANGLES, "combien d'angles", "how many angles"},
    {SOMMETS, "combien de sommets", "how many vertices"},
    {COTES, "combien de côtés", "how many sides"},
    {DIAGONALES, "combien de diagonales", "how many diagonals"},
    {FACES, "combien de faces", "how many faces"},
    {ARETES, "combien d'arêtes", "how many edges"},
    {SOMME_ANGLES, "quelle est la somme des angles intérieurs en degrés",
                   "what is the sum of the interior angles in degrees"}
};

static void nom(char mot[96], size_t i, bool fr, bool pluriel)
{
    const char *s = fr ? noms[i].fr : noms[i].en;
    if (pluriel && fr && strchr(s, ' ')) {
        const char *espace = strchr(s, ' ');
        snprintf(mot, 96, "%.*ss%ss", (int)(espace - s), s, espace);
    } else {
        const char *fin = !pluriel ? "" : !strcmp(s, "rhombus") ? "es" : "s";
        snprintf(mot, 96, "%s%s", s, fin);
    }
}

int proposer_figure(FILE *sortie, const Geometrie *g, unsigned n)
{
    if (!sortie || !g || (n != 1 && n != 2) || !g->nombre || g->nombre > 9999)
        return 2;
    size_t i = 0, j = 0;
    while (i < sizeof noms / sizeof *noms &&
           (noms[i].forme != g->forme || noms[i].ordre != g->ordre)) ++i;
    while (j < sizeof demandes / sizeof *demandes && demandes[j].mesure != g->mesure) ++j;
    if (j == sizeof demandes / sizeof *demandes) return 2;

    for (unsigned l = FR; l <= EN; ++l) {
        bool fr = l == FR, pluriel = g->nombre > 1;
        char mot[96], groupe[112];
        if (i < sizeof noms / sizeof *noms)
            nom(mot, i, fr, pluriel);
        else if (g->forme == POLYGONE && g->ordre >= 3 && g->ordre <= 9999)
            snprintf(mot, sizeof mot, fr ? "polygone%s à %u côtés" : "polygon%s with %u sides",
                     pluriel ? "s" : "", g->ordre);
        else return 2;
        if (pluriel) snprintf(groupe, sizeof groupe, "%u %s", g->nombre, mot);
        else snprintf(groupe, sizeof groupe, "%s %s",
                      fr ? "un" : strchr("aeiou", *mot) ? "an" : "a", mot);

        if (n == 2) fprintf(sortie, "%s %s.\n", fr ? "On considère" : "Consider", groupe);
        const char *question = fr ? demandes[j].fr : demandes[j].en;
        fprintf(sortie, "%c%s ", toupper((unsigned char)*question), question + 1);
        if (n == 1) fprintf(sortie, "%s %s", fr ? "dans" : "in", groupe);
        else fputs(fr ? "au total" : "in total", sortie);
        fputs(fr ? " ?\n" : "?\n", sortie);
    }
    return ferror(sortie) ? 5 : 0;
}

static bool prendre(const char **texte, const char *mots)
{
    size_t n = strlen(mots);
    if (strncmp(*texte, mots, n) || ((*texte)[n] && (*texte)[n] != ' '))
        return false;
    *texte += n;
    if (**texte) ++*texte;
    return true;
}

static unsigned entier(const char **texte)
{
    const char *s = *texte;
    unsigned valeur = 0;
    if (*s == '0') return 0;
    while (*s >= '0' && *s <= '9') {
        valeur = 10 * valeur + (unsigned)(*s++ - '0');
        if (valeur > 9999) return 0;
    }
    if (!valeur || *s != ' ') return 0;
    *texte = s + 1;
    return valeur;
}

static bool groupe_nominal(const char **s, bool fr, Geometrie *g)
{
    g->nombre = entier(s);
    if (!g->nombre) {
        bool article = fr ? prendre(s, "un") || prendre(s, "une") || prendre(s, "le") || prendre(s, "la")
                          : prendre(s, "a") || prendre(s, "an") || prendre(s, "the");
        if (!article) return false;
        g->nombre = 1;
    }
    bool pluriel = g->nombre > 1;
    if (prendre(s, fr ? (pluriel ? "polygones à" : "polygone à")
                      : (pluriel ? "polygons with" : "polygon with"))) {
        g->forme = POLYGONE;
        g->ordre = entier(s);
        return g->ordre >= 3 && prendre(s, fr ? "côtés" : "sides");
    }
    /* Les groupes longs, comme « triangle rectangle », précèdent leur préfixe. */
    for (size_t i = sizeof noms / sizeof *noms; i-- > 0;) {
        char mot[96];
        nom(mot, i, fr, pluriel);
        if (prendre(s, mot)) {
            g->forme = noms[i].forme;
            g->ordre = noms[i].ordre;
            return true;
        }
    }
    return false;
}

int lire_controle_figure(const Ligne *lignes, unsigned n, unsigned langue, Geometrie *g)
{
    if (!lignes || !g || (n != 1 && n != 2) || (langue != FR && langue != EN))
        return 2;
    bool fr = langue == FR;
    const char *s = lignes[n - 1].texte;
    size_t i = 0;
    while (i < sizeof demandes / sizeof *demandes &&
           !prendre(&s, fr ? demandes[i].fr : demandes[i].en)) ++i;
    if (i == sizeof demandes / sizeof *demandes) return 2;
    g->mesure = demandes[i].mesure;
    bool avoir = false;
    if (n == 2) {
        if (strcmp(s, fr ? "au total" : "in total")) return 2;
        s = lignes[0].texte;
        if (!prendre(&s, fr ? "on considère" : "consider")) return 2;
    } else if (fr) {
        if (!prendre(&s, "dans") && !prendre(&s, "y a - t - il dans") &&
            !prendre(&s, "possède") && !prendre(&s, "a") && !prendre(&s, "ont"))
            return 2;
    } else {
        avoir = prendre(&s, "does") || prendre(&s, "do");
        if (!avoir && !prendre(&s, "in") && !prendre(&s, "are there in") &&
            !prendre(&s, "are in") && !prendre(&s, "of"))
            return 2;
    }
    if (!groupe_nominal(&s, fr, g)) return 2;
    return !strcmp(s, avoir ? "have" : "") ? 0 : 2;
}

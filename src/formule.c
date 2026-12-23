/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include "ferme.h"
#include "formule.h"
#include "prose.h"
#include "libre.h"
#include "ir_rat.h"
#include "registre_texte.h"
#include "registre_pareto.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Après réduction, les deux composantes tiennent sur 31 bits.
   La somme de deux produits tient alors sur 63 bits, signe exclu. */
typedef Rat Fraction;

static Fraction reduire(int64_t n, int64_t d)
{
    Rat r=rat(n,d);
    if (r.n < -INT32_MAX || r.n > INT32_MAX || r.d > INT32_MAX) return (Rat){0};
    return r;
}

static int64_t racine(int64_t n)
{
    int64_t a = 0, b = 46341;
    while (a < b) {
        int64_t m = (a + b) / 2;
        if (m*m < n) a = m + 1;
        else b = m;
    }
    return a*a == n ? a : -1;
}

static Fraction calcul(char op, Fraction x, Fraction y)
{
    int64_t a = x.n*y.d, b = y.n*x.d, d = x.d*y.d;
    switch (op) {
    case 'x': return x;
    case 'g': case 'l': case 'v': case 'd': {
        if (x.d != 1 || y.d != 1 || x.n < 0 || y.n <= 0) break;
        if (op == 'v') return (Fraction){x.n % y.n, 1};
        if (op == 'd') return (Fraction){x.n % y.n == 0, 1};
        int64_t u = x.n, v = y.n;
        while (v) {
            int64_t reste = u % v;
            u = v;
            v = reste;
        }
        return reduire(op == 'g' ? u : x.n / u * y.n, 1);
    }
    case '+': return reduire(a+b, d);
    case '-': return reduire(a-b, d);
    case '*': return reduire(x.n*y.n, d);
    case '/': return reduire(a, b);
    case 'm': return a < b ? x : y;
    case 'M': return a > b ? x : y;
    case 'a': return (Fraction){llabs(x.n), x.d};
    case 'f': return (Fraction){x.n/x.d - (x.n%x.d < 0), 1};
    case 'c': return (Fraction){x.n/x.d + (x.n%x.d > 0), 1};
    case 'r': return (Fraction){(x.n < 0 ? -1 : 1) * ((2*llabs(x.n)+x.d)/(2*x.d)), 1};
    case 's': {
        int64_t n = racine(x.n), den = racine(x.d);
        if (n >= 0 && den > 0) return (Fraction){n, den};
        break;
    }
    case 't': {
        /* Premier franchissement strict du rapport x par les puissances de y. */
        if (x.n <= 0 || y.n <= 0 || y.n == y.d) break;
        Fraction v = {1, 1};
        for (int i = 0; i <= 64 && v.d; ++i) {
            int64_t ecart = v.n*x.d - x.n*v.d;
            if (y.n > y.d ? ecart > 0 : ecart < 0) return (Fraction){i, 1};
            v = reduire(v.n*y.n, v.d*y.d);
        }
        break;
    }
    }
    return (Fraction){0};
}

enum { NOEUDS = 192, PARAMETRES = 26, LIMITE = 512 };
typedef struct {
    char op;
    unsigned g, d;
    Fraction valeur;
    char nom[20];
} TermeCalcul;
typedef struct {
    const char *suite;
    Fraction param[PARAMETRES];
    unsigned nb, n, solution, occurrences;
    TermeCalcul t[NOEUDS];
} Graphe;

/* Le numéro zéro indique une erreur. Deux sous-expressions identiques
   désignent une seule étape, calculée avant ses utilisateurs. */
static unsigned ajouter(Graphe *g, char op, unsigned a, unsigned b)
{
    for (unsigned i = 1; i <= g->n; ++i) {
        TermeCalcul *t = &g->t[i];
        if (t->op == op && t->g == a && t->d == b) return i;
    }
    if (g->n + 1 >= NOEUDS) return 0;
    TermeCalcul *t = &g->t[++g->n];
    t->op = op;
    t->g = a;
    t->d = b;
    if (op == '#') {
        t->valeur = (Fraction){a, 1};
        snprintf(t->nom, sizeof t->nom, "%u", a);
    } else if (op == '$') {
        if (a >= g->nb) return 0;
        t->valeur = g->param[a];
        t->nom[0] = (char)('a' + a);
    } else {
        if (!a || (!b && strchr("+-*/mMtglvd", op))) return 0;
        t->valeur = calcul(op, g->t[a].valeur, g->t[b].valeur);
        if (op == 'x') strcpy(t->nom, "x");
        else snprintf(t->nom, sizeof t->nom, "etape%u", g->n);
    }
    return t->valeur.d ? g->n : 0;
}

static bool chiffre(char c) { return c >= '0' && c <= '9'; }
static bool entier(const char **p, int64_t *n)
{
    while (chiffre(**p)) {
        *n = *n * 10 + (**p - '0');
        ++*p;
        if (*n > INT32_MAX) return false;
    }
    return true;
}

/* Convention du corpus. Dans les énoncés, 12,000 désigne douze mille.
   Une fraction comme 3/4 fournit deux paramètres indépendants. */
static bool parametres(Graphe *g, const char *p, bool decimal)
{
    while (*p) {
        if (!chiffre(*p)) { ++p; continue; }
        int64_t n = 0, d = 1;
        if (g->nb >= PARAMETRES || !entier(&p, &n)) return false;
        if ((*p == '.' || *p == ',') && chiffre(p[1])) {
            char signe = *p++;
            const char *debut = p;
            if (!entier(&p, &n) || p - debut > 9) return false;
            if (decimal || signe != ',' || p - debut != 3)
                for (const char *q = debut; q < p; ++q) d *= 10;
        }
        g->param[g->nb++] = reduire(n, d);
    }
    return true;
}

static char voir(Graphe *g)
{
    g->suite += strspn(g->suite, " \t");
    return *g->suite;
}

static bool prendre(Graphe *g, char c)
{
    if (voir(g) != c) return false;
    ++g->suite;
    return true;
}

static unsigned expression(Graphe *g, unsigned profondeur);

static unsigned terme(Graphe *g, unsigned profondeur)
{
    if (profondeur >= 32) return 0;
    char c = voir(g);
    if (prendre(g, '(')) {
        unsigned a = expression(g, profondeur+1);
        return prendre(g, ')') ? a : 0;
    }
    if (prendre(g, '-')) {
        unsigned zero = ajouter(g, '#', 0, 0);
        unsigned a = terme(g, profondeur+1);
        return ajouter(g, '-', zero, a);
    }
    if (chiffre(c)) {
        int64_t n = 0;
        return entier(&g->suite, &n) ? ajouter(g, '#', (unsigned)n, 0) : 0;
    }
    const char *mot = g->suite;
    while (*g->suite >= 'a' && *g->suite <= 'z') ++g->suite;
    size_t n = (size_t)(g->suite - mot);
    if (n == 1 && c == 'x' && g->solution) {
        ++g->occurrences;
        return ajouter(g, 'x', g->solution, 0);
    }
    if (n == 1) return ajouter(g, '$', (unsigned)(c-'a'), 0);
    static const struct { const char *nom; char op; } fonctions[] = {
        {"min",'m'}, {"max",'M'}, {"abs",'a'}, {"floor",'f'},
        {"ceil",'c'}, {"round",'r'}, {"sqrt",'s'}, {"duree",'t'},
        {"pgcd",'g'}, {"ppcm",'l'}, {"reste",'v'}, {"divise",'d'}
    };
    for (unsigned i = 0; i < sizeof fonctions / sizeof *fonctions; ++i) {
        if (n != strlen(fonctions[i].nom) || memcmp(mot, fonctions[i].nom, n)) continue;
        char op = fonctions[i].op;
        if (!prendre(g, '(')) return 0;
        unsigned a = expression(g, profondeur+1), b = 0;
        if (strchr("mMtglvd", op)) {
            if (!prendre(g, ',')) return 0;
            b = expression(g, profondeur+1);
        }
        return prendre(g, ')') ? ajouter(g, op, a, b) : 0;
    }
    return 0;
}

static unsigned produit(Graphe *g, unsigned profondeur)
{
    unsigned a = terme(g, profondeur);
    while (a && (voir(g) == '*' || voir(g) == '/')) {
        char op = *g->suite++;
        unsigned b = terme(g, profondeur);
        a = ajouter(g, op, a, b);
    }
    return a;
}

static unsigned expression(Graphe *g, unsigned profondeur)
{
    unsigned a = produit(g, profondeur);
    while (a && (voir(g) == '+' || voir(g) == '-')) {
        char op = *g->suite++;
        unsigned b = produit(g, profondeur);
        a = ajouter(g, op, a, b);
    }
    return a;
}

static void ecrire_nombre(FILE *f, Fraction x)
{
    fprintf(f, "%lld", (long long)x.n);
    if (x.d != 1) fprintf(f, " / %lld", (long long)x.d);
}

/* Lean reçoit exclusivement des nombres et des symboles du compilateur.
   Chaque diviseur et chaque racine exigent une preuve indépendante. */
static void ecrire(FILE *f, const Graphe *g, unsigned i)
{
    const TermeCalcul *t = &g->t[i];
    if (t->op == '#') return;
    if (t->op == '$') {
        fprintf(f, "def %s : Rat := ", t->nom);
        ecrire_nombre(f, t->valeur);
        fputc('\n', f);
        return;
    }
    const char *x = g->t[t->g].nom, *y = g->t[t->d].nom;
    if (strchr("glvd", t->op))
        fprintf(f, "theorem naturels%u : 0 ≤ (%s : Rat) ∧ (%s : Rat).den = 1 ∧ "
                   "0 < (%s : Rat) ∧ (%s : Rat).den = 1 := by decide +kernel\n", i, x, x, y, y);
    if (t->op == '/')
        fprintf(f, "theorem diviseur%u : (%s : Rat) ≠ 0 := by decide +kernel\n", i, y);
    fprintf(f, "def %s : Rat := ", t->nom);
    switch (t->op) {
    case 'x': fprintf(f, "%s", x); break;
    case 'g': case 'l':
        fprintf(f, "Nat.%s (%s : Rat).num.natAbs (%s : Rat).num.natAbs",
                t->op == 'g' ? "gcd" : "lcm", x, y);
        break;
    case 'v': case 'd':
        if (t->op == 'd') fputs("if ", f);
        fprintf(f, "(%s : Rat).num.natAbs %% (%s : Rat).num.natAbs", x, y);
        if (t->op == 'd') fputs(" = 0 then 1 else 0", f);
        break;
    case 'm': case 'M': fprintf(f, "%s %s %s", t->op == 'm' ? "min" : "max", x, y); break;
    case 'a': fprintf(f, "if (%s : Rat) < 0 then -(%s : Rat) else %s", x, x, x); break;
    case 'f': case 'c': fprintf(f, "Rat.%s %s", t->op == 'f' ? "floor" : "ceil", x); break;
    case 'r':
        fprintf(f, "if (%s : Rat) < 0 then Rat.ceil (%s - 1/2) else Rat.floor (%s + 1/2)", x, x, x);
        break;
    case 's': case 't': ecrire_nombre(f, t->valeur); break;
    default: fprintf(f, "%s %c %s", x, t->op, y);
    }
    fputs("  -- ", f);
    ecrire_nombre(f, t->valeur);
    fputc('\n', f);
    if (t->op == 's')
        fprintf(f, "theorem racine%u : 0 ≤ %s ∧ %s * %s = %s := by decide +kernel\n",
                i, t->nom, t->nom, t->nom, x);
    if (t->op == 't') {
        Fraction raison = g->t[t->d].valeur;
        bool hausse = raison.n > raison.d;
        unsigned k = (unsigned)t->valeur.n;
        fprintf(f, "theorem seuil%u : 0 < (%s : Rat) ∧ (%s : Rat) %s 1 ∧ (%s : Rat) ^ %u %s %s",
                i, y, y, hausse ? ">" : "<", y, k, hausse ? ">" : "<", x);
        if (k) fprintf(f, " ∧ (%s : Rat) ^ %u %s %s", y, k-1, hausse ? "≤" : "≥", x);
        fputs(" := by decide +kernel\n", f);
    }
}

/* La dernière lettre est une donnée absente. Deux valeurs positives donnent
   des résultats distincts. Aucune des deux ne devient une valeur par défaut. */
static int variable(FILE *f, Graphe *g, unsigned cible)
{
    Fraction premier = g->t[cible].valeur;
    for (unsigned i = 1; i <= g->n; ++i) {
        TermeCalcul *t = &g->t[i];
        if (t->op == '$' && t->g + 1 == g->nb)
            t->valeur = (Fraction){2, 1};
        if (t->op == '$' || t->op == '#') continue;
        if (!strchr("+-*/", t->op)) return 3;
        t->valeur = calcul(t->op, g->t[t->g].valeur, g->t[t->d].valeur);
        if (!t->valeur.d) return 3;
    }
    Fraction second = g->t[cible].valeur;
    if (premier.n == second.n && premier.d == second.d) return 3;
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\n"
          "import Std\n\nnamespace Variable\n"
          "-- Chaque essai doit aussi avoir tous ses diviseurs non nuls.\n"
          "def modele (inconnue : Rat) : Rat × Bool :=\n", f);
    for (unsigned i = 1; i <= g->n; ++i) {
        TermeCalcul *t = &g->t[i];
        if (t->op == '#') continue;
        fprintf(f, "  let %s : Rat := ", t->nom);
        if (t->op != '$')
            fprintf(f, "%s %c %s", g->t[t->g].nom, t->op, g->t[t->d].nom);
        else if (t->g + 1 == g->nb)
            fputs("inconnue", f);
        else ecrire_nombre(f, t->valeur);
        fputc('\n', f);
    }
    fprintf(f, "  (%s, true", g->t[cible].nom);
    for (unsigned i = 1; i <= g->n; ++i)
        if (g->t[i].op == '/')
            fprintf(f, " && (%s : Rat) != 0", g->t[g->t[i].d].nom);
    fputs(")\n\ntheorem deuxPossibilites :\n"
          "    (modele 1).2 ∧ (modele 2).2 ∧ (modele 1).1 ≠ (modele 2).1 := by decide +kernel\n"
          "-- Les deux lignes sont des témoins, pas une réponse numérique unique.\n"
          "#eval IO.println (toString (modele 1).1)\n"
          "#eval IO.println (toString (modele 2).1)\nend Variable\n", f);
    return ferror(f) ? 5 : 0;
}

int compiler_formule(FILE *entree, FILE *sortie)
{
    char texte[65536];
    size_t n = fread(texte, 1, sizeof texte, entree);
    if (ferror(entree)) return 5;
    if (n == sizeof texte || memchr(texte, 0, n)) return 2;
    texte[n] = 0;
    char *ligne = strchr(texte, '\n');
    if (!ligne || ligne - texte >= LIMITE) return 2;
    *ligne++ = 0;
    if (ligne - texte > 1 && ligne[-2] == '\r') ligne[-2] = 0;
    if (!strcmp(texte, "?don")) return certifier_don(ligne,strlen(ligne),sortie);
    if (!strcmp(texte, "?ferme")) return ferme_autonome(ligne,strlen(ligne),NULL,sortie);
    if (!strcmp(texte, "?registre")) return registre_texte(ligne,strlen(ligne),NULL,sortie);
    if (!strcmp(texte, "?pareto")) return compiler_pareto(sortie,ligne,strlen(ligne));
    if (!strncmp(texte, "?examen", 7) || !strncmp(texte, "?scolaire", 9) || !strncmp(texte, "?base", 5) || !strncmp(texte, "?semaines", 9) ||
        !strncmp(texte, "?lecture", 8) || !strncmp(texte, "?condition", 10))
        return preciser_lecture(ligne,strlen(ligne),texte,sortie);
    if (!strcmp(texte, "?donnees")) return lire_donnees(ligne,strlen(ligne),NULL,sortie);
    if (!strcmp(texte, "?composition")) return composer_recit(ligne,strlen(ligne),NULL,sortie);
    if (!strcmp(texte, "?discours")) return compiler_discours(sortie, ligne, strlen(ligne));
    if (!strncmp(texte, "?scene ", 7) || !strncmp(texte, "?trajet ", 8) || !strncmp(texte, "?synthese ", 10) || !strncmp(texte, "?effectif ", 10))
        return emettre_synthese(texte, ligne, sortie);
    if (!strncmp(texte, "?ipv4 ", 6)) return emettre_ipv4(texte, ligne, sortie);
    if (!strncmp(texte, "?etats ", 7) || !strncmp(texte, "?paquet ", 8)) return emettre_protocole(texte, ligne, sortie);
    Graphe g = {.suite = texte};
    bool decimal = !strncmp(texte, "?decimal ", 9);
    if (!parametres(&g, ligne, decimal)) return 2;
    if (decimal) g.suite += 9;
    bool chaque = !strncmp(texte, "?chaque ", 8);
    if (chaque) g.suite += 8;
    bool libre = !strncmp(texte, "?libre ", 7);
    bool entier_naturel = !strncmp(texte, "?entier ", 8);
    bool nul = !strncmp(texte, "?nul ", 5);
    bool egalite = !strncmp(texte, "?egal ", 6);
    if (egalite) {
        /* La lettre x est réservée à l'inconnue dans les deux membres. */
        if (g.nb > 'x'-'a') return 2;
        g.suite += 6;
    } else if (libre) {
        if (g.nb == PARAMETRES) return 2;
        g.param[g.nb++] = (Fraction){1, 1};
        g.suite += 7;
    } else if (entier_naturel) g.suite += 8;
    else if (nul) g.suite += 5;
    unsigned cible = expression(&g, 0);
    unsigned gauche = 0, droite = 0;
    if (egalite) {
        g.solution = cible;
        if (!cible || !prendre(&g, ';')) return 3;
        gauche = expression(&g, 0);
        if (!gauche || !prendre(&g, ';')) return 3;
        droite = expression(&g, 0);
        if (!droite || g.occurrences != 1 ||
            g.t[gauche].valeur.n != g.t[droite].valeur.n ||
            g.t[gauche].valeur.d != g.t[droite].valeur.d) return 3;
    }
    if (!cible || voir(&g)) return 3;
    if (libre) return variable(sortie, &g, cible);
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\n"
          "import Std\n\nnamespace Exercice\n"
          "-- Paramètres numériques dans leur ordre d’apparition.\n", sortie);
    if (chaque)
        fputs("-- Hypothèse de lecture : chaque participant répète la même action.\n", sortie);
    for (unsigned i = 1; i <= g.n; ++i)
        if (g.t[i].op == '$') ecrire(sortie, &g, i);
    fputs("\n-- Opérations en arithmétique rationnelle exacte.\n", sortie);
    for (unsigned i = 1; i <= g.n; ++i)
        if (g.t[i].op != '$') ecrire(sortie, &g, i);
    if (egalite)
        fprintf(sortie, "\n-- Remplacer x dans les deux membres de l'équation.\n"
                "theorem substitution : (%s : Rat) = (%s : Rat) := by decide +kernel\n",
                g.t[gauche].nom, g.t[droite].nom);
    if (entier_naturel || nul) {
        Fraction v = g.t[cible].valeur;
        bool valide = nul ? v.n == 0 : (v.d == 1 && v.n >= 0);
        fprintf(sortie, "\ndef valeur : Rat := %s\ndef compatible : Bool := %s\n"
                "theorem controle : compatible = %s := by decide +kernel\n"
                "#eval compatible\nend Exercice\n", g.t[cible].nom,
                nul ? "decide (valeur = 0)" : "decide (0 ≤ valeur ∧ valeur.den = 1)",
                valide ? "true" : "false");
        return ferror(sortie) ? 5 : 0;
    }
    fprintf(sortie, "\ndef solution : Rat := %s\ntheorem resultat : solution = ", g.t[cible].nom);
    ecrire_nombre(sortie, g.t[cible].valeur);
    fputs(" := by decide +kernel\n#eval IO.println (toString solution)\nend Exercice\n", sortie);
    return ferror(sortie) ? 5 : 0;
}

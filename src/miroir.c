/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
#include "miroir.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum { SOMMETS = 128, RELATIONS = 256, OCTETS = 96, LEMMES = 16 };

typedef struct {
    int source, cible;
    char type[OCTETS + 1];
} Relation;

typedef struct {
    int n, m;
    char nom[SOMMETS][OCTETS + 1];
    Relation lien[RELATIONS];
    bool visite[SOMMETS];
    int ordre[SOMMETS], rang[SOMMETS];
    int termines, groupes;
} Graphe;

/* Alphabet fermé. Une valeur ne peut ni quitter une chaîne Lean ni
   changer le sens de lecture du code. Les entrées sont déjà découpées. */
static bool mot_valide(const char *texte)
{
    size_t n = strlen(texte);
    if (!n || n > OCTETS) return false;
    const unsigned char *p = (const unsigned char *)texte;
    while (*p) {
        unsigned c = *p++;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '\'')
            continue;
        if (c == 0xe2 && p[0] == 0x80 && p[1] == 0x99) {
            p += 2;  /* Apostrophe typographique. */
            continue;
        }
        if (*p < 0x80 || *p > 0xbf) return false;
        unsigned d = *p++;
        if ((c == 0xd0 || c == 0xd1) || (c == 0xd2 && (d == 0x90 || d == 0x91)) ||
            (c == 0xc3 && d != 0x97 && d != 0xb7) ||
            (c == 0xc5 && (d == 0x92 || d == 0x93 || d == 0xb8)) ||
            (c == 0xca && d == 0xbc))
            continue;
        return false;
    }
    return true;
}

static int sommet(Graphe *g, const char *nom)
{
    for (int i = 0; i < g->n; ++i)
        if (!strcmp(g->nom[i], nom)) return i;
    if (g->n == SOMMETS) return -1;
    strcpy(g->nom[g->n], nom);
    return g->n++;
}

static bool relier(Graphe *g, const char *source, const char *type, const char *cible)
{
    if (g->m == RELATIONS || !mot_valide(source) ||
        !mot_valide(type) || !mot_valide(cible)) return false;
    Relation *r = &g->lien[g->m];
    r->source = sommet(g, source);
    r->cible = sommet(g, cible);
    if (r->source < 0 || r->cible < 0) return false;
    strcpy(r->type, type);
    ++g->m;
    return true;
}

static bool ajouter(Graphe *g, char *ligne)
{
    char *type = strchr(ligne, '\t');
    if (!type) return false;
    *type++ = 0;
    char *cible = strchr(type, '\t');
    if (!cible) return false;
    *cible++ = 0;
    return relier(g, ligne, type, cible);
}

static bool lire(Graphe *g, FILE *entree)
{
    char ligne[3 * OCTETS + 4];
    size_t n = 0;
    bool debut = true;
    int c;
    while ((c = fgetc(entree)) != EOF) {
        if (c == '\n') {
            if (n && ligne[n - 1] == '\r') --n;
            ligne[n] = 0;
            if (!(debut && !strcmp(ligne, ENTETE_TEXTE)) && !ajouter(g, ligne))
                return false;
            debut = false;
            n = 0;
        } else {
            if (!c || n == sizeof ligne - 1) return false;
            ligne[n++] = (char)c;
        }
    }
    ligne[n] = 0;
    if (ferror(entree) || (n && !ajouter(g, ligne))) return false;
    return g->m > 0;
}

/* Premier parcours de Kosaraju. Inscrire chaque mot après ses voisins. */
static void explorer(Graphe *g, int i)
{
    g->visite[i] = true;
    for (int k = 0; k < g->m; ++k) {
        const Relation *r = &g->lien[k];
        if (r->source == i && !g->visite[r->cible]) explorer(g, r->cible);
    }
    g->ordre[g->termines++] = i;
}

/* Second parcours. Remonter les flèches entre les mots encore libres. */
static void grouper(Graphe *g, int i)
{
    g->rang[i] = g->groupes;
    for (int k = 0; k < g->m; ++k) {
        const Relation *r = &g->lien[k];
        if (r->cible == i && g->rang[r->source] < 0) grouper(g, r->source);
    }
}

static void condenser(Graphe *g)
{
    for (int i = 0; i < g->n; ++i) {
        g->rang[i] = -1;
        if (!g->visite[i]) explorer(g, i);
    }
    for (int k = g->n - 1; k >= 0; --k) {
        int i = g->ordre[k];
        if (g->rang[i] < 0) {
            grouper(g, i);
            ++g->groupes;
        }
    }
}

/* Lean refait la projection. Dans ce petit domaine, deux mots différents
   du même groupe sont nécessairement reliés dans les deux sens. */
static void certificat(const Graphe *g, int demandes, FILE *sortie)
{
    fputs("def lemmes : List String := [", sortie);
    for (int i = 0; i < demandes; ++i)
        fprintf(sortie, "%s\"%s\"", i ? ", " : "", g->nom[i]);
    fputs("]\n\n"
          "def projeter (r : String × String × String) : Option (Nat × Nat) := do\n"
          "  let a ← sommets.lookup r.1\n"
          "  let b ← sommets.lookup r.2.2\n"
          "  return (a, b)\n\n"
          "-- Vérifier les noms, les liens, les arcs et les groupes non triviaux.\n"
          "theorem certificat :\n"
          "    (sommets.map Prod.fst).Nodup ∧\n"
          "    lemmes.all (fun l => (sommets.lookup l).isSome) = true ∧\n"
          "    relations.all (fun r => (projeter r).isSome) = true ∧\n"
          "    ((relations.filterMap projeter).filter fun e => e.1 != e.2).eraseDups = arcs ∧\n"
          "    sommets.all (fun a => sommets.all fun b =>\n"
          "      a.1 == b.1 || a.2 != b.2 || relations.contains (a.1, \"inverse\", b.1)) = true := by decide\n\n", sortie);
}

static bool exporter(const Graphe *g, int demandes, FILE *sortie)
{
    fputs("namespace Miroir\n\n"
          "-- Chaque mot conserve son nom et reçoit un numéro de composante.\n"
          "def sommets : List (String × Nat) := [\n", sortie);
    for (int i = 0; i < g->n; ++i)
        fprintf(sortie, "  (\"%s\", %d)%s\n", g->nom[i], g->rang[i],
                i + 1 < g->n ? "," : "");
    fputs("]\n\ndef relations : List (String × String × String) := [\n", sortie);
    for (int k = 0; k < g->m; ++k) {
        const Relation *r = &g->lien[k];
        fprintf(sortie, "  (\"%s\", \"%s\", \"%s\")%s\n",
                g->nom[r->source], r->type, g->nom[r->cible],
                k + 1 < g->m ? "," : "");
    }
    fputs("]\n\n-- Seuls les liens entre composantes figurent dans ce graphe.\n"
          "def arcs : List (Nat × Nat) := [", sortie);
    bool vu[SOMMETS][SOMMETS] = {0};
    bool premier = true;
    for (int k = 0; k < g->m; ++k) {
        int a = g->rang[g->lien[k].source], b = g->rang[g->lien[k].cible];
        if (a > b) return false;
        if (a == b || vu[a][b]) continue;
        fprintf(sortie, "%s\n  (%d, %d)", premier ? "" : ",", a, b);
        premier = false;
        vu[a][b] = true;
    }
    fputs("\n]\n\n"
          "set_option maxRecDepth 4096 in\n"
          "theorem ordre : arcs.all (fun e => decide (e.1 < e.2)) = true := by decide\n\n"
          "-- Un chemin contient au moins un arc.\n"
          "inductive Chemin : Nat → Nat → Prop where\n"
          "  | arc {i j : Nat} : (i, j) ∈ arcs → Chemin i j\n"
          "  | suite {i j k : Nat} : Chemin i j → Chemin j k → Chemin i k\n\n"
          "theorem croissant {i j : Nat} (h : Chemin i j) : i < j := by\n"
          "  induction h with\n"
          "  | arc h => exact of_decide_eq_true (List.all_eq_true.mp ordre _ h)\n"
          "  | suite _ _ a b => exact Nat.lt_trans a b\n\n"
          "theorem acyclique (i : Nat) : ¬ Chemin i i := by\n"
          "  intro h\n"
          "  exact Nat.lt_irrefl i (croissant h)\n\n", sortie);
    if (demandes) certificat(g, demandes, sortie);
    fputs("end Miroir\n", sortie);
    return !ferror(sortie) && fflush(sortie) == 0;
}

/* Une passe ne suit qu'un arc. Les voisins découverts attendent la passe
   suivante. Chaque mot garde son identité, même au sein d'un cycle. */
static bool developper(const Graphe *g, FILE *f, int depart, unsigned profondeur)
{
    bool vus[SOMMETS] = {0};
    vus[depart] = true;
    for (unsigned i = 0; i < profondeur; ++i) {
        bool avant[SOMMETS];
        memcpy(avant, vus, sizeof vus);
        for (int k = 0; k < g->m; ++k)
            if (avant[g->lien[k].source]) vus[g->lien[k].cible] = true;
        if (!memcmp(avant, vus, sizeof vus)) break;
    }
    fputs("\nnamespace Miroir\n\n"
          "def projeter (r : String × String × String) : Option (Nat × Nat) := do\n"
          "  let a ← sommets.lookup r.1\n"
          "  let b ← sommets.lookup r.2.2\n"
          "  return (a, b)\n\n"
          "set_option maxRecDepth 8192 in\n"
          "theorem projection : (sommets.map Prod.fst).Nodup ∧\n"
          "    relations.all (fun r => (projeter r).isSome) = true ∧\n"
          "    ((relations.filterMap projeter).filter fun e => e.1 != e.2).eraseDups = arcs := by decide\n\n"
          "def repli (vus : List String) := sommets.filter fun s => vus.contains s.1\n\n"
          "def developper : Nat → List String → List (String × Nat)\n"
          "  | 0, vus => repli vus\n"
          "  | n + 1, vus =>\n"
          "    let suivants := relations.filterMap fun r =>\n"
          "      if vus.contains r.1 then some r.2.2 else none\n"
          "    let suite := (vus ++ suivants).eraseDups\n"
          "    if suite == vus then repli vus else developper n suite\n\n"
          "theorem arret (vus : List String) : developper 0 vus = repli vus := rfl\n\n", f);
    fprintf(f, "def depart := \"%s\"\ndef profondeur : Nat := %u\n"
               "def resultat : List (String × Nat) := [", g->nom[depart], profondeur);
    bool premier = true;
    for (int i = 0; i < g->n; ++i) {
        if (!vus[i]) continue;
        fprintf(f, "%s(\"%s\", %d)", premier ? "" : ", ", g->nom[i], g->rang[i]);
        premier = false;
    }
    fputs("]\n\nset_option maxRecDepth 8192 in\n"
          "theorem parcours : (sommets.lookup depart).isSome = true ∧\n"
          "    developper profondeur [depart] = resultat := by decide\n\nend Miroir\n", f);
    return !ferror(f) && fflush(f) == 0;
}

int miroir_borne(FILE *entree, FILE *sortie, const char *mot, const char *limite)
{
    unsigned profondeur = 0;
    if (mot || limite) {
        if (!mot || !limite || !*limite || strlen(limite) > 3 ||
            strspn(limite, "0123456789") != strlen(limite) ||
            (profondeur = (unsigned)strtoul(limite, NULL, 10)) > SOMMETS) {
            fputs("Mot et profondeur de 0 à 128 attendus.\n", stderr);
            return 1;
        }
    }
    if (!entree || !sortie || entree == sortie) return 1;
    Graphe *g = calloc(1, sizeof *g);
    if (!g) {
        fputs("Mémoire insuffisante pour le graphe.\n", stderr);
        return 1;
    }
    int statut = 1;
    if (!lire(g, entree)) {
        fprintf(stderr, "Graphe absent, illisible ou hors limites à la ligne %d.\n",
                g->m + 1);
    } else {
        int depart = 0;
        if (mot) {
            while (depart < g->n && strcmp(mot, g->nom[depart])) ++depart;
            if (depart == g->n) {
                fputs("Mot de départ absent du graphe.\n", stderr);
                free(g);
                return 1;
            }
        }
        condenser(g);
        fputs(ENTETE_LEAN "import Std\n\n", sortie);
        if (exporter(g, 0, sortie) &&
            (!mot || developper(g, sortie, depart, profondeur))) statut = 0;
        else fputs("Échec de la production du graphe Lean.\n", stderr);
    }
    free(g);
    return statut;
}

int miroir(FILE *entree, FILE *sortie)
{
    return miroir_borne(entree, sortie, NULL, NULL);
}

/* Ces liens décrivent les emplois de la grammaire contrôlée.
   Les deux comparatifs ont des arguments inversés et des sens distincts. */
static bool enrichir(Graphe *g)
{
    static const struct { const char *source, *type, *cible; } regles[] = {
        {"менший", "inverse", "більший"},
        {"більший", "inverse", "менший"},
        {"менший", "comparaison", "Inférieur_strict"},
        {"більший", "comparaison", "Supérieur_strict"},
        {"дорівнювати", "comparaison", "Eq"},
        {"число", "type", "Nat"},
        {"натуральний", "type", "Nat"},
        {"плюс", "opération", "Nat_add"},
        {"не", "opérateur", "Not"},
        {"і", "connecteur", "And"},
        {"якщо", "prémisse", "Implication"},
        {"то", "conclusion", "Implication"},
        {"за", "régit", "Accusatif"},
        {"від", "régit", "Génitif"}
    };
    /* Chaque sommet, y compris un voisin ajouté, est visité une seule fois. */
    for (int i = 0; i < g->n; ++i)
        for (size_t j = 0; j < sizeof regles / sizeof *regles; ++j)
            if (!strcmp(g->nom[i], regles[j].source) &&
                !relier(g, g->nom[i], regles[j].type, regles[j].cible))
                return false;
    return true;
}

int miroir_lexical(FILE *sortie, const char *const lemmes[], size_t n)
{
    if (!sortie || !lemmes || !n || n > SOMMETS) return 1;
    Graphe *g = calloc(1, sizeof *g);
    if (!g) return 1;
    int statut = 1;
    for (size_t i = 0; i < n; ++i)
        if (!lemmes[i] || !mot_valide(lemmes[i]) || sommet(g, lemmes[i]) < 0)
            goto fin;
    int demandes = g->n;
    if (demandes > LEMMES) goto fin;
    if (enrichir(g)) {
        condenser(g);
        if (exporter(g, demandes, sortie)) statut = 0;
    }
fin:
    free(g);
    return statut;
}

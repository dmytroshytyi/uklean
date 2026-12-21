/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "geometrie.h"
#include <inttypes.h>

/* Le navigateur reprend uniquement ces identifiants, jamais des fragments
   de la question. Ils sont aussi les constructeurs du modèle Lean. */
static const char *const formes[] = {
    [TRIANGLE]="triangle", [CARRE_GEO]="carre", [RECTANGLE]="rectangle",
    [LOSANGE]="losange", [TRAPEZE]="trapeze", [PARALLELOGRAMME]="parallelogramme",
    [POLYGONE]="polygone", [CERCLE]="cercle", [OVALE]="ovale",
    [CUBE]="cube", [PAVE]="pave", [TETRAEDRE]="tetraedre"
};
static const char *const mesures[] = {
    [ANGLES]="angles", [SOMMETS]="sommets", [COTES]="cotes", [DIAGONALES]="diagonales",
    [ANGLES_DROITS]="droits", [FACES]="faces", [ARETES]="aretes", [SOMME_ANGLES]="somme"
};

/* Le calcul C propose une valeur. Lean la contrôle séparément. */
static bool unitaire(const Geometrie *g, uint64_t *valeur)
{
    uint64_t n = g->ordre;
    if (!g->nombre || g->nombre > 9999 || n > 9999 ||
        (unsigned)g->forme > TETRAEDRE || (unsigned)g->mesure > SOMME_ANGLES)
        return false;
    if (g->forme <= POLYGONE) {
        if (n < 3 || (g->forme != POLYGONE && n != (g->forme == TRIANGLE ? 3u : 4u)))
            return false;
        switch (g->mesure) {
        case ANGLES_DROITS:
            if (g->forme != RECTANGLE && g->forme != CARRE_GEO) return false;
            *valeur = n;
            break;
        case ANGLES: case SOMMETS: case COTES: *valeur = n; break;
        case DIAGONALES: *valeur = n * (n - 3) / 2; break;
        case SOMME_ANGLES: *valeur = (n - 2) * 180; break;
        default: return false;
        }
        return true;
    }
    if (n) return false;
    if (g->forme == CERCLE || g->forme == OVALE) {
        *valeur = 0;
        return g->mesure == ANGLES || g->mesure == SOMMETS || g->mesure == ANGLES_DROITS;
    }
    bool tetraedre = g->forme == TETRAEDRE;
    switch (g->mesure) {
    case SOMMETS: *valeur = tetraedre ? 4 : 8; break;
    case ARETES: *valeur = tetraedre ? 6 : 12; break;
    case FACES: *valeur = tetraedre ? 4 : 6; break;
    default: return false;
    }
    return true;
}

static void modele(FILE *f)
{
    fputs("namespace Geometrie\n\n"
          "-- Un coin du rectangle choisit une extrémité sur chaque axe.\n"
          "def bouts := [false, true]\n"
          "def coins : List (Bool × Bool) :=\n"
          "  bouts.flatMap fun x => bouts.map fun y => (x, y)\n\n"
          "theorem exhaustif (x y : Bool) : (x, y) ∈ coins := by\n"
          "  cases x <;> cases y <;> decide\n"
          "theorem sansDoublon : coins.Nodup := by decide\n\n"
          "inductive Forme where\n"
          "  | triangle | carre | rectangle | losange | trapeze | parallelogramme\n"
          "  | polygone (n : Nat)\n"
          "  | cercle | ovale | cube | pave | tetraedre\n\n"
          "inductive Mesure where\n"
          "  | angles | sommets | cotes | diagonales | droits | faces | aretes | somme\n\n"
          "structure Question where\n"
          "  forme : Forme\n"
          "  mesure : Mesure\n"
          "  nombre : Nat\n\n"
          "-- Modèle d'un polygone simple. La somme des angles intérieurs est en degrés.\n"
          "def polygone (n : Nat) : Mesure → Option Nat\n"
          "  | .angles | .sommets | .cotes => some n\n"
          "  | .diagonales => some (n * (n - 3) / 2)\n"
          "  | .somme => some ((n - 2) * 180)\n"
          "  | _ => none\n\n"
          "-- Une mesure indéterminée ne donne aucune valeur.\n"
          "def unitaire : Forme → Mesure → Option Nat\n"
          "  | .carre, .droits | .rectangle, .droits => some coins.length\n"
          "  | .carre, m | .rectangle, m => polygone coins.length m\n"
          "  | .triangle, m => polygone 3 m\n"
          "  | .losange, m | .trapeze, m | .parallelogramme, m => polygone 4 m\n"
          "  | .polygone n, m => if n ≥ 3 then polygone n m else none\n"
          "  | .cercle, m | .ovale, m =>\n"
          "    match m with\n"
          "    | .angles | .sommets | .droits => some 0\n"
          "    | _ => none\n"
          "  | .cube, m | .pave, m =>\n"
          "    match m with\n"
          "    | .sommets => some (2 ^ 3)\n"
          "    | .faces => some (3 * 2)\n"
          "    | .aretes => some (3 * 2 ^ 2)\n"
          "    | _ => none\n"
          "  | .tetraedre, m =>\n"
          "    match m with\n"
          "    | .sommets | .faces => some 4\n"
          "    | .aretes => some (4 * 3 / 2)\n"
          "    | _ => none\n\n"
          "-- Les figures sont comptées séparément.\n"
          "def total (q : Question) (h : (unitaire q.forme q.mesure).isSome) : Nat :=\n"
          "  q.nombre * (unitaire q.forme q.mesure).get h\n\n", f);
}

int prouver_figure(FILE *sortie, const Geometrie lectures[LANGUES])
{
    static const char *const langues[] = {"UK", "FR", "EN"};
    const Geometrie *uk = &lectures[UK];
    uint64_t valeur;
    if (!unitaire(uk, &valeur))
        return 3;
    for (unsigned l = FR; l <= EN; ++l) {
        const Geometrie *g = &lectures[l];
        if (uk->forme != g->forme || uk->mesure != g->mesure ||
            uk->nombre != g->nombre || uk->ordre != g->ordre)
            return 3;
    }
    fprintf(sortie, "-- Author : Dmytro Shytyi , date 21:12:2026\n"
                    "-- Forme : %s\n-- Mesure : %s\n-- Nombre : %u\n-- Ordre : %u\n",
            formes[uk->forme], mesures[uk->mesure], uk->nombre, uk->ordre);
    modele(sortie);
    for (unsigned l = 0; l < LANGUES; ++l) {
        const Geometrie *g = &lectures[l];
        fprintf(sortie, "def question%s : Question := ⟨.%s", langues[l], formes[g->forme]);
        if (g->forme == POLYGONE)
            fprintf(sortie, " %u", g->ordre);
        fprintf(sortie, ", .%s, %u⟩\n", mesures[g->mesure], g->nombre);
    }
    fprintf(sortie,
            "\n-- Comparer les questions entières avant de calculer la réponse.\n"
            "theorem accord_fr : questionFR = questionUK := rfl\n"
            "theorem accord_en : questionEN = questionUK := rfl\n"
            "def ukrainien : Nat := total questionUK (by decide)\n"
            "theorem resultat : ukrainien = %" PRIu64 " := by decide\n\n"
            "#eval ukrainien\nend Geometrie\n", valeur * uk->nombre);
    return ferror(sortie) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
#include "preuve.h"

/* Aucune chaîne de l'entrée ne fait office de code Lean. */
static void atome(FILE *f, unsigned a)
{
    if (a < X)
        fprintf(f, "%u", a);
    else
        fputc((int)(a - X) + 'x', f);
}

static void terme(FILE *f, Terme t)
{
    atome(f, t.a);
    if (t.somme) {
        fputs(" + ", f);
        atome(f, t.b);
    }
}

static void fait(FILE *f, Fait a)
{
    static const char *const symbole[] = {
        [LT]=" < ", [GT]=" > ", [EQ]=" = ", [NE]=" ≠ ", [LE]=" ≤ ", [GE]=" ≥ "
    };
    fputc('(', f);
    terme(f, a.gauche);
    fputs(symbole[a.relation], f);
    terme(f, a.droite);
    fputc(')', f);
}

static void equivalence(FILE *f, const char *partie, const char *langue)
{
    fprintf(f, "theorem accord_%s_%s (x y z : Nat) :\n"
               "    %sUK x y z ↔ %s%s x y z := by\n"
               "  unfold %sUK %s%s\n  first | rfl | omega\n\n",
            partie, langue, partie, partie, langue, partie, partie, langue);
}

int produire(FILE *f, const Regle r[LANGUES], Temoin t)
{
    static const char *const nom[] = {"UK", "FR", "EN"};
    for (size_t i = 0; i < LANGUES; ++i)
        if (!bien_formee(&r[i]))
            return 3;
    fputs(ENTETE_LEAN "import Std\n\nnamespace Uklean\n\n"
          "-- Les trois langues utilisent la même signature.\n"
          "set_option linter.unusedVariables false\n\n", f);
    for (size_t i = 0; i < LANGUES; ++i) {
        fprintf(f, "def hypotheses%s (x y z : Nat) : Prop := ", nom[i]);
        if (!r[i].n)
            fputs("True", f);
        for (size_t j = 0; j < r[i].n; ++j) {
            if (j)
                fputs(" ∧ ", f);
            fait(f, r[i].si[j]);
        }
        fprintf(f, "\ndef conclusion%s (x y z : Nat) : Prop := ", nom[i]);
        fait(f, r[i].alors);
        fputs("\n\n", f);
    }
    for (size_t i = FR; i <= EN; ++i) {
        equivalence(f, "hypotheses", nom[i]);
        equivalence(f, "conclusion", nom[i]);
    }
    fprintf(f, "-- Vérifier directement les hypothèses et la conclusion pour ce triplet.\n"
               "theorem cas_concret : hypothesesUK %u %u %u ∧ conclusionUK %u %u %u := by\n"
               "  unfold hypothesesUK conclusionUK\n  decide\n\n",
            t.xyz[0], t.xyz[1], t.xyz[2], t.xyz[0], t.xyz[1], t.xyz[2]);
    fputs("theorem temoin : ∃ x y z, hypothesesUK x y z :=\n"
          "  ⟨_, _, _, cas_concret.left⟩\n\n"
          "-- Le même triplet réfute la règle dont on a nié la conclusion.\n"
          "theorem contre_exemple : ¬ (∀ x y z, hypothesesUK x y z → ¬ conclusionUK x y z) := by\n"
          "  intro inverse\n"
          "  exact inverse _ _ _ cas_concret.left cas_concret.right\n\n"
          "-- Le cas concret ne suffit pas pour prouver la règle générale.\n"
          "theorem valide (x y z : Nat) : hypothesesUK x y z → conclusionUK x y z := by\n"
          "  unfold hypothesesUK conclusionUK\n  omega\n\nend Uklean\n", f);
    return ferror(f) ? 5 : 0;
}

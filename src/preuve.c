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

void ecrire_fait(FILE *f, Fait a)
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
            ecrire_fait(f, r[i].si[j]);
        }
        fprintf(f, "\ndef conclusion%s (x y z : Nat) : Prop := ", nom[i]);
        ecrire_fait(f, r[i].alors);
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

/* Remplacer une prémisse par la négation de la conclusion recherche un
   contre-exemple à la règle privée de cette prémisse. Si la recherche
   échoue, seule une preuve universelle autorise le verdict de redondance. */
int sonder(FILE *f, const Regle *r)
{
    static const Relation contraire[] = {
        [LT]=GE, [GT]=LE, [EQ]=NE, [LE]=GT, [GE]=LT, [NE]=EQ
    };
    if (!bien_formee(r)) return 3;
    if (!r->n) return 0;
    fputs("\nnamespace Uklean\nset_option linter.unusedVariables false\n", f);
    for (size_t i = 0; i < r->n; ++i) {
        size_t n = i + 1;
        fprintf(f, "\ndef sans_%zu (x y z : Nat) : Prop := ", n);
        if (r->n == 1) fputs("True", f);
        bool premier = true;
        for (size_t j = 0; j < r->n; ++j) {
            if (j == i) continue;
            if (!premier) fputs(" ∧ ", f);
            ecrire_fait(f, r->si[j]);
            premier = false;
        }
        fprintf(f, "\n\ntheorem retrait_%zu (x y z : Nat) :\n"
                   "    hypothesesUK x y z ↔ sans_%zu x y z ∧ ", n, n);
        ecrire_fait(f, r->si[i]);
        fprintf(f, " := by\n  unfold hypothesesUK sans_%zu\n  grind\n\n", n);

        Regle recherche = *r;
        recherche.si[i] = r->alors;
        recherche.si[i].relation = contraire[r->alors.relation];
        Temoin t;
        if (chercher(&recherche, &t)) {
            unsigned x = t.xyz[0], y = t.xyz[1], z = t.xyz[2];
            fprintf(f, "theorem indispensable_%zu :\n"
                       "    sans_%zu %u %u %u ∧ ¬ hypothesesUK %u %u %u ∧ ¬ conclusionUK %u %u %u := by\n"
                       "  unfold sans_%zu hypothesesUK conclusionUK\n  decide\n",
                    n, n, x, y, z, x, y, z, x, y, z, n);
        } else {
            fprintf(f, "theorem redondante_%zu (x y z : Nat) :\n"
                       "    sans_%zu x y z → conclusionUK x y z := by\n"
                       "  unfold sans_%zu conclusionUK\n  omega\n", n, n, n);
        }
    }
    fputs("\nend Uklean\n", f);
    return ferror(f) ? 5 : 0;
}

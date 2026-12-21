/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "preuve.h"
#include <assert.h>

/* Soumettre directement les trois arbres à Lean, sans appeler accord(). */
static void controler(const Regle r[LANGUES], Temoin t, int attendu)
{
    FILE *f = tmpfile();
    assert(f && !produire(f, r, t));
    /* Vérifier aussi la présence et le type exact de la contre-preuve. */
    fputs("\nopen Uklean\n"
          "example : ¬ (∀ x y z, hypothesesUK x y z → ¬ conclusionUK x y z) :=\n"
          "  contre_exemple\n", f);
    assert(verifier(f) == attendu);
    assert(!fclose(f));
}

int main(void)
{
    Regle r[LANGUES] = {0};
    for (size_t i = 0; i < LANGUES; ++i)
        r[i].alors = (Fait){{X,1,true}, {.a=X}, GT};
    controler(r, (Temoin){{0}}, 0);

    /* Une conclusion vraie sans prémisse rend chaque hypothèse superflue. */
    for (size_t i = 0; i < LANGUES; ++i) {
        r[i].n = 1;
        r[i].si[0] = (Fait){{.a=X}, {.a=Y}, EQ};
    }
    FILE *f = tmpfile();
    assert(f && !produire(f, r, (Temoin){{0}}) && !sonder(f, r));
    fputs("\nopen Uklean\nexample (x y z : Nat) : sans_1 x y z → conclusionUK x y z :=\n"
          "  redondante_1 x y z\n", f);
    assert(!verifier(f));
    assert(!fclose(f));
    for (size_t i = 0; i < LANGUES; ++i) r[i].n = 0;

    /* Changer uniquement la conclusion française rompt son équivalence. */
    r[FR].alors.relation = LT;
    controler(r, (Temoin){{0}}, 4);

    /* La transitivité de l'ordre strict est vraie pour tous les triplets. */
    const Regle ordre = {
        .n = 2,
        .si = {{{.a=X}, {.a=Y}, LT}, {{.a=Y}, {.a=Z}, LT}},
        .alors = {{.a=X}, {.a=Z}, LT}
    };
    const Temoin t = {{0, 1, 2}};
    for (size_t i = 0; i < LANGUES; ++i)
        r[i] = ordre;
    controler(r, t, 0);

    /* Une règle vraie exige aussi un témoin qui satisfait ses hypothèses. */
    controler(r, (Temoin){{0, 0, 2}}, 4);

    /* Le témoin reste valable, mais x ≤ y en anglais diffère de x < y. */
    r[EN].si[0].relation = LE;
    controler(r, t, 4);
    r[EN] = ordre;

    /* Supprimer y < z partout conserve le témoin et les équivalences.
       La règle générale échoue pour x = 0, y = 1 et z = 0. */
    for (size_t i = 0; i < LANGUES; ++i)
        r[i].n = 1;
    controler(r, t, 4);
}

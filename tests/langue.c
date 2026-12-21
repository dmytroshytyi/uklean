/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "lexique.h"
#include <assert.h>
#include <locale.h>
#include <string.h>

static void verifier_casse(void)
{
    Phrase p[LANGUES];
    FILE *f = tmpfile();
    assert(f && fputs("РИБА.\nEXEMPLE.\nEVERY FISH.\n", f) >= 0);
    rewind(f);
    assert(!lire(f, p));
    assert(!strcmp(p[FR].texte[0], "exemple"));
    assert(!strcmp(p[EN].texte[0], "every"));
    assert(!fclose(f));

    for (const char *v = "XYZ"; *v; ++v) {
        f = tmpfile();
        assert(f && fprintf(f, "Число %c.\nNombre x.\nNumber x.\n", *v) > 0);
        rewind(f);
        assert(lire(f, p) == 2);
        assert(!fclose(f));
    }
}

int main(int argc, char **argv)
{
    assert(setlocale(LC_CTYPE, "C.UTF-8"));
    assert(argc == 6);
    verifier_casse();
    const char *formes[] = {"число", "числа", "числу", "менше", "більше", "дорівнює",
                            "якщо", "то", "і", "за", "від", "не", "плюс", "натуральне", "натуральному", "натурального"};
    Morpho *dico = vesum_load("build/dict_corp_vis.txt", formes, sizeof formes / sizeof *formes);
    assert(vesum_valide(dico));
    Relation attendues[] = {LT, EQ, GT, NE, LE};
    for (int i = 1; i < argc; ++i) {
        FILE *f = fopen(argv[i], "rb");
        Phrase p[LANGUES];
        Regle r[LANGUES];
        assert(f && !lire(f, p));
        assert(!fclose(f));
        Lexique l;
        assert(classer(&p[UK], NULL, &l, false) == 2);
        assert(!classer(&p[UK], dico, &l, false));
        assert(!analyser_uk(&p[UK], &l, &r[UK], false));
        for (size_t j = FR; j < LANGUES; ++j)
            assert(!traduire(&p[j], j, &r[j]));
        assert(r[UK].alors.relation == attendues[i-1]);
        assert(r[FR].alors.relation == attendues[i-1]);
        if (i == 1) {
            assert(r[EN].n == 2 && r[EN].alors.relation == GT);
            assert(r[UK].si[1].droite.a == Z && r[EN].si[0].droite.a == X);
        }
    }
    /* Le datif placé au début reste le complément. */
    Phrase inverse = {.texte={"натуральному","числу","y","дорівнює",
                              "натуральне","число","x","."}, .n=8};
    Lexique l;
    Regle r;
    assert(!classer(&inverse, dico, &l, false));
    assert(!analyser_uk(&inverse, &l, &r, false));
    assert(r.alors.relation == EQ && r.alors.gauche.a == X && r.alors.droite.a == Y);

    /* Simuler un syncrétisme résiduel. Les deux ordres seraient possibles. */
    l.mots[0].traits[ADJ_NOM] = l.mots[0].traits[ADJ_DAT];
    l.mots[1].traits[NOM] = l.mots[1].traits[DAT];
    l.mots[4].traits[ADJ_DAT] = l.mots[4].traits[ADJ_NOM];
    l.mots[5].traits[DAT] = l.mots[5].traits[NOM];
    assert(analyser_uk(&inverse, &l, &r, false) == 2);
    morpho_free(dico);
}

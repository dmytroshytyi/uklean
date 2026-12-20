/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "langue.h"
#include <assert.h>
#include <locale.h>

int main(int argc, char **argv)
{
    assert(setlocale(LC_CTYPE, "C.UTF-8"));
    assert(argc == 6);
    Relation attendues[] = {LT, EQ, GT, NE, LE};
    for (int i = 1; i < argc; ++i) {
        FILE *f = fopen(argv[i], "rb");
        Phrase p[LANGUES];
        Regle r[LANGUES];
        assert(f && !lire(f, p));
        assert(!fclose(f));
        for (size_t j = 0; j < LANGUES; ++j)
            assert(!analyser(&p[j], j, NULL, &r[j]));
        assert(r[UK].alors.relation == attendues[i-1]);
        assert(r[FR].alors.relation == attendues[i-1]);
        if (i == 1) {
            assert(r[EN].n == 2 && r[EN].alors.relation == GT);
            assert(r[UK].si[1].droite.a == Z && r[EN].si[0].droite.a == X);
        }
    }
}

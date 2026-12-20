/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "preuve.h"
#include <assert.h>

int main(void)
{
    Regle r[LANGUES] = {0};
    for (size_t i = 0; i < LANGUES; ++i)
        r[i].alors = (Fait){{X,1,true}, {.a=X}, GT};
    FILE *f = tmpfile();
    assert(f && !produire(f, r, (Temoin){{0}}));
    assert(!verifier(f));
    assert(!fclose(f));

    /* Une perturbation volontaire doit invalider l'équivalence. */
    r[FR].alors.relation = LT;
    f = tmpfile();
    assert(f && !produire(f, r, (Temoin){{0}}));
    assert(verifier(f) == 4);
    assert(!fclose(f));
}

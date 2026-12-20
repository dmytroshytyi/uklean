/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "logique.h"
#include <assert.h>

int main(void)
{
    Regle a = {.n=1, .si={{.gauche={.a=X}, .relation=GT, .droite={.a=9999}}},
               .alors={.gauche={X,1,true}, .relation=GT, .droite={.a=X}}};
    Regle b = a;
    Temoin t;
    assert(chercher(&a, &t) && t.xyz[0] == 10000);
    b.alors = (Fait){{.a=X}, {1,X,true}, LT};
    assert(accord(&a,&b));
    b.si[0].relation = GE;
    assert(!accord(&a,&b));
    b = a;
    b.alors.gauche.b = 2;
    assert(!accord(&a,&b));
    b = a;
    b.alors.gauche.somme = false;
    assert(!accord(&a,&b));
    a.si[1] = a.si[0];
    a.si[1].relation = LE;
    a.n = 2;
    assert(!chercher(&a,&t));
    a.n = HYP + 1;
    assert(!bien_formee(&a) && !chercher(&a, &t));
    a.n = 0;
    a.alors.gauche.a = Z + 1;
    assert(!bien_formee(&a) && !accord(&a, &a));
}

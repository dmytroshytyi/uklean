/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_rat.h"
#include "ir_unites.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void rationnels(void)
{
    assert(rat_egal(rat_lire("1,25",4),rat(5,4)));
    assert(rat_egal(rat_lire("0.125",5),rat(1,8)));
    assert(rat_egal(rat_lire("-9223372036854775808",20),rat(INT64_MIN,1)));
    assert(!rat_lire("9223372036854775808",19).d);
    assert(!rat_lire("0,2.1",5).d && !rat_lire("2,",2).d);
    assert(!rat_lire("0e1",3).d && !rat_lire("+,2",3).d);
    assert(!rat_div(rat(0,1),rat(0,1)).d);
    assert(!rat_add(rat(INT64_MAX,1),rat(1,1)).d);
    assert(!rat_sub(rat(INT64_MIN,1),rat(1,1)).d);
    assert(!rat_mul(rat(INT64_MIN,1),rat(-1,1)).d);
    assert(rat_egal(rat_add(rat(1,INT64_MAX),rat(2,INT64_MAX)),rat(3,INT64_MAX)));
    assert(rat_egal(rat_mul(rat(INT64_MAX,17),rat(17,INT64_MAX)),rat(1,1)));
    assert(!rat_mul((Rat){0},rat(1,1)).d);
}

static void unites(void)
{
    Grandeur h=ir_unite("год"), m=ir_unite("хвилин"), kg=ir_unite("кг");
    Grandeur deux={rat(2,1),{{0},0,0}}, minutes={rat(120,1),{{0},0,0}};
    Grandeur duree=ir_operation(deux,'*',h);
    assert(rat_egal(duree.valeur,ir_operation(minutes,'*',m).valeur));
    Grandeur prix=ir_unite("грн"), taux=ir_operation(prix,'/',h);
    assert(ir_lier(taux,duree,prix.dim)=='*');
    assert(ir_lier(prix,taux,h.dim)=='/');
    assert(!ir_lier(prix,kg,h.dim));
    assert(!ir_operation(prix,'+',ir_unite("€")).valeur.d);
    assert(!ir_operation(prix,'+',duree).valeur.d);
    assert(!ir_operation(prix,'/',ir_unite("$")).valeur.d);
    assert(!ir_unite("місяць").valeur.d);
    Grandeur x={rat(1,1),ir_dimension(COMPTE_IR,1,0)};
    Grandeur y={rat(1,1),ir_dimension(COMPTE_IR,2,0)};
    assert(!ir_operation(x,'+',y).valeur.d);
}

int main(void)
{
    rationnels();
    unites();
    puts("Contrôles du modèle intermédiaire réussis.");
    return 0;
}

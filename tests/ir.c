/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ir_rat.h"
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

int main(void)
{
    rationnels();
    puts("Contrôles du modèle intermédiaire réussis.");
    return 0;
}

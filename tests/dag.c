/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "dag.h"
#include <assert.h>

static int noter(void *contexte, size_t chiffre)
{
    int *s = contexte;
    *s = 10 * *s + (int)chiffre;
    return chiffre == 4 ? 7 : 0;
}

int main(void)
{
    Noeud g[] = {
        {"jonction", BIT(1) | BIT(2), noter, 3},
        {"gauche", 0, noter, 1},
        {"droite", 0, noter, 2}
    };
    int suite = 0;
    assert(executer(g, 3, &suite, 0) == 0 && suite == 123);
    suite = 0;
    g[1].besoins = BIT(0);
    assert(executer(g, 3, &suite, 0) == -1 && suite == 0);
    g[1].besoins = BIT(31);
    assert(executer(g, 3, &suite, 0) == -1 && suite == 0);
    g[1].besoins = 0;
    g[1].voie = 4;
    assert(executer(g, 3, &suite, 0) == 7 && suite == 4);
    assert(executer(g, 33, &suite, 0) == -1);
    assert(executer(NULL, 0, NULL, 0) == -1);
}

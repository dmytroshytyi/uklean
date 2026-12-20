/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "dag.h"
#include <stdio.h>

int executer(const Noeud *graphe, size_t taille, void *contexte, int trace)
{
    size_t ordre[32];
    uint32_t faits = 0;
    if (!graphe || !taille || taille > 32)
        return -1;

    for (size_t rang = 0; rang < taille; ++rang) {
        size_t i = 0;
        while (i < taille && ((faits & BIT(i)) || (graphe[i].besoins & ~faits)))
            ++i;
        if (i == taille || !graphe[i].traiter || !graphe[i].nom)
            return -1;
        ordre[rang] = i;
        faits |= BIT(i);
    }
    for (size_t rang = 0; rang < taille; ++rang) {
        const Noeud *n = &graphe[ordre[rang]];
        if (trace)
            fprintf(stderr, "%zu. %s\n", rang + 1, n->nom);
        int code = n->traiter(contexte, n->voie);
        if (code)
            return code;
    }
    return 0;
}

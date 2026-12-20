/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_DAG_H
#define UKLEAN_DAG_H

#include <stdint.h>
#include <stddef.h>

#define BIT(i) (UINT32_C(1) << (i))

typedef struct {
    const char *nom;
    uint32_t besoins; /* Un bit par prédécesseur. */
    int (*traiter)(void *contexte, size_t voie);
    size_t voie;
} Noeud;

/* Valide le graphe entier avant de lancer le premier traitement. */
int executer(const Noeud *graphe, size_t taille, void *contexte, int trace);

#endif

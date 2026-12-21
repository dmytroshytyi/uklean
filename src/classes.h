/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_CLASSES_H
#define UKLEAN_CLASSES_H

#include <stdbool.h>

enum TypeClasse { MEMBRE, ACTIVITE };
typedef struct {
    bool universel, negatif;
    enum TypeClasse type;
    char sujet[64], predicat[64], forme[64];
} Classe;

/* Une seule proposition, sans « чи » ni ponctuation finale. */
bool classe_present(const char *forme, bool pluriel, char lemme[64]);
bool lire_classe(const char mots[][64], unsigned n, Classe *c);

#endif

/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_MORPHO_H
#define UKLEAN_MORPHO_H

#include <stddef.h>

typedef struct Morpho Morpho;

/* Lit dict_corp_vis.txt une fois. Seules les formes demandées sont conservées.
 * Les chaînes sont copiées. En cas d'échec, renvoie NULL et renseigne errno. */
Morpho *morpho_load(const char *path, const char *const forms[], size_t count);

/* Compte les analyses compatibles. NULL désactive le filtre correspondant.
 * Chaque trait demandé doit être présent en entier. Exemple : "noun:n:v_dav". */
size_t morpho_count(const Morpho *m, const char *form, const char *lemma, const char *tags);

void morpho_free(Morpho *m);

#endif

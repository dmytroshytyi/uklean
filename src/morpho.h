/* Author : Dmytro Shytyi , date 20:12:2026 */
#ifndef UKLEAN_MORPHO_H
#define UKLEAN_MORPHO_H

#include <stddef.h>

typedef struct Morpho Morpho;

/* Lit dict_corp_vis.txt une fois. Seules les formes demandées sont conservées.
 * Les chaînes sont copiées. En cas d'échec, renvoie NULL et renseigne errno. */
Morpho *morpho_load(const char *path, const char *const forms[], size_t count);

/* Le compilateur exige l'export complet de la version retenue. */
Morpho *vesum_load(const char *path, const char *const forms[], size_t count);
int vesum_valide(const Morpho *m);

/* Compte les analyses compatibles. NULL désactive le filtre correspondant.
 * Chaque trait demandé doit être présent en entier. Exemple : "noun:n:v_dav". */
size_t morpho_count(const Morpho *m, const char *form, const char *lemma, const char *tags);

/* Énumère les analyses retenues par traits, à partir de l'indice zéro.
 * Avec traits à NULL, toutes les analyses sont retenues. Les deux sorties
 * distinctes désignent des chaînes valides jusqu'à morpho_free. Une absence
 * ou une erreur donne zéro et remet les sorties fournies à NULL. */
int morpho_candidat(const Morpho *m, const char *forme, const char *traits,
                    size_t index, const char **lemme, const char **etiquettes);

void morpho_free(Morpho *m);

#endif

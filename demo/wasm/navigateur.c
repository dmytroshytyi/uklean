/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "semantique.h"
#include <locale.h>
#include <string.h>

/* Utiliser le même lecteur de règles pendant la préparation et dans le navigateur. */
#ifdef __wasm__
#include <regles.inc>
static FILE *regles_en_memoire(const char *chemin, const char *mode)
{
    (void)chemin;
    return fmemopen(regles, sizeof regles, mode);
}
#define fopen regles_en_memoire
#endif
#include "patrons.c"
#undef fopen

#ifndef __wasm__
/* Vérifier chaque contrainte sur l'export complet avant inclusion des règles. */
int main(int argc, char **argv)
{
    if (argc != 3 || !setlocale(LC_CTYPE, "C.UTF-8"))
        return 5;
    Banque *b = charger_regles(argv[1], false);
    if (!b || !b->nc) {
        liberer_regles(b);
        return 5;
    }
    const char *formes[TRAITS];
    for (unsigned i = 0; i < b->nc; ++i)
        formes[i] = b->contraintes[i].forme;
    Morpho *d = vesum_load(argv[2], formes, b->nc);
    if (!d) {
        perror("Lecture de VESUM 6.8.6");
        liberer_regles(b);
        return 5;
    }
    int code = 0;
    for (unsigned i = 0; i < b->nc; ++i) {
        const Contrainte *c = &b->contraintes[i];
        if (morpho_count(d, c->forme, c->lemme, c->traits) != 1) {
            fprintf(stderr, "Analyse VESUM non unique pour %s.\n", c->forme);
            code = 2;
        }
    }
    if (!code)
        fprintf(stderr, "%u contraintes validées dans VESUM 6.8.6.\n", b->nc);
    morpho_free(d);
    liberer_regles(b);
    return code;
}
#else
#include "scenario.c"

/* Le navigateur dispose uniquement des lectures du domaine validées ci-dessus. */
static struct Morpho { const Scenario *scenario; } index_local;

Morpho *vesum_load(const char *chemin, const char *const formes[], size_t n)
{
    (void)chemin;
    (void)formes;
    (void)n;
    return index_local.scenario && index_local.scenario->banque ? &index_local : NULL;
}

void morpho_free(Morpho *d) { (void)d; }

size_t morpho_count(const Morpho *d, const char *forme, const char *lemme, const char *traits)
{
    for (unsigned i = 0; i < d->scenario->banque->nc; ++i) {
        const Contrainte *c = &d->scenario->banque->contraintes[i];
        if (!strcmp(c->forme, forme) && (!lemme || !strcmp(c->lemme, lemme)) &&
            (!traits || !strcmp(c->traits, traits)))
            return 1;
    }
    return 0;
}

/* Ces deux étapes exigent le noyau Lean local. Les refuser si elles sont appelées. */
int verifier(FILE *f) { (void)f; return 5; }
int publier(FILE *f) { (void)f; return 5; }

static char entree[524288], sortie[65536];
char *saisie(void) { return entree; }
char *source(void) { return sortie; }
size_t capacite(void) { return sizeof entree; }

int generer_source(size_t n, int dernier, int suggestions)
{
    if (!n || n > sizeof entree)
        return 2;
    if (!setlocale(LC_CTYPE, "C.UTF-8"))
        return 5;
    Scenario s = {
        .entree = fmemopen(entree, n, "r"),
        .sortie = fmemopen(sortie, sizeof sortie, "w"),
        .regles = "recits.tsv", .vesum = "local", .dernier = dernier != 0
    };
    int code = 5;
    if (s.entree && s.sortie) {
        /* S'arrêter après la génération et avant toute vérification Lean. */
        index_local.scenario = &s;
        code = suggestions ? suggerer(s.entree, s.sortie, false) : executer(graphe, LEAN, &s, 0);
        index_local.scenario = NULL;
        liberer_regles(s.banque);
        if (!code && (fflush(s.sortie) || ferror(s.sortie)))
            code = 5;
    }
    if (s.entree && fclose(s.entree))
        code = 5;
    if (s.sortie && fclose(s.sortie))
        code = 5;
    return code;
}
#endif

/* Author : Dmytro Shytyi , date 21:12:2026 */
#ifndef UKLEAN_SCENE_H
#define UKLEAN_SCENE_H

#include "prose.h"

typedef struct {
    const char *m[MOTS];
    bool coupure[MOTS];
    unsigned n, q;
} Scene;

typedef struct {
    unsigned termes[32], n, capacite, diviseur;
    bool retrait[32];
    char objet[64], support[64], unite[16];
    char libelles[32][144];
    unsigned proposition;
    unsigned parts, facteur[32];
    bool confirmation, espace_libre, variation, apports, vide_suppose;
    enum { GROUPES_CITES, OBJETS_PORTES, CONTENU_MESURE } nature;
} Bilan;

const char *mot_scene(const Scene *s, unsigned i);
bool parmi(const char *s, const char *liste);
unsigned nombre_scene(const Scene *s, unsigned i, unsigned *valeur);
bool descriptif(const char *m);
bool meme_classe(const char *lemme, const char *classe);
int contenu(const Scene *s, Bilan *b);
int distribution(const Scene *s, Bilan *b);
int verifier_portee(const char *texte, size_t taille, Ligne *f);
int scene(const char *texte, size_t taille, Ligne *f, FILE *sortie);

#endif

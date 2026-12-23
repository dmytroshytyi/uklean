/* Author : Dmytro Shytyi , date 23:12:2026 */
#ifndef UKLEAN_RELATIONS_LOTS_H
#define UKLEAN_RELATIONS_LOTS_H
#include "relations_interne.h"
#include <stdint.h>

/* Les bits globaux restent des entiers exacts dans les trois interfaces.
   Un bit local décrit la présence d'un fait dans une combinaison. */
typedef uint64_t Masque;
enum { LARGEUR = 22, EXEMPLES = 64, INSTANCES = 8192 };
typedef struct {
    unsigned indices[LARGEUR], n, taille, blocs;
    Masque *valides;
} Lot;

typedef struct {
    unsigned but, choix, n, appuis[CONDITIONS];
} Instance;

typedef struct {
    Relations univers;
    unsigned parents[OPTIONS + FAITS], selecteur[ENONCES], contraire[FAITS];
    bool constant[FAITS];
    unsigned etiquette[FAITS], origine[OPTIONS], rang[OPTIONS];
    Instance regles[INSTANCES];
    unsigned n, exclure;
    Lot lots[OPTIONS];
    Masque *valeurs[FAITS], *memoire;
} Circuit;

bool compiler_lots(Circuit *c, const Relations *r, const Options *o);
unsigned lire_etat(const Circuit *c, unsigned oui, unsigned non, unsigned local);
unsigned projeter(const Lot *l, Masque global);
Masque deplier(const Lot *l, unsigned local);
#endif

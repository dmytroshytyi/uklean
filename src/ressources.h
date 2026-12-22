/* Author : Dmytro Shytyi , date 22:12:2026 */
#ifndef UKLEAN_RESSOURCES_H
#define UKLEAN_RESSOURCES_H

/* Seuls les chemins internes sont relatifs au dossier de la distribution.
   Les fichiers indiqués par l'utilisateur restent relatifs à son dossier. */
#ifdef UKLEAN_MONOFICHIER
#include <limits.h>
#include <stdio.h>
extern char racine_uklean[PATH_MAX];

static inline const char *localiser(const char *nom, char *chemin)
{
    int n = snprintf(chemin, PATH_MAX, "%s/%s", racine_uklean, nom);
    return n > 0 && n < PATH_MAX ? chemin : "";
}
#define RESSOURCE(nom) localiser((nom), (char[PATH_MAX]){0})
#else
#define RESSOURCE(nom) (nom)
#endif
#endif

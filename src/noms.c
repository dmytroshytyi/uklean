/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "noms.h"
#include <stdlib.h>
#include <string.h>

/* Le terminal et le navigateur consultent le même index TSV trié, sans
   construire une seconde table de plusieurs centaines de milliers d'entrées. */
static char *index_noms;
static size_t taille;

#ifdef __wasm__
char *reserver_noms(size_t octets)
{
    if (!octets || octets > 32000000 || index_noms)
        return NULL;
    index_noms = calloc(octets + 1, 1);
    taille = octets;
    return index_noms;
}
#else
#include "empreinte.h"
#include <stdio.h>

static bool charger(void)
{
    FILE *f = fopen("build/noms.tsv", "rb");
    if (!f) {
        perror("Index des noms absent. Lancer make");
        return false;
    }
    const size_t n = 24945154;
    char *donnees = calloc(n + 1, 1);
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = donnees && ctx && fread(donnees, 1, n, f) == n && fgetc(f) == EOF &&
        !ferror(f) && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) &&
        EVP_DigestUpdate(ctx, donnees, n) &&
        !verifier_empreinte(ctx, "8c5fefe7a0fa9ab1e111932d7041050a009d2b3335d63fad6e0c68ccd46d4c51");
    EVP_MD_CTX_free(ctx);
    fclose(f);
    if (!ok) {
        free(donnees);
        fputs("Index des noms invalide. Relancer make -B build/noms.tsv.\n", stderr);
        return false;
    }
    index_noms = donnees;
    taille = n;
    return true;
}
#endif

bool nom_vesum(const char *forme, char role, char lemme[64])
{
#ifndef __wasm__
    if (!index_noms && !charger())
        return false;
#endif
    size_t n = strlen(forme);
    if (!index_noms || !n || n >= 64)
        return false;
    /* Chercher la première ligne dont la forme est au moins égale au mot. */
    const char *debut = index_noms, *fin = index_noms + taille;
    while (debut < fin) {
        const char *milieu = debut + (fin - debut) / 2;
        while (milieu > debut && milieu[-1] != '\n')
            --milieu;
        if (strncmp(milieu, forme, n) < 0) {
            debut = strchr(milieu, '\n') + 1;
        } else {
            fin = milieu;
        }
    }
    for (const char *s = debut; !strncmp(s, forme, n) && s[n] == '\t'; s = strchr(s, '\n') + 1) {
        const char *mot = s + n + 1, *sep = strchr(mot, '\t');
        if (role && sep[1] != role)
            continue;
        if (lemme) {
            size_t k = (size_t)(sep - mot);
            if (!k || k >= 64)
                return false;
            memcpy(lemme, mot, k);
            lemme[k] = 0;
        }
        return true;
    }
    return false;
}

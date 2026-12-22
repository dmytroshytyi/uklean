/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ressources.h"
#include "noms.h"
#include <stdlib.h>
#include <string.h>

/* Le terminal et le navigateur consultent le même index TSV trié, sans
   construire une seconde table de plusieurs centaines de milliers d'entrées. */
typedef struct {
    char *donnees;
    size_t taille;
    const char *chemin, *empreinte;
} Index;

static Index noms = {
    NULL, 133239327, "build/noms.tsv",
    "bdfb13f1bc9c45efdc08a7910b27b26483844635d5a2af3e1542a361b29aa589"
};
static Index verbes = {
    NULL, 56230719, "build/lemmes.tsv",
    "ee317e9b9fbf9de6a2108b12ef208e9be7f5d03f62c8f4a1bb249a462c6e63a1"
};

#ifdef __wasm__
char *reserver_noms(size_t octets, int verbal)
{
    Index *d = verbal ? &verbes : &noms;
    if (octets != d->taille || d->donnees)
        return NULL;
    d->donnees = calloc(octets + 1, 1);
    return d->donnees;
}
#else
#include "empreinte.h"
#include <stdio.h>

static bool charger(Index *d)
{
    FILE *f = fopen(RESSOURCE(d->chemin), "rb");
    if (!f) {
        perror(d->chemin);
        return false;
    }
    const size_t n = d->taille;
    char *donnees = calloc(n + 1, 1);
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool ok = donnees && ctx && fread(donnees, 1, n, f) == n && fgetc(f) == EOF &&
        !ferror(f) && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) &&
        EVP_DigestUpdate(ctx, donnees, n) &&
        !verifier_empreinte(ctx, d->empreinte);
    EVP_MD_CTX_free(ctx);
    fclose(f);
    if (!ok) {
        free(donnees);
        fprintf(stderr, "Index invalide. Relancer make -B %s.\n", d->chemin);
        return false;
    }
    d->donnees = donnees;
    return true;
}
#endif

static bool disponible(Index *d)
{
#ifdef __wasm__
    return d->donnees != NULL;
#else
    return d->donnees || charger(d);
#endif
}

bool lexique_texte(void)
{
    return disponible(&noms) && disponible(&verbes);
}

static const char *premiere_ligne(Index *d, const char *forme, size_t n)
{
    if (!n || n >= 64 || !disponible(d))
        return NULL;
    /* Chercher la première ligne dont la forme est au moins égale au mot. */
    const char *debut = d->donnees, *fin = debut + d->taille;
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
    return debut;
}

/* Les rôles historiques restent indépendants des traits d'accord.
   Même ordre que dans scripts/noms.py. */
static char usage(char code)
{
    if (code>='1' && code<='6') return '?';
    if (code>='S' && code<='V') return '!';
    if (code<'A' || code>'R') return code;
    return "qqqqzzzzjjjjJJJJJJ"[code-'A'];
}

unsigned lectures_vesum(const char *forme, LectureMot liste[MAX_LECTURES])
{
    const size_t n = strlen(forme);
    Index *index[] = {&noms, &verbes};
    unsigned total = 0;
    for (unsigned j = 0; j < 2; ++j) {
        const char *s = premiere_ligne(index[j], forme, n);
        if (!s) continue;
        for (; !strncmp(s, forme, n) && s[n] == '\t'; s = strchr(s, '\n') + 1) {
            const char *mot = s + n + 1, *sep = strchr(mot, '\t');
            char role = usage(sep[1]);
            /* Les propriétés du lemme et les marques de conjugaison
               répètent une entrée déjà présente dans le même index. */
            if (strchr("aoeykx", role)) continue;
            char categorie = strchr("vhjb", role) ? role : strchr("J?!",role) ? 'j' : role == 't' ? 'v' : 'n';
            size_t k = strchr("huc", role) ? 0 : (size_t)(sep - mot);
            if (k >= sizeof liste[0].lemme) continue;
            unsigned i = 0;
            while (i < total && (liste[i].categorie != categorie ||
                    strlen(liste[i].lemme) != k || memcmp(liste[i].lemme, mot, k))) ++i;
            if (i < total) continue;
            if (total == MAX_LECTURES) return total;
            liste[i].categorie = categorie;
            memcpy(liste[i].lemme, mot, k);
            liste[i].lemme[k] = 0;
            ++total;
        }
    }
    return total;
}

static char chercher(const char *forme, char role, char lemme[64], const char *attendu)
{
    Index *d = role && strchr("vheyk",role) ? &verbes : &noms;
    size_t n = strlen(forme);
    const char *debut = premiere_ligne(d, forme, n);
    if (!debut)
        return false;
    for (const char *s = debut; !strncmp(s, forme, n) && s[n] == '\t'; s = strchr(s, '\n') + 1) {
        const char *mot = s + n + 1, *sep = strchr(mot, '\t');
        char type = usage(sep[1]);
        if (role ? type!=role : strchr("iraogujtbdzqcwxJ?!XYZ",type)!=NULL)
            continue;
        if (attendu && ((size_t)(sep-mot)!=strlen(attendu) || memcmp(mot,attendu,strlen(attendu))))
            continue;
        if (lemme) {
            size_t k = (size_t)(sep - mot);
            if (!k || k >= 64)
                return false;
            memcpy(lemme, mot, k);
            lemme[k] = 0;
        }
        return sep[1];
    }
    return false;
}

bool nom_vesum(const char *forme, char role, char lemme[64])
{
    /* L'ensemble des candidats ne fournit pas de premier choix. */
    if ((role=='w' || role=='x') && lemme) return false;
    return chercher(forme,role,lemme,NULL);
}

bool accord_epithete(const char *adj, const char *nom, char cas, char lemme[64])
{
    if (!lemme || (cas!='q' && cas!='z' && cas!='?' && cas!='!')) return false;
    char type=cas=='q' ? 'j' : 'J';
    if (cas=='?') { type='?'; cas='z'; }
    if (cas=='!') { type='!'; cas='q'; }
    char a=chercher(adj,type,NULL,NULL);
    if (a>='1' && a<='6') a=(char)(a-'1'+'M');
    if (a>='S' && a<='V') a=(char)(a-'S'+'I');
    if (a<'I' || a>'R') return false;
    char n=chercher(nom,cas,lemme,NULL);
    if (n<'A' || n>'H') return false;
    /* À l'accusatif masculin et pluriel, la forme dépend de l'animation. */
    if (a=='Q' || a=='R')
        return n==(a=='Q'?'E':'H') && nom_vesum(lemme,'a',NULL);
    if ((a=='M' || a=='P') && !nom_vesum(lemme,'o',NULL)) return false;
    return a-'I'==n-'A';
}

bool instrumental_possible(const char *forme, const char *lemme)
{
    return chercher(forme,'w',NULL,lemme);
}

char accord_nombre(uint64_t n)
{
    if (n % 100 >= 11 && n % 100 <= 14) return 'm';
    if (n % 10 == 1) return 's';
    return n % 10 >= 2 && n % 10 <= 4 ? 'f' : 'm';
}

bool meme_article(const char *offre, uint64_t lot, const char *demande, uint64_t quantite)
{
    char a[64], b[64];
    char gauche = accord_nombre(lot), droite = accord_nombre(quantite);
    bool connu = nom_vesum(offre, gauche, a);
    bool attendu = nom_vesum(demande, droite, b);
    if (connu && attendu) return !strcmp(a, b);
    if (connu && droite == 'f') return chercher(demande, 'x', NULL, a);
    if (attendu && gauche == 'f') return chercher(offre, 'x', NULL, b);
    return false;
}

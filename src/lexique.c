/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "ressources.h"
#include "lexique.h"
#include "empreinte.h"
#include <string.h>

/* Chaque entrée donne une racine autorisée et sa signature morphologique.
   L'interprétation arithmétique vient de la grammaire du domaine. */
static const struct { const char *lemme, *traits; } racines[ROLES] = {
    [NOM] = {"число", "noun:n:v_naz"}, [ACC] = {"число", "noun:n:v_zna"},
    [GEN] = {"число", "noun:n:v_rod"}, [DAT] = {"число", "noun:n:v_dav"},
    [ADJ_NOM] = {"натуральний", "adj:n:v_naz:compb"},
    [ADJ_ACC] = {"натуральний", "adj:n:v_zna:compb"},
    [ADJ_GEN] = {"натуральний", "adj:n:v_rod:compb"},
    [ADJ_DAT] = {"натуральний", "adj:n:v_dav:compb"},
    [INFERIEUR] = {"менший", "adj:n:v_naz:compc"},
    [SUPERIEUR] = {"більший", "adj:n:v_naz:compc"},
    [EGAL] = {"дорівнювати", "verb:pres:s:3"},
    [SI] = {"якщо", "conj:subord"}, [ALORS] = {"то", "conj:subord"},
    [ET] = {"і", "conj:coord"}, [ZA] = {"за", "prep"}, [VID] = {"від", "prep"},
    [NON] = {"не", "part"}, [PLUS] = {"плюс", "noninfl"}
};

/* Un sens numéroté commence par son identifiant et se termine au numéro
   suivant. Le champ central des fichiers VESUM utilise ces séparateurs. */
static size_t compter_sens(char *champ, const char *categorie)
{
    size_t total = 0;
    bool deja_vu = false;
    char *suite = NULL;
    for (char *s = strtok_r(champ, ":", &suite); s; s = strtok_r(NULL, ":", &suite)) {
        if (*s && strspn(s, "0123456789") == strlen(s))
            deja_vu = false;
        else if (!deja_vu && !strcmp(s, categorie)) {
            ++total;
            deja_vu = true;
        }
    }
    return total;
}

static int taxonomie(const char *chemin, const char *lemme, const char *categorie,
                     const char *empreinte)
{
    FILE *f = fopen(RESSOURCE(chemin), "rb");
    if (!f) {
        perror("Tables VESUM absentes. Initialiser les sous-modules");
        return 5;
    }
    char ligne[512];
    size_t n = 0;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    bool valide = ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);
    while (valide && fgets(ligne, sizeof ligne, f)) {
        /* Les deux tables se terminent par LF. Refuser toute ligne coupée
           ou contenant un octet nul avant de la découper. */
        if (!strchr(ligne, '\n') || !EVP_DigestUpdate(ctx, ligne, strlen(ligne))) {
            valide = false;
            break;
        }
        char *champ = strchr(ligne, ',');
        if (!champ)
            continue;
        *champ++ = 0;
        if (strcmp(ligne, lemme))
            continue;
        champ[strcspn(champ, ",\r\n")] = 0;
        n += compter_sens(champ, categorie);
    }
    valide = valide && !ferror(f) && verifier_empreinte(ctx, empreinte) == 0;
    EVP_MD_CTX_free(ctx);
    if (fclose(f))
        valide = false;
    /* Signaler une ambiguïté explicite avant tout autre refus. */
    if (!valide && n <= 1) {
        fprintf(stderr, "Tables VESUM non conformes, fichier %s.\n", chemin);
        return 5;
    }
    if (n != 1) {
        fprintf(stderr, "Sens non résolu pour %s, catégorie %s, %zu candidats.\n",
                lemme, categorie, n);
        return 3;
    }
    return 0;
}

static int resoudre(const Morpho *dico, const char *mot, Lectures *resultat)
{
    for (size_t r = 0; r < ROLES; ++r) {
        const char *lemme, *traits;
        for (size_t j = 0; morpho_candidat(dico, mot, racines[r].traits, j,
                                            &lemme, &traits); ++j) {
            if (strcmp(lemme, racines[r].lemme))
                continue;
            if (resultat->traits[r] ||
                (resultat->lemme && strcmp(resultat->lemme, lemme))) {
                fprintf(stderr, "Plusieurs lectures compatibles pour %s.\n", mot);
                return 2;
            }
            resultat->lemme = lemme;
            resultat->traits[r] = traits;
        }
    }
    if (resultat->lemme)
        return 0;

    size_t noms = morpho_count(dico, mot, NULL, "noun:v_naz");
    if (noms > 1)
        fprintf(stderr, "Homonymie non résolue pour %s, %zu noms au nominatif.\n", mot, noms);
    else if (!morpho_count(dico, mot, NULL, NULL))
        fprintf(stderr, "Forme absente de VESUM, %s.\n", mot);
    else
        fprintf(stderr, "Racine ou flexion hors du domaine, %s.\n", mot);
    return 2;
}

int classer(const Phrase *p, const Morpho *dico, Lexique *lexique, bool trace)
{
    if (!vesum_valide(dico))
        return 2;
    *lexique = (Lexique){0};
    for (size_t i = 0; i < p->n; ++i) {
        const char *s = p->texte[i];
        if (!strcmp(s, ".") || !strcmp(s, ",") ||
            (strlen(s) == 1 && strchr("xyz", s[0])) ||
            strspn(s, "0123456789") == strlen(s))
            continue;
        Lectures *m = &lexique->mots[i];
        int code = resoudre(dico, s, m);
        if (code)
            return code;
        if (trace)
            fprintf(stderr, "  UK %zu  %s  %s  %zu analyses VESUM\n",
                    i + 1, s, m->lemme, morpho_count(dico, s, NULL, NULL));
        size_t j = 0;
        while (j < lexique->n && strcmp(lexique->lemmes[j], m->lemme))
            ++j;
        if (j < lexique->n)
            continue;
        lexique->lemmes[lexique->n++] = m->lemme;
        if (m->traits[NOM] || m->traits[GEN] || m->traits[DAT] || m->traits[ACC])
            code = taxonomie("tiers/dict_uk/data/sem/noun.csv", m->lemme, "quantity",
                "396aea4c1753dbb8fb2f56f7590694e0cb8d8407eb709afb36c830ceba47fc17");
        else if (m->traits[INFERIEUR] || m->traits[SUPERIEUR])
            code = taxonomie("tiers/dict_uk/data/sem/adj.csv", m->lemme, "size",
                "aee91873f9482e626ae69a63bb61470cde556218f4a1d832062987bea8689a23");
        if (code)
            return code;
    }
    return 0;
}

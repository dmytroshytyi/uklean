/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ressources.h"
#include "cahier.h"
#include <stdlib.h>
#include <string.h>

/* Le cahier est indexé par question, les diagnostics par numéro.
   Chaque clé désigne au plus une ligne. */
static int chercher(const char *chemin, const char *cle, bool revue, Fiche *fiche)
{
    FILE *f = fopen(RESSOURCE(chemin), "r");
    if (!f) return 5;
    char *ligne = NULL;
    size_t capacite = 0;
    int code = 0;
    bool trouve = false;
    ssize_t lus;
    while ((lus = getline(&ligne, &capacite, f)) >= 0) {
        if (memchr(ligne, 0, (size_t)lus)) { code = 5; break; }
        if (ligne[0] == '#') continue;
        char *col[8], *suite = ligne;
        for (size_t i = 0; i < (revue ? 8u : 7u); ++i) {
            col[i] = strtok_r(i ? NULL : ligne, "\t\r\n", &suite);
            if (!col[i]) { code = 5; break; }
        }
        if (code || strtok_r(NULL, "\t\r\n", &suite)) { code = 5; break; }
        if (strcmp(cle, col[revue ? 0 : 1])) continue;
        if (trouve) { code = 5; break; }
        trouve = true;
        const char *formule = col[2];
        if (revue) {
            fprintf(stderr, "Diagnostic du cahier (%s). %s\n", col[1], col[3]);
            /* La colonne 6 décrit le corrigé et ne sert jamais de solution. */
            if (!strcmp(col[6], "-")) continue;
            formule = col[6];
        } else {
            if (strlen(col[0]) >= sizeof fiche->numero) { code = 5; break; }
            strcpy(fiche->numero, col[0]);
            fiche->revue = strcmp(col[6], "lecture") != 0;
        }
        if (strlen(formule) >= sizeof fiche->formule.texte) { code = 5; break; }
        strcpy(fiche->formule.texte, formule);
    }
    free(ligne);
    if (!feof(f) || ferror(f) || (revue && trouve != fiche->revue)) code = 5;
    if (fclose(f)) code = 5;
    return code;
}

int consulter_cahier(const char *texte, Fiche *fiche)
{
    /* Seul le saut de ligne final est facultatif. Aucun bloc de traduction. */
    size_t n = strcspn(texte, "\r\n");
    if (!n || texte[n + strspn(texte+n, "\r\n")]) return 0;
    char *question = strndup(texte, n);
    if (!question) return 5;
    int code = chercher("exemples/cahier.tsv", question, false, fiche);
    free(question);
    if (code || !fiche->numero[0]) return code;
    return chercher("exemples/lectures.tsv", fiche->numero, true, fiche);
}

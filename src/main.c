/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "dag.h"
#include "lexique.h"
#include "miroir.h"
#include "preuve.h"
#include "semantique.h"
#include <locale.h>
#include <string.h>

typedef struct {
    Phrase phrases[LANGUES];
    Regle regles[LANGUES];
    const char *chemin;
    Morpho *dico;
    Lexique lexique;
    bool trace;
    Temoin temoin;
    FILE *sortie;
} Travail;

static int lecture(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return lire(stdin, t->phrases);
}

static int dictionnaire(void *ptr, size_t voie)
{
    Travail *t = ptr;
    const Phrase *p = &t->phrases[voie];
    const char *formes[MOTS];
    for (size_t i = 0; i < p->n; ++i)
        formes[i] = p->texte[i];
    t->dico = vesum_load(t->chemin, formes, p->n);
    if (!t->dico) {
        perror("VESUM 6.8.6 obligatoire. Vérifier le fichier ou lancer make vesum");
        return 5;
    }
    return 0;
}

static int lexique(void *ptr, size_t voie)
{
    Travail *t = ptr;
    return classer(&t->phrases[voie], t->dico, &t->lexique, t->trace);
}

static int syntaxe(void *ptr, size_t voie)
{
    Travail *t = ptr;
    if (voie == UK)
        return analyser_uk(&t->phrases[UK], &t->lexique, &t->regles[UK], t->trace);
    return traduire(&t->phrases[voie], voie, &t->regles[voie]);
}

static int comparer(void *ptr, size_t voie)
{
    Travail *t = ptr;
    /* Les traductions peuvent bloquer la publication. Seul l'ukrainien
       détermine la proposition à démontrer. */
    if (accord(&t->regles[UK], &t->regles[voie]))
        return 0;
    fprintf(stderr, "Désaccord structurel entre l'ukrainien et %s.\n",
            voie == FR ? "le français" : "l'anglais");
    return 3;
}

static int chercher_temoin(void *ptr, size_t voie)
{
    Travail *t = ptr;
    if (chercher(&t->regles[voie], &t->temoin))
        return 0;
    fputs("Aucun témoin trouvé dans la limite de recherche.\n", stderr);
    return 3;
}

static int emission(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return produire(t->sortie, t->regles, t->temoin);
}

static int projection(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return miroir_lexical(t->sortie, t->lexique.lemmes, t->lexique.n) ? 5 : 0;
}

static int condensation(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return miroir(stdin, t->sortie) ? 2 : 0;
}

static int verification(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return verifier(t->sortie);
}

static int publication(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return publier(t->sortie);
}

enum {
    LIRE, DICO, SENS, UKR, FRA, ANG, ACCORD_FR, ACCORD_EN, TEMOIN,
    ECRIRE, PROJECTION, LEAN, SORTIR
};

static const Noeud phrases[] = {
    [LIRE]       = {"Lecture des trois lignes", 0, lecture, 0},
    [DICO]       = {"Vérification et lecture de VESUM", BIT(LIRE), dictionnaire, UK},
    [SENS]       = {"Lemmes et catégories sémantiques", BIT(DICO), lexique, UK},
    [UKR]        = {"Règle de référence en ukrainien", BIT(SENS), syntaxe, UK},
    [FRA]        = {"Analyse française", BIT(LIRE), syntaxe, FR},
    [ANG]        = {"Analyse anglaise", BIT(LIRE), syntaxe, EN},
    [ACCORD_FR]  = {"Accord du français avec l'ukrainien", BIT(UKR)|BIT(FRA), comparer, FR},
    [ACCORD_EN]  = {"Accord de l'anglais avec l'ukrainien", BIT(UKR)|BIT(ANG), comparer, EN},
    [TEMOIN]     = {"Témoin des hypothèses ukrainiennes", BIT(UKR), chercher_temoin, UK},
    [ECRIRE]     = {"Génération Lean", BIT(ACCORD_FR)|BIT(ACCORD_EN)|BIT(TEMOIN), emission, 0},
    [PROJECTION] = {"Condensation du lexique ukrainien", BIT(SENS)|BIT(ECRIRE), projection, 0},
    [LEAN]       = {"Vérification Lean", BIT(PROJECTION), verification, 0},
    [SORTIR]     = {"Publication", BIT(LEAN), publication, 0}
};

static const Noeud graphe[] = {
    {"Condensation du graphe lexical", 0, condensation, 0},
    {"Vérification Lean", BIT(0), verification, 0},
    {"Publication", BIT(1), publication, 0}
};

static void usage(FILE *flux)
{
    fputs("Usage\n"
          "  uklean [--trace] [--vesum fichier] < triplet.txt\n"
          "  VESUM 6.8.6 requis pour les phrases. Chemin par défaut build/dict_corp_vis.txt\n"
          "  uklean semantique [--auto] [--regles fichier.tsv] [--dernier] [--trace] [--vesum fichier] < recit.txt\n"
          "  --auto complète un calcul ou un problème ukrainien par deux traductions dérivées.\n"
          "  uklean miroir [--trace] < graphe.tsv\n"
          "La sortie standard reçoit le module Lean après vérification.\n", flux);
}

int main(int argc, char **argv)
{
    Travail t = {0};
    bool trace = false;
    bool dernier = false, auto_traduire = false;
    const char *regles = NULL;
    bool recit = argc > 1 && !strcmp(argv[1], "semantique");
    bool mode_graphe = argc > 1 && !strcmp(argv[1], "miroir");
    if (argc == 2 && !strcmp(argv[1], "--help")) {
        usage(stdout);
        return 0;
    }
    for (int i = mode_graphe || recit ? 2 : 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--trace") && !trace)
            trace = true;
        else if (!mode_graphe && !strcmp(argv[i], "--vesum") && !t.chemin && i + 1 < argc)
            t.chemin = argv[++i];
        else if (recit && !strcmp(argv[i], "--regles") && !regles && i + 1 < argc)
            regles = argv[++i];
        else if (recit && !strcmp(argv[i], "--auto") && !auto_traduire)
            auto_traduire = true;
        else if (recit && !strcmp(argv[i], "--dernier") && !dernier)
            dernier = true;
        else {
            usage(stderr);
            return 2;
        }
    }
    if (!setlocale(LC_CTYPE, "C.UTF-8")) {
        fputs("Locale C.UTF-8 indisponible.\n", stderr);
        return 5;
    }
    t.trace = trace;
    if (!mode_graphe && !t.chemin)
        t.chemin = "build/dict_corp_vis.txt";
    t.sortie = tmpfile();
    if (!t.sortie) {
        perror("Fichier temporaire");
        return 5;
    }
    int code;
    if (recit) {
        FILE *texte = auto_traduire ? tmpfile() : stdin;
        code = texte ? 0 : 5;
        if (!code && auto_traduire) {
            code = suggerer(stdin, texte, true);
            if (!code && fseek(texte, 0, SEEK_SET))
                code = 5;
        }
        if (!code)
            code = semantique(texte, t.sortie, regles ? regles : "regles/recits.tsv",
                              t.chemin, dernier, trace);
        if (auto_traduire && texte && fclose(texte))
            code = 5;
    } else if (mode_graphe)
        code = executer(graphe, sizeof graphe / sizeof *graphe, &t, trace);
    else
        code = executer(phrases, sizeof phrases / sizeof *phrases, &t, trace);
    morpho_free(t.dico);
    if (fclose(t.sortie) || code < 0)
        code = 5;
    if (code == 5)
        fputs("Erreur de ressource ou de configuration.\n", stderr);
    return code;
}

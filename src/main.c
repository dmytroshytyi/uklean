/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "relations.h"
#include "apprentissage.h"
#include "ressources.h"
#include "entete.h"
#include "ancrage.h"
#include "cahier.h"
#include "../politique/modele.h"
#include "dag.h"
#include "don.h"
#include "../politique/seuils.h"
#include "formule.h"
#include "ferme.h"
#include "libre.h"
#include "prose.h"
#include "calcul.h"
#include "lexique.h"
#include "miroir.h"
#include "preuve.h"
#include "proposition_age.h"
#include "proposition_ir.h"
#include "registre_texte.h"
#include "semantique.h"
#include <locale.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    Phrase phrases[LANGUES];
    Inclusions inclusions[LANGUES];
    Regle regles[LANGUES];
    const char *chemin, *depart, *profondeur;
    Morpho *dico;
    Lexique lexique;
    bool trace;
    Temoin temoin;
    bool sonder;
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
    int code = produire(t->sortie, t->regles, t->temoin);
    if (!code && t->sonder) code = sonder(t->sortie, &t->regles[UK]);
    return code;
}

static int analyser_classes(void *ptr, size_t voie)
{
    Travail *t = ptr;
    int code = lire_inclusions(&t->phrases[voie], voie, t->dico, t->trace, &t->inclusions[voie]);
    if (code == 2) fprintf(stderr, "Structure incorrecte à la ligne %zu.\n", voie + 1);
    return code;
}

static int ancrer(void *ptr, size_t voie)
{
    (void)voie;
    Travail *t = ptr;
    return prouver_inclusions(t->sortie, t->inclusions, t->phrases);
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
    return miroir_borne(stdin, t->sortie, t->depart, t->profondeur) ? 2 : 0;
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

static const Noeud ancrage[] = {
    {"Lecture des trois lignes", 0, lecture, 0},
    {"Vérification et lecture de VESUM", BIT(0), dictionnaire, UK},
    {"Cas, accords et sens en ukrainien", BIT(1), analyser_classes, UK},
    {"Inclusions en français", BIT(0), analyser_classes, FR},
    {"Inclusions en anglais", BIT(0), analyser_classes, EN},
    {"Accord des classes et traduction logique", BIT(2)|BIT(3)|BIT(4), ancrer, 0},
    {"Vérification Lean", BIT(5), verification, 0},
    {"Publication", BIT(6), publication, 0}
};

static const Noeud graphe[] = {
    {"Condensation du graphe lexical", 0, condensation, 0},
    {"Vérification Lean", BIT(0), verification, 0},
    {"Publication", BIT(1), publication, 0}
};

/* Le mode automatique conserve le refus d'une incohérence. Seul un échec
   de reconnaissance autorise une lecture par rôles de la prose originale. */
static int lecture_libre(char *texte, size_t n, FILE *sortie, bool *rationnel, bool discours)
{
    char *debut = texte;
    if (*debut == '#') {
        char *fin = memchr(texte, '\n', n);
        if (!fin) {
            fputs("Énoncé manquant après l’en-tête.\n", stderr);
            return 2;
        }
        *fin = 0;
        if (fin > texte && fin[-1] == '\r') fin[-1] = 0;
        if (!entete_datee(texte)) {
            fputs("En-tête invalide.\n", stderr);
            return 2;
        }
        debut = fin + 1;
    }
    size_t longueur = n - (size_t)(debut - texte);
    Ligne formule;
    /* Après l'en-tête, seul le lecteur des choix numérotés accepte #.
       Il doit justifier tous les numéros avant de produire un calcul. */
    if (!longueur || memchr(debut, '#', longueur)) {
        if (!longueur || grandeurs(debut, longueur, &formule)) {
            fputs("Énoncé vide ou caractère # interdit.\n", stderr);
            return 2;
        }
        *rationnel = true;
        return fprintf(sortie,"%s\n%s",formule.texte,debut) < 0 ? 5 : 0;
    }
    int scolaire = ecole(debut, longueur, &formule);
    if (!scolaire) {
        *rationnel = true;
        if (strcmp(formule.texte, "?discours"))
            fprintf(stderr, "Relation entre grandeurs. Formule retenue %s.\n", formule.texte);
        return fprintf(sortie,"%s\n%s",formule.texte,debut) < 0 ? 5 : 0;
    }
    if (scolaire != 2) {
        fputs("Les grandeurs de l’exercice sont incompatibles.\n", stderr);
        return scolaire;
    }
    FILE *source = fmemopen(debut, longueur, "r");
    if (!source) return 5;
    int code = suggerer(source, sortie, true);
    if (fclose(source)) return 5;
    if (code != 2) return code;

    code = extraire_prose(debut, longueur, &formule);
    if (code == 2 || code == 3) {
        int autre = grandeurs(debut, longueur, &formule);
        if (autre == 2 && code == 2 && discours) {
            *rationnel = true;
            return fprintf(sortie, "?discours\n%s", debut) < 0 ? 5 : 0;
        }
        if (autre) return autre == 2 ? code : autre;
        *rationnel = true;
        fprintf(stderr, "Relation entre grandeurs. Formule retenue %s.\n", formule.texte);
        fprintf(sortie, "%s\n", formule.texte);
        return fwrite(debut, 1, longueur, sortie) == longueur ? 0 : 5;
    }
    if (code) return code;
    fprintf(stderr, "Lecture automatique de la prose. Expression retenue %s.\n", formule.texte);
    Expression e;
    if (analyser_calcul(formule.texte, UK, &e)) return 3;
    fprintf(sortie, "Обчисли %s.\n", formule.texte);
    return proposer_calcul(sortie, &e);
}

static int automatique(FILE *sortie, bool *rationnel, bool cahier, bool *module_direct)
{
    char texte[65536];
    size_t n = fread(texte, 1, sizeof texte, stdin);
    if (ferror(stdin)) return 5;
    if (!n || n == sizeof texte || memchr(texte, 0, n)) {
        fputs("Texte vide, trop long ou contenant un octet nul.\n", stderr);
        return 2;
    }
    texte[n] = 0;
    if (est_relations(texte, n)) {
        *module_direct = true;
        return compiler_relations(sortie, texte, n);
    }
    if (!strncmp(texte,"Прийняти пакет IPv4,",strlen("Прийняти пакет IPv4,"))) {
        *module_direct=true;
        return compiler_politique(texte,n,sortie);
    }
    if (!cahier) return lecture_libre(texte, n, sortie, rationnel, true);

    Fiche fiche = {0};
    int code = consulter_cahier(texte, &fiche);
    if (code) return code;
    /* Les cas revus demandent un contrôle explicite avant tout calcul.
       Pour les autres, la lecture indépendante reste prioritaire. */
    if (!fiche.revue) {
        code = lecture_libre(texte, n, sortie, rationnel, !fiche.numero[0]);
        if (!fiche.numero[0] || (code != 2 && code != 3)) return code;
        if (ferror(sortie) || ftell(sortie) != 0) return 5;
    }
    fprintf(stderr, "Cahier ukrainien, exercice %s. Formule annotée %s.\n",
            fiche.numero, fiche.formule.texte);
    *rationnel = true;
    return fprintf(sortie, "%s\n%s", fiche.formule.texte, texte) < 0 ? 5 : 0;
}

static void usage(FILE *flux)
{
    if (flux == stdout || !isatty(STDERR_FILENO))
        fputs(SIGNATURE_UKLEAN "\n", flux);
    fputs("Usage\n"
          "  uklean --help              Aide\n"
          "  uklean --version           Version\n"
#ifdef UKLEAN_MONOFICHIER
          "  uklean atelier             Serveur local sur http://127.0.0.1:8765/\n"
          "  uklean --licences          Conditions des composants et des données\n"
#endif
          "  uklean seuils comparer v1.txt v2.txt\n"
          "  uklean registre < question.txt\n"
          "  uklean proposer [coupure ...] < question.txt > trace.json\n"
          "  uklean proposition trace.json < question.txt\n"
          "  uklean proposition doublePasse|tripleFutur nom x y calcul < question.txt\n"
          "  uklean automate comparer v1.txt v2.txt\n"
          "  uklean automate lean|traduire|c < automate.txt\n"
          "  uklean politique lean|traduire|c|preuve-c|attester|certificat < regle.txt\n"
          "  uklean politique dossier|livrer ancienne.txt [decision.txt] < nouvelle.txt\n"
          "  uklean politique comparer [v1.txt v2.txt]\n"
          "  uklean politique proposer|question < consigne.txt\n"
          "  uklean politique garantir consigne.txt proposition.txt [decision.txt]\n"
          "  uklean politique verifier consigne.txt proposition.txt\n"
          "  uklean politique choisir oui|non < consigne.txt > decision.txt\n"
          "  uklean politique rejouer decision.txt < consigne.txt\n"
          "  uklean [--trace] [--vesum fichier] < triplet.txt\n"
          "  uklean ancrage [--trace] [--vesum fichier] < triplet.txt\n"
          "  VESUM 6.8.6 requis pour les phrases. Chemin par défaut build/dict_corp_vis.txt\n"
          "  uklean automate|politique c-verifie < source.txt > resultat.c\n"
          "  uklean --sonder [--trace] [--vesum fichier] < triplet.txt\n"
          "  uklean semantique [--auto [--cahier]] [--regles fichier.tsv] [--dernier] [--trace] [--vesum fichier] < recit.txt\n"
          "  --auto complète un calcul ou un problème ukrainien par deux traductions dérivées.\n"
          "  --cahier autorise les lectures annotées pour les énoncés identiques.\n"
          "  uklean don verifier certificat.lean < question.txt\n"
          "  uklean ferme proposer|auto < question.txt\n"
          "  uklean ferme verifier candidat.txt < question.txt\n"
          "  uklean apprendre --memoire dossier [--source identifiant] [--exact] [--zero] [--rejouer] < objectif.txt\n"
          "  uklean semantique --auto --memoire dossier < objectif.txt\n"
          "  uklean formule < formule-et-enonce.txt\n"
          "  uklean texte < original.txt\n"
          "  uklean analyser [--bibliotheque regles.txt | --exporter-regles] < original.txt\n"
          "  analyser conserve le texte, relève les lectures possibles et interroge les faits.\n"
          "  Le préambule Відношення. active les relations libres dans analyser et semantique --auto.\n"
          "  uklean miroir [--developper mot profondeur] [--trace] < graphe.tsv\n"
          "La sortie standard reçoit le module Lean après vérification.\n", flux);
}

int main(int argc, char **argv)
{
    if (argc == 2 && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))) {
        usage(stdout);
        return 0;
    }
#ifndef UKLEAN_MONOFICHIER
    if (argc == 2 && !strcmp(argv[1], "--version")) {
        puts("uklean " VERSION_UKLEAN " | Auteur : " NOM_AUTEUR);
        return 0;
    }
    /* Le lanceur du fichier unique affiche déjà la signature avant l’extraction. */
    if (isatty(STDERR_FILENO)) fputs(SIGNATURE_UKLEAN "\n", stderr);
#endif
    if (argc>=2 && !strcmp(argv[1],"apprendre")) return apprendre_cli(argc-2,argv+2);
    if (argc>=4 && !strcmp(argv[1],"semantique") && !strcmp(argv[2],"--auto") &&
        !strcmp(argv[3],"--memoire")) return apprendre_cli(argc-3,argv+3);
    if (argc==5 && !strcmp(argv[1],"seuils") && !strcmp(argv[2],"comparer"))
        return comparer_seuils(argv[3],argv[4]);
    if (argc >= 2 && !strcmp(argv[1], "proposer")) return proposition_ir(NULL,argc-2,argv+2);
    if (argc == 3 && !strcmp(argv[1], "proposition")) return proposition_ir(argv[2],0,NULL);
    if (argc == 7 && !strcmp(argv[1], "proposition"))
        return proposition_age(argv[2], argv[3], argv[4], argv[5], argv[6]);
    if (argc==5 && !strcmp(argv[1],"automate") && !strcmp(argv[2],"comparer"))
        return comparer_automates(argv[3],argv[4]);
    if (argc==3 && !strcmp(argv[1],"automate")) return automate_cli(argv[2]);
    if (argc>=3 && !strcmp(argv[1],"politique")) return politique_cli(argc-2,argv+2);
    if (argc==4 && !strcmp(argv[1],"don") && !strcmp(argv[2],"verifier")) return verifier_don(argv[3]);
    if (argc>=3 && !strcmp(argv[1],"ferme")) return ferme_cli(argc-2,argv+2);
    Travail t = {0};
    bool trace = false;
    bool dernier = false, auto_traduire = false, cahier = false;
    const char *regles = NULL;
    bool formule = argc == 2 && !strcmp(argv[1], "formule");
    bool registre = argc == 2 && !strcmp(argv[1], "registre");
    bool analyse = argc >= 2 && !strcmp(argv[1], "analyser");
    bool exporter = analyse && argc == 3 && !strcmp(argv[2], "--exporter-regles");
    bool importer = analyse && argc == 4 && !strcmp(argv[2], "--bibliotheque");
    bool analyser = analyse && (argc == 2 || exporter || importer);
    bool libre = registre || analyser || (argc == 2 && !strcmp(argv[1], "texte"));
    bool recit = argc > 1 && !strcmp(argv[1], "semantique");
    bool classes = argc > 1 && !strcmp(argv[1], "ancrage");
    bool mode_graphe = argc > 1 && !strcmp(argv[1], "miroir");
    int debut_options = mode_graphe || classes || recit || libre || formule ? 2 : 1;
    for (int i = analyser ? argc : debut_options; i < argc; ++i) {
        if (!strcmp(argv[i], "--trace") && !trace)
            trace = true;
        else if (mode_graphe && !strcmp(argv[i], "--developper") && !t.depart && i + 2 < argc) {
            t.depart = argv[++i];
            t.profondeur = argv[++i];
        } else if (!mode_graphe && !strcmp(argv[i], "--vesum") && !t.chemin && i + 1 < argc)
            t.chemin = argv[++i];
        else if (argv[1][0] == '-' && !t.sonder && !strcmp(argv[i], "--sonder"))
            t.sonder = true;
        else if (recit && !strcmp(argv[i], "--regles") && !regles && i + 1 < argc)
            regles = argv[++i];
        else if (recit && !strcmp(argv[i], "--auto") && !auto_traduire)
            auto_traduire = true;
        else if (recit && !strcmp(argv[i], "--cahier") && !cahier)
            cahier = true;
        else if (recit && !strcmp(argv[i], "--dernier") && !dernier)
            dernier = true;
        else {
            usage(stderr);
            return 2;
        }
    }
    if (cahier && !auto_traduire) {
        usage(stderr);
        return 2;
    }
    if (!setlocale(LC_CTYPE, "C.UTF-8")) {
        fputs("Locale C.UTF-8 indisponible.\n", stderr);
        return 5;
    }
    t.trace = trace;
    /* Le chemin doit rester valide pendant toutes les étapes du traitement. */
    const char *dictionnaire = RESSOURCE("build/dict_corp_vis.txt");
    if (!mode_graphe && !t.chemin)
        t.chemin = dictionnaire;
    t.sortie = tmpfile();
    if (!t.sortie) {
        perror("Fichier temporaire");
        return 5;
    }
    int code;
    if (formule) {
        code = compiler_formule(stdin, t.sortie);
        if (code == 2 || code == 3)
            fputs("Formule ou paramètres invalides. Vérifier les unités et les diviseurs.\n", stderr);
        if (!code) code = verifier(t.sortie);
        if (!code) code = publier(t.sortie);
    } else if (libre) {
        char original[65537];
        size_t n = fread(original, 1, sizeof original, stdin);
        FILE *bibliotheque = exporter ? tmpfile() : NULL;
        if (ferror(stdin) || (exporter && !bibliotheque)) code = 5;
        else if (importer) {
            code = importer_regles(argv[3], original, &n, sizeof original);
            if (!code) code = compiler_relations(t.sortie, original, n);
        } else if (exporter) code = compiler_bibliotheque(t.sortie, original, n, bibliotheque);
        else if (registre) code = registre_texte(original,n,NULL,t.sortie);
        else if (analyser) code = compiler_discours(t.sortie, original, n);
        else code = compiler_texte(t.sortie, original, n);
        if (code == 2 && registre)
            fputs("Registre incomplet, ambigu ou incompatible.\n",stderr);
        else if (code == 2 && !(analyser && est_relations(original, n)))
            fputs("Texte UTF-8 non vide attendu, au plus 16 000 unités UTF-16.\n", stderr);
        if (!code) code = verifier(t.sortie);
        if (!code) code = publier(exporter ? bibliotheque : t.sortie);
        if (bibliotheque && fclose(bibliotheque)) code = 5;
    } else if (recit) {
        bool rationnel = false, module_direct = false;
        FILE *texte = auto_traduire ? tmpfile() : stdin;
        code = texte ? 0 : 5;
        if (!code && auto_traduire) {
            code = automatique(texte, &rationnel, cahier, &module_direct);
            if (!code && !module_direct && fseek(texte, 0, SEEK_SET))
                code = 5;
        }
        if (!code && module_direct) {
            code=verifier(texte);
            if (!code) code=publier(texte);
        } else if (!code && rationnel) {
            const char *formes[] = {"відсоток", "година"};
            t.dico = vesum_load(t.chemin, formes, 2);
            if (!vesum_valide(t.dico)) code = 5;
            if (!code) code = compiler_formule(texte, t.sortie);
            if (code == 2 || code == 3)
                fputs("Vérifier la formule, les données et les diviseurs.\n", stderr);
            if (!code) code = verifier(t.sortie);
            if (!code) code = publier(t.sortie);
        } else if (!code)
            code = semantique(texte, t.sortie, regles ? regles : RESSOURCE("regles/recits.tsv"),
                              t.chemin, dernier, trace);
        if (auto_traduire && texte && fclose(texte))
            code = 5;
    } else if (classes)
        code = executer(ancrage, sizeof ancrage / sizeof *ancrage, &t, trace);
    else if (mode_graphe)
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

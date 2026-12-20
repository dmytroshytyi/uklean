/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
#include "noms.h"
#include "semantique.h"

#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Limiter les lettres avant de passer en minuscules. Le programme principal
   choisit la locale C.UTF-8. */
static bool lettre(wchar_t c)
{
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           wcschr(L"àâæçéèêëîïôœùûüÿÀÂÆÇÉÈÊËÎÏÔŒÙÛÜŸ"
                  L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя"
                  L"АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ", c);
}

static bool operateur(wchar_t c)
{
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '=' ||
           c == '(' || c == ')' || c == ',';
}

static int normaliser_ligne(const char *texte, Ligne *ligne, bool calcul)
{
    if (!texte || !ligne)
        return 2;
    Ligne resultat = {0};
    size_t reste = strlen(texte), fin = 0, debut = 0;
    /* Réserver la fin de chaîne et, dans un récit, le point final. */
    const size_t limite = sizeof resultat.texte - (calcul ? 1u : 2u);
    mbstate_t lecture = {0}, ecriture = {0};
    bool espace = false, point = false, liaison = false, nombre = false;
    while (reste) {
        wchar_t c;
        size_t lu = mbrtowc(&c, texte, reste, &lecture);
        if (!lu || lu > reste)
            return 2;
        texte += lu;
        reste -= lu;

        if (c == ' ' || c == '\t' || c == 0x00a0 || c == 0x202f) {
            if (liaison)
                return 2;
            espace = fin != 0;
            continue;
        }
        if (point)
            return 2;
        if (c == '.' || (calcul && (c == '?' || c == '!'))) {
            if (!fin || liaison)
                return 2;
            point = true;
            continue;
        }
        if (calcul && c == L'×')
            c = '*';
        if (calcul && (c == L'−' || c == L'—' || c == L'–'))
            c = '-';
        if (calcul && c == L'÷')
            c = '/';
        bool symbole = calcul && operateur(c);
        if (espace || (symbole && fin)) {
            if (fin == limite)
                return 2;
            resultat.texte[fin++] = ' ';
            debut = fin;
            espace = false;
        }
        if (symbole) {
            if (liaison || fin == limite)
                return 2;
            resultat.texte[fin++] = (char)c;
            espace = true;
            continue;
        }

        if (c == 0x2019 || c == 0x02bc)
            c = '\'';
        bool chiffre = c >= '0' && c <= '9';
        if (fin == debut)
            nombre = chiffre;
        if (nombre) {
            if (!chiffre || fin - debut >= 4 || (fin > debut && resultat.texte[debut] == '0'))
                return 2;
        } else if (c == '-' || c == '\'') {
            /* Un tiret ou une apostrophe doit relier deux lettres. */
            if (fin == debut || liaison)
                return 2;
            liaison = true;
        } else {
            if (!lettre(c))
                return 2;
            c = (wchar_t)towlower((wint_t)c);
            liaison = false;
        }

        char octets[MB_LEN_MAX];
        size_t taille = wcrtomb(octets, c, &ecriture);
        if (taille == (size_t)-1 || fin + taille > limite)
            return 2;
        memcpy(resultat.texte + fin, octets, taille);
        fin += taille;
    }
    if (!fin || liaison || (!calcul && !point))
        return 2;
    if (!calcul)
        resultat.texte[fin] = '.';
    *ligne = resultat;
    return 0;
}

int normaliser(const char *texte, Ligne *ligne)
{
    return normaliser_ligne(texte, ligne, false);
}

int normaliser_calcul(const char *texte, Ligne *ligne)
{
    return normaliser_ligne(texte, ligne, true);
}

/* Comparer des mots entiers, sans reconnaître un préfixe de mot. */
static bool commence(const char *texte, const char *const debuts[])
{
    for (size_t i = 0; debuts[i]; ++i) {
        size_t n = strlen(debuts[i]);
        if (!strncmp(texte, debuts[i], n) && (!texte[n] || texte[n] == ' '))
            return true;
    }
    return false;
}

static void choisir_mode(const char *texte, Recit *r, const Banque *b, const char *phrase)
{
    static const char *const problemes[] = {
        "у мене", "в мене", "я маю", "я мав", "я мала", "на столі", NULL
    };
    /* Une règle de début ajoutée au fichier TSV suffit pour ouvrir un récit. */
    Ligne premiere;
    Evenement e;
    if (b && !normaliser(phrase, &premiere)) {
        int code = interpreter(b, &premiere, UK, &e, false);
        if (code == 3 || (!code && e.action == DEBUT))
            return;
    }
    static const char *const recits[] = {"засвітив", "кількість", NULL};
    if (commence(texte, recits))
        return;
    /* Les actions de comptage par lots ont leur propre grammaire.
       Pour le reste, la présence de plusieurs phrases distingue le problème
       du calcul direct, y compris si le premier mot est un nombre. */
    r->calcul = true;
    r->probleme = commence(texte, problemes);
}

static bool entete_datee(const char *texte)
{
    const char prefixe[] = "# Author : Dmytro Shytyi , date ";
    if (strncmp(texte, prefixe, sizeof prefixe - 1))
        return false;
    const char *date = texte + sizeof prefixe - 1;
    return strlen(date) == 10 && strspn(date, "0123456789") == 2 && date[2] == ':' &&
           strspn(date + 3, "0123456789") == 2 && date[5] == ':' &&
           strspn(date + 6, "0123456789") == 4;
}

static int lire_blocs(FILE *entree, Recit *r, bool original, const Banque *b)
{
    if (!entree || !r)
        return 2;
    Ligne lignes[LANGUES * PHRASES];
    const unsigned blocs = original ? 1 : LANGUES;
    unsigned total = 0, numero = 0;
    *r = (Recit){0};
    for (;;) {
        char texte[LIGNE + 1];
        size_t taille = 0;
        int c;
        ++numero;
        while ((c = fgetc(entree)) != EOF && c != '\n') {
            if (c == 0 || taille == LIGNE) {
                fprintf(stderr, "Ligne %u trop longue ou contenant un octet nul.\n", numero);
                return 2;
            }
            texte[taille++] = (char)c;
        }
        if (ferror(entree))
            return 5;
        if (c == EOF && !taille)
            break;
        if (c == '\n' && taille && texte[taille - 1] == '\r')
            --taille;
        texte[taille] = 0;
        if (numero == 1 && entete_datee(texte))
            continue;
        /* Les paragraphes et les phrases séparées par un saut de ligne
           passent par le même découpage dans les trois langues. */
        char *phrase = texte;
        do {
            char *suite = NULL;
            char *fin = strpbrk(phrase, ".?!");
            if (fin && (fin[1] == ' ' || fin[1] == '\t')) {
                fin[1] = 0;
                suite = fin + 2;
                suite += strspn(suite, " \t");
            }
            if (!total && !normaliser_calcul(phrase, &lignes[0]))
                choisir_mode(lignes[0].texte, r, b, phrase);
            if (total == blocs * PHRASES ||
                normaliser_ligne(phrase, &lignes[total], r->calcul || r->probleme)) {
                fprintf(stderr, "Ligne %u invalide ou limite de %d phrases par langue dépassée.\n",
                        numero, PHRASES);
                return 2;
            }
            ++total;
            phrase = suite;
        } while (phrase && *phrase);
    }
    if (!total || total % blocs) {
        fputs(original ? "Bloc ukrainien vide.\n" :
              "Trois blocs de même taille attendus dans l'ordre UK, FR, EN.\n", stderr);
        return 2;
    }
    r->n = total / blocs;
    if (r->calcul) {
        bool classique = r->probleme;
        /* Une question et les faits peuvent partager une seule phrase. */
        const char *debut = lignes[0].texte;
        bool ensemble = strstr(debut, ", скільки ") ||
            (strstr(debut, "скільки ") && strstr(debut, "якщо ") &&
             (strstr(debut, " у ") || strstr(debut, " в ") || strstr(debut, " на ") ||
              strstr(debut, " має ")));
        r->calcul = r->n == 1 && !ensemble;
        r->probleme = !r->calcul;
        r->inventaire = r->probleme && !classique;
        /* Un même premier mot peut annoncer un récit simple ou un inventaire.
           Seule la grammaire détaillée des récits simples impose un objet fixe. */
        if (classique && r->probleme) {
            const char *s = lignes[0].texte;
            if (!strstr(s, " яблук") && !strstr(s, " книг") && !strstr(s, " книж"))
                r->inventaire = true;
            for (unsigned i = 0; i < r->n; ++i) {
                s = lignes[i].texte;
                static const char *const lieu[] = {"у", "в", "на столі", NULL};
                bool autre = i && i + 1 < r->n && !strstr(s, " мене забрали ") &&
                    (commence(s, lieu) || strstr(s, " має "));
                if (autre || strchr(s, ',') || strstr(s, " і ") || strstr(s, " та ") ||
                    strstr(s, " разом") || strstr(s, " усього") || strstr(s, " загалом"))
                    r->inventaire = true;
            }
        }
    }
    for (unsigned langue = 0; langue < blocs; ++langue)
        memcpy(r->phrases[langue], lignes + langue * r->n, r->n * sizeof(Ligne));
    return 0;
}

int lire_recit(FILE *entree, Recit *r, const Banque *b)
{
    return lire_blocs(entree, r, false, b);
}

int lire_original(FILE *entree, Recit *r)
{
    return lire_blocs(entree, r, true, NULL);
}

int verifier_mots(const Recit *r, const char *chemin, bool trace,
                  const Contrainte *contraintes, unsigned n)
{
    if (!r || !r->n || r->n > PHRASES || !chemin || n > TRAITS || (n && !contraintes))
        return 2;

    /* Ne conserver qu'un exemplaire de chaque forme du bloc ukrainien.
       La copie permet de séparer les mots sans modifier les phrases. */
    Ligne lignes[PHRASES];
    const char *formes[4096] = {0};
    size_t total = 0;
    for (unsigned i = 0; i < r->n; ++i) {
        lignes[i] = r->phrases[UK][i];
        if (!memchr(lignes[i].texte, 0, LONGUEUR))
            return 2;
        char *suite = NULL;
        for (char *s = strtok_r(lignes[i].texte, " .", &suite); s; s = strtok_r(NULL, " .", &suite)) {
            size_t j = 0;
            while (j < total && strcmp(formes[j], s))
                ++j;
            if (j < total)
                continue;
            if (total == sizeof formes / sizeof formes[0]) {
                fputs("Trop de formes distinctes pour l'index VESUM.\n", stderr);
                return 2;
            }
            formes[total++] = s;
        }
    }

    if (!total)
        return 2;
    Morpho *dico = vesum_load(chemin, formes, total);
    if (!dico) {
        perror("VESUM 6.8.6 obligatoire. Vérifier le fichier ou lancer make vesum");
        return 5;
    }
    int code = 0;
    for (size_t i = 0; i < total && !code; ++i) {
        const char *mot = formes[i];
        if ((mot[0] >= '0' && mot[0] <= '9') ||
            ((r->calcul || r->probleme) && !mot[1] && operateur((unsigned char)mot[0])))
            continue;
        /* Les noms de l'inventaire sont filtrés ensuite par leur cas et leur
           nombre dans l'index issu de la même version vérifiée de VESUM. */
        if (r->inventaire && nom_vesum(mot, 0, NULL))
            continue;
        size_t lectures = morpho_count(dico, mot, NULL, NULL);
        if (trace)
            fprintf(stderr, "  UK  %s  %zu analyse%s VESUM\n",
                    mot, lectures, lectures == 1 ? "" : "s");
        if (!lectures) {
            fprintf(stderr, "Forme absente de VESUM, %s.\n", mot);
            code = 2;
            break;
        }
        bool filtre = false;
        for (unsigned j = 0; j < n; ++j) {
            const Contrainte *c = &contraintes[j];
            if (strcmp(c->forme, mot))
                continue;
            filtre = true;
            if (morpho_count(dico, mot, c->lemme, c->traits) != 1) {
                fprintf(stderr, "Analyse unique attendue pour %s, lemme %s, traits %s.\n",
                        mot, c->lemme, c->traits);
                code = 2;
                break;
            }
        }
        if (!filtre && lectures != 1) {
            fprintf(stderr, "Analyse ambiguë pour %s. Ajouter un trait.\n", mot);
            code = 2;
        }
    }
    morpho_free(dico);
    return code;
}

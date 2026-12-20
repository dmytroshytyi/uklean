/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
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

int normaliser(const char *texte, Ligne *ligne)
{
    if (!texte || !ligne)
        return 2;
    Ligne resultat = {0};
    size_t reste = strlen(texte), fin = 0, debut = 0;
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
        if (c == '.') {
            if (!fin || liaison)
                return 2;
            point = true;
            continue;
        }
        if (espace) {
            resultat.texte[fin++] = ' ';
            debut = fin;
            espace = false;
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
        /* Réserver deux octets pour le point et la fin de chaîne. */
        if (taille == (size_t)-1 || fin + taille > sizeof resultat.texte - 2)
            return 2;
        memcpy(resultat.texte + fin, octets, taille);
        fin += taille;
    }
    if (!point)
        return 2;
    resultat.texte[fin] = '.';
    *ligne = resultat;
    return 0;
}

int lire_recit(FILE *entree, Recit *r)
{
    if (!entree || !r)
        return 2;
    Ligne lignes[LANGUES * PHRASES];
    unsigned total = 0, numero = 0;
    r->n = 0;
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
        if (numero == 1 && !strcmp(texte, ENTETE_TEXTE))
            continue;
        if (total == LANGUES * PHRASES || normaliser(texte, &lignes[total])) {
            fprintf(stderr, "Ligne %u invalide ou limite de %d phrases par langue dépassée.\n",
                    numero, PHRASES);
            return 2;
        }
        ++total;
    }
    if (!total || total % LANGUES) {
        fputs("Trois blocs de même taille attendus dans l'ordre UK, FR, EN.\n", stderr);
        return 2;
    }
    r->n = total / LANGUES;
    for (unsigned langue = 0; langue < LANGUES; ++langue)
        memcpy(r->phrases[langue], lignes + langue * r->n, r->n * sizeof(Ligne));
    return 0;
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
        if (mot[0] >= '0' && mot[0] <= '9')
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

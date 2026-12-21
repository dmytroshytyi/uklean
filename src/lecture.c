/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "entete.h"
#include "langue.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* La locale C.UTF-8 est choisie par le programme, sans dépendre de l'appelant. */
bool decouper_phrase(const char *s, size_t taille, Phrase *p)
{
    size_t longueur = 0;
    mbstate_t lecture = {0}, ecriture = {0};
    p->n = 0;
    while (taille) {
        wchar_t c;
        size_t lu = mbrtowc(&c, s, taille, &lecture);
        if (!lu || lu > taille)
            return false;
        s += lu;
        taille -= lu;
        if (c == ' ' || c == '\t') {
            longueur = 0;
            continue;
        }
        /* Seuls les identifiants isolés ont une casse stricte.
           Le Y de EVERY appartient à un mot. */
        if (!longueur && (c == 'X' || c == 'Y' || c == 'Z') &&
            (!taille || strchr(" \t,.", *s)))
            return false;
        bool ponctuation = c == ',' || c == '.';
        if (!ponctuation && !((c >= '0' && c <= '9') ||
              (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= L'А' && c <= L'я') || wcschr(L"ІіЇїЄєҐґàÀéÉâÂêÊ", c)))
            return false;
        if (!longueur || ponctuation) {
            if (p->n == MOTS)
                return false;
            p->n++;
            longueur = 0;
        }
        char octets[MB_LEN_MAX];
        size_t n = wcrtomb(octets, (wchar_t)towlower((wint_t)c), &ecriture);
        if (n >= OCTETS - longueur)
            return false;
        char *mot = p->texte[p->n - 1];
        memcpy(mot + longueur, octets, n);
        longueur += n;
        mot[longueur] = 0;
        if (ponctuation)
            longueur = 0;
    }
    return p->n != 0;
}

int lire(FILE *entree, Phrase phrases[LANGUES])
{
    bool entete = false;
    for (size_t i = 0; i < LANGUES;) {
        char ligne[LIGNE];
        size_t n = 0;
        int c;
        while ((c = fgetc(entree)) != EOF && c != '\n') {
            if (n == sizeof ligne) {
                fprintf(stderr, "Ligne %zu de plus de %d octets.\n", i + 1, LIGNE);
                return 2;
            }
            ligne[n++] = (char)c;
        }
        if (c == '\n' && n && ligne[n - 1] == '\r')
            --n;
        if (!i && !entete && n == sizeof ENTETE_TEXTE - 1 &&
            !memcmp(ligne, ENTETE_TEXTE, n)) {
            entete = true;
            continue;
        }
        if (!decouper_phrase(ligne, n, &phrases[i])) {
            fprintf(stderr, "Ligne %zu vide, trop longue ou caractère interdit.\n", i + 1);
            return 2;
        }
        memcpy(phrases[i].original, ligne, n);
        phrases[i].original[n] = 0;
        ++i;
    }
    if (fgetc(entree) != EOF || ferror(entree)) {
        fputs("Trois lignes attendues dans l'ordre UK, FR, EN.\n", stderr);
        return 2;
    }
    return 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "numeraux.h"
#include "semantique.h"
#include <string.h>

/* Les unités 1 et 2 ont plusieurs formes selon le nom qui les suit. */
static unsigned composant(const char *mot)
{
    static const struct { const char *mot; unsigned valeur; } table[] = {
        {"один", 1}, {"одна", 1}, {"одну", 1}, {"одне", 1}, {"одно", 1},
        {"два", 2}, {"дві", 2}, {"три", 3}, {"чотири", 4}, {"п'ять", 5},
        {"шість", 6}, {"сім", 7}, {"вісім", 8}, {"дев'ять", 9},
        {"десять", 10}, {"одинадцять", 11}, {"дванадцять", 12},
        {"тринадцять", 13}, {"чотирнадцять", 14}, {"п'ятнадцять", 15},
        {"шістнадцять", 16}, {"сімнадцять", 17}, {"вісімнадцять", 18},
        {"дев'ятнадцять", 19}, {"двадцять", 20}, {"тридцять", 30},
        {"сорок", 40}, {"п'ятдесят", 50}, {"шістдесят", 60},
        {"сімдесят", 70}, {"вісімдесят", 80}, {"дев'яносто", 90},
        {"сто", 100}, {"двісті", 200}, {"триста", 300}, {"чотириста", 400},
        {"п'ятсот", 500}, {"шістсот", 600}, {"сімсот", 700}, {"вісімсот", 800},
        {"дев'ятсот", 900}
    };
    for (size_t i = 0; i < sizeof table / sizeof *table; ++i)
        if (!strcmp(mot, table[i].mot))
            return table[i].valeur;
    return 0;
}

/* Le nom тисяча est féminin. Son pluriel change à partir de cinq. */
static unsigned milliers(const char *a, const char *b)
{
    if ((!strcmp(a, "одна") && !strcmp(b, "тисяча")) ||
        (!strcmp(a, "одну") && !strcmp(b, "тисячу")))
        return 1;
    unsigned v = composant(a);
    if ((v == 3 || v == 4 || !strcmp(a, "дві")) && !strcmp(b, "тисячі"))
        return v;
    return v >= 5 && v <= 9 && !strcmp(b, "тисяч") ? v : 0;
}

unsigned lire_numeral(const char *const *mots, unsigned n, unsigned *valeur)
{
    if (!mots || !n || !mots[0] || !valeur)
        return 0;
    const char *mot = mots[0];
    unsigned total = 0, i = 0;
    if (*mot >= '0' && *mot <= '9') {
        if (*mot == '0' && mot[1])
            return 0;
        for (; mot[i]; ++i) {
            if (i == 4 || mot[i] < '0' || mot[i] > '9')
                return 0;
            total = total * 10 + (unsigned)(mot[i] - '0');
        }
        *valeur = total;
        return 1;
    }
    if (!strcmp(mot, "нуль")) {
        *valeur = 0;
        return 1;
    }
    if (!strcmp(mot, "тисяча") || !strcmp(mot, "тисячу")) {
        total = 1000;
        i = 1;
    } else if (n >= 2 && mots[1]) {
        total = 1000 * milliers(mot, mots[1]);
        if (total)
            i = 2;
    }

    /* Une centaine, puis une dizaine et une unité au plus.
       Les nombres de dix à dix-neuf terminent le cardinal. */
    unsigned limite = 1000;
    while (i < n && mots[i]) {
        unsigned v = composant(mots[i]);
        if (!v || v >= limite)
            break;
        total += v;
        ++i;
        if (v < 20)
            break;
        limite = v >= 100 ? 100 : 10;
    }
    if (i)
        *valeur = total;
    return i;
}

/* Lire un nombre sans imposer de découpage particulier à l'appelant. */
unsigned prefixe_numeral(const char *texte, unsigned *valeur)
{
    char copie[LONGUEUR], *suite = NULL;
    const char *mots[5];
    unsigned n = 0;
    if (strlen(texte) >= sizeof copie)
        return 0;
    strcpy(copie, texte);
    for (char *s = strtok_r(copie, " ", &suite); s && n < 5; s = strtok_r(NULL, " ", &suite))
        mots[n++] = s;
    unsigned lus = lire_numeral(mots, n, valeur);
    if (!lus)
        return 0;
    unsigned k = (unsigned)(mots[lus - 1] - copie + strlen(mots[lus - 1]));
    return k + (texte[k] == ' ');
}

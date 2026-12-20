/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "lexique.h"
#include <string.h>

/* Les deux arguments sont des naturels. Le premier est toujours au nominatif.
   La valence fixe la place de la préposition et le cas du second argument. */
typedef struct {
    Role predicat, preposition, cas;
    Relation affirmation, negation;
} Valence;

static const Valence valences[] = {
    {EGAL, ROLES, DAT, EQ, NE},
    {INFERIEUR, ZA, ACC, LT, GE}, {INFERIEUR, VID, GEN, LT, GE},
    {SUPERIEUR, ZA, ACC, GT, LE}, {SUPERIEUR, VID, GEN, GT, LE}
};

typedef struct {
    const Phrase *p;
    const Lexique *lexique;
    size_t pos;
    const char *choix[MOTS];
} Analyse;

static bool prendre(Analyse *a, Role role)
{
    if (a->pos >= a->p->n)
        return false;
    const char *traits = a->lexique->mots[a->pos].traits[role];
    if (!traits)
        return false;
    a->choix[a->pos++] = traits;
    return true;
}

static bool ponctuation(Analyse *a, const char *s)
{
    if (a->pos >= a->p->n || strcmp(a->p->texte[a->pos], s))
        return false;
    ++a->pos;
    return true;
}

static bool atome(Analyse *a, Role cas, unsigned *valeur)
{
    static const Role adjectif[] = {ADJ_NOM, ADJ_ACC, ADJ_GEN, ADJ_DAT};
    /* L'adjectif éventuel partage le genre, le nombre et le cas du nom. */
    prendre(a, adjectif[cas]);
    if (!prendre(a, cas) || a->pos >= a->p->n ||
        !lire_valeur(a->p->texte[a->pos], valeur))
        return false;
    ++a->pos;
    return true;
}

static bool terme(Analyse *a, Role cas, Terme *t)
{
    if (!atome(a, cas, &t->a))
        return false;
    t->somme = prendre(a, PLUS);
    return !t->somme || atome(a, cas, &t->b);
}

static bool complement(Analyse *a, const Valence *v, Terme *t)
{
    if (v->preposition != ROLES && !prendre(a, v->preposition))
        return false;
    return terme(a, v->cas, t);
}

static bool essai(Analyse *a, const Valence *v, bool inverse, Fait *f)
{
    if (inverse ? !complement(a, v, &f->droite) : !terme(a, NOM, &f->gauche))
        return false;
    bool negatif = prendre(a, NON);
    if (!prendre(a, v->predicat))
        return false;
    f->relation = negatif ? v->negation : v->affirmation;
    return inverse ? terme(a, NOM, &f->gauche) : complement(a, v, &f->droite);
}

/* Chaque essai dispose de sa propre position. Une seconde lecture complète
   interdit de choisir arbitrairement la première. */
static bool fait(Analyse *a, Fait *f)
{
    Analyse retenue = *a;
    bool trouve = false;
    for (size_t i = 0; i < sizeof valences / sizeof *valences; ++i) {
        for (int inverse = 0; inverse <= 1; ++inverse) {
            Analyse copie = *a;
            Fait candidat = {0};
            if (!essai(&copie, &valences[i], inverse != 0, &candidat))
                continue;
            if (trouve) {
                fputs("Ambiguïté entre deux structures ukrainiennes.\n", stderr);
                return false;
            }
            trouve = true;
            retenue = copie;
            *f = candidat;
        }
    }
    *a = retenue;
    return trouve;
}

int analyser_uk(const Phrase *p, const Lexique *lexique, Regle *r, bool trace)
{
    if (!lexique || !lexique->n)
        return 2;
    Analyse a = {.p = p, .lexique = lexique};
    *r = (Regle){0};
    if (prendre(&a, SI)) {
        do {
            if (r->n == HYP || !fait(&a, &r->si[r->n]))
                goto erreur;
            ++r->n;
        } while (prendre(&a, ET));
        if (!ponctuation(&a, ",") || !prendre(&a, ALORS))
            goto erreur;
    }
    if (!fait(&a, &r->alors) || !ponctuation(&a, ".") || a.pos != p->n)
        goto erreur;
    if (trace)
        for (size_t i = 0; i < p->n; ++i)
            if (a.choix[i])
                fprintf(stderr, "  UK %zu  %s  %s\n", i + 1, p->texte[i], a.choix[i]);
    return 0;
erreur:
    fprintf(stderr, "UK, construction refusée au mot %zu. Vérifier la valence et l'accord.\n",
            a.pos + 1);
    return 2;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "ancrage.h"
#include <string.h>

/* Chaque ligne nomme une classe sans lui attribuer de propriété.
   Le qualificatif distingue les deux paradigmes de замок dans VESUM. */
typedef struct {
    const char *nom, *lemme, *genre, *qualificatif, *sens;
    const char *fr, *article_fr, *en, *article_en;
} Classe;

static const Classe registre[] = {
    {"serrure", "замок", "m", "дверний", ":xp1", "serrure de porte", "une", "door lock", "a"},
    {"chateau", "замок", "m", "феодальний", ":xp2", "château féodal", "un", "feudal castle", "a"},
    {"mecanisme", "механізм", "m", NULL, "", "mécanisme", "un", "mechanism", "a"},
    {"batiment", "будівля", "f", NULL, "", "bâtiment", "un", "building", "a"},
    {"construction", "споруда", "f", NULL, "", "construction", "une", "structure", "a"},
    {"poisson", "риба", "f", NULL, "", "poisson", "un", "fish", "a"},
    {"animal", "тварина", "f", NULL, "", "animal", "un", "animal", "an"},
    {"vivant", "істота", "f", NULL, "", "être vivant", "un", "living being", "a"},
    {"paquet", "пакет", "m", NULL, "", "paquet", "un", "packet", "a"},
    {"message", "повідомлення", "n", NULL, "", "message", "un", "message", "a"},
    {"instrument", "прилад", "m", NULL, "", "instrument", "un", "instrument", "an"},
    {"appareil", "пристрій", "m", NULL, "", "appareil", "un", "device", "a"},
    {"objet", "предмет", "m", NULL, "", "objet", "un", "object", "an"}
};
enum { CLASSES = sizeof registre / sizeof *registre };

typedef struct {
    const Phrase *p;
    size_t i, langue;
    const Morpho *dico;
    bool trace;
} Lecture;

static bool prendre(Lecture *l, const char *expression)
{
    size_t i = l->i;
    while (*expression) {
        size_t n = strcspn(expression, " ");
        if (i == l->p->n || strlen(l->p->texte[i]) != n ||
            memcmp(expression, l->p->texte[i], n)) return false;
        ++i;
        expression += n;
        if (*expression) ++expression;
    }
    l->i = i;
    return true;
}

/* Un seul candidat du dictionnaire doit satisfaire le lemme et les traits. */
static bool flechi(Lecture *l, const char *lemme, const char *traits)
{
    if (l->i >= l->p->n) return false;
    const char *forme = l->p->texte[l->i];
    if (morpho_count(l->dico, forme, lemme, traits) != 1) return false;
    if (l->trace) {
        const char *racine, *tags;
        size_t j = 0;
        do {
            if (!morpho_candidat(l->dico, forme, traits, j++, &racine, &tags))
                return false;
        } while (strcmp(lemme, racine));
        fprintf(stderr, "  UK %zu  %s  %s  %zu analyses VESUM\n  UK %zu  %s  %s\n",
                l->i + 1, forme, lemme, morpho_count(l->dico, forme, NULL, NULL),
                l->i + 1, forme, tags);
    }
    ++l->i;
    return true;
}

static bool groupe(Lecture *l, const Classe *c, bool sujet)
{
    if (l->langue == FR)
        return prendre(l, sujet ? "chaque" : c->article_fr) && prendre(l, c->fr);
    if (l->langue == EN)
        return prendre(l, sujet ? "every" : c->article_en) && prendre(l, c->en);

    const char *cas = sujet ? "v_naz" : "v_oru";
    char traits[32];
    snprintf(traits, sizeof traits, "adj:%s:%s", c->genre, cas);
    if (sujet && !flechi(l, "кожний", traits)) return false;
    if (c->qualificatif && !flechi(l, c->qualificatif, traits)) return false;
    snprintf(traits, sizeof traits, "noun:%s:%s%s", c->genre, cas, c->sens);
    return flechi(l, c->lemme, traits);
}

static bool classe(Lecture *l, bool sujet, size_t *indice)
{
    size_t choix = CLASSES;
    for (size_t i = 0; i < CLASSES; ++i) {
        Lecture essai = *l;
        essai.trace = false;
        if (!groupe(&essai, &registre[i], sujet)) continue;
        if (choix != CLASSES) {
            fputs("Plusieurs classes correspondent au même groupe.\n", stderr);
            return false;
        }
        choix = i;
    }
    if (choix == CLASSES) {
        size_t nom = l->i + (sujet ? 1 : 0);
        if (l->langue == UK && nom < l->p->n &&
            morpho_count(l->dico, l->p->texte[nom], "замок", "noun") > 1)
            fputs("Deux sens de замок. Préciser дверний ou феодальний.\n", stderr);
        else
            fprintf(stderr, "Classe inconnue ou accord incorrect au mot %zu.\n", l->i + 1);
        return false;
    }
    *indice = choix;
    return groupe(l, &registre[choix], sujet);
}

static bool inclusion(Lecture *l, Inclusion *a)
{
    /* L'instrumental en tête conserve son rôle d'attribut. */
    bool inverse = l->langue == UK && l->i < l->p->n &&
        !morpho_count(l->dico, l->p->texte[l->i], "кожний", "adj");
    a->inverse = inverse;
    if (!classe(l, !inverse, inverse ? &a->attribut : &a->sujet)) return false;
    if (l->langue == UK) {
        if (!flechi(l, "бути", "verb:pres:s:3")) return false;
    } else if (!prendre(l, l->langue == FR ? "est" : "is")) return false;
    return classe(l, inverse, inverse ? &a->sujet : &a->attribut);
}

int lire_inclusions(const Phrase *p, size_t langue, const Morpho *dico,
                    bool trace, Inclusions *regle)
{
    static const char *const liens[LANGUES][3] = {
        {"якщо", "і", "то"}, {"si", "et", "alors"}, {"if", "and", "then"}
    };
    if (langue >= LANGUES || (langue == UK && !vesum_valide(dico))) return 5;
    Lecture l = {p, 0, langue, dico, trace};
    for (size_t i = 0; i < 3; ++i) {
        if (i == 2 && !prendre(&l, ",")) return 2;
        const char *mot = liens[langue][i];
        if (langue == UK) {
            if (!flechi(&l, mot, i == 1 ? "conj:coord" : "conj:subord")) return 2;
        } else if (!prendre(&l, mot)) return 2;
        if (!inclusion(&l, &regle->lien[i])) return 3;
    }
    return prendre(&l, ".") && l.i == p->n ? 0 : 2;
}

/* Le lecteur exclut les caractères de contrôle et les guillemets.
   Protéger aussi les délimiteurs si l'alphabet est étendu. */
static void citer(FILE *f, const char *texte)
{
    fputc('"', f);
    for (const unsigned char *p = (const unsigned char *)texte; *p; ++p) {
        if (*p == '\t') fputs("\\t", f);
        else {
            if (*p == '"' || *p == '\\') fputc('\\', f);
            fputc(*p, f);
        }
    }
    fputc('"', f);
    fputc('\n', f);
}

int prouver_inclusions(FILE *f, const Inclusions r[LANGUES], const Phrase phrases[LANGUES])
{
    static const char *const noms[] = {"uk", "fr", "en"};
    for (size_t i = 0; i < LANGUES; ++i)
        for (size_t j = 0; j < 3; ++j) {
            Inclusion a = r[i].lien[j], b = r[UK].lien[j];
            if (a.sujet >= CLASSES || a.attribut >= CLASSES ||
                a.sujet != b.sujet || a.attribut != b.attribut) {
                fprintf(stderr, "Désaccord sur l'inclusion %zu en %s.\n", j + 1, noms[i]);
                return 3;
            }
        }
    static const unsigned char modele[] = {
#include "ancrage.inc"
    };
    if (fwrite(modele, 1, sizeof modele, f) != sizeof modele) return 5;
    fputs("\nnamespace Ancrage\n\n", f);
    for (size_t i = 0; i < LANGUES; ++i) {
        fprintf(f, "def %s : Regle := (", noms[i]);
        for (size_t j = 0; j < 3; ++j) {
            Inclusion a = r[i].lien[j];
            fprintf(f, "%s(.%s, .%s)", j ? ", " : "", registre[a.sujet].nom,
                    registre[a.attribut].nom);
        }
        fputs(")\n", f);
    }
    static const char *const langues[] = {"UK", "FR", "EN"};
    for (size_t i = 0; i < LANGUES; ++i) {
        fprintf(f, "def source%s := ", langues[i]);
        citer(f, phrases[i].original);
    }
    fprintf(f, "def ordre := (%s, %s, %s)\n\n",
            r[UK].lien[0].inverse ? "true" : "false",
            r[UK].lien[1].inverse ? "true" : "false",
            r[UK].lien[2].inverse ? "true" : "false");
    fputs("set_option maxRecDepth 8192\n"
          "theorem lectureUK : normaliser sourceUK = rendreUK uk ordre := by decide +kernel\n"
          "theorem lectureFR : normaliser sourceFR = rendreFR fr := by decide +kernel\n"
          "theorem lectureEN : normaliser sourceEN = rendreEN en := by decide +kernel\n\n"
          "theorem accord_fr : uk = fr := rfl\n"
          "theorem accord_en : uk = en := rfl\n\n"
          "theorem valide {α : Type} (m : Concept → α → Prop) : sens m uk := by\n"
          "  simp only [sens, uk, inclut]\n"
          "  grind\n\nend Ancrage\n", f);
    return ferror(f) ? 5 : 0;
}

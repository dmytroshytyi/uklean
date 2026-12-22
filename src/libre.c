/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "relations.h"
#include "libre.h"
#include "discours.h"
#include "noms.h"
#include "texte.h"
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Une proposition simple peut suggérer une relation. Les noms et les verbes
   viennent du lexique vérifié. Une proposition plus complexe reste dans
   l'original sans inventer d'arguments ou de faits. */
typedef struct {
    char mots[4][64];
    unsigned n;
    bool ignorer;
} Proposition;

static bool nom(const char *s, char lemme[64], bool sujet)
{
    static const char *const pronoms[] = {"я","ти","він","вона","воно","ми","ви","вони"};
    if (sujet) {
        for (size_t i = 0; i < sizeof pronoms / sizeof pronoms[0]; ++i)
            if (!strcmp(pronoms[i], s)) {
                strcpy(lemme, pronoms[i]);
                return true;
            }
    }
    return nom_vesum(s, 'n', lemme) || nom_vesum(s, 's', lemme) ||
           nom_vesum(s, 'f', lemme);
}

static bool predicat(FILE *f, const Proposition *p, unsigned numero)
{
    if (p->ignorer || p->n < 2) return false;
    bool negatif = !strcmp(p->mots[1], "не");
    unsigned i = negatif ? 2 : 1;
    bool complement = p->n == i + 2;
    char sujet[64], verbe[64], objet[64];
    if ((!complement && p->n != i + 1) || !nom(p->mots[0], sujet, true) ||
        !nom_vesum(p->mots[i], 'v', verbe) ||
        (complement && !nom(p->mots[i+1], objet, false)))
        return false;
    if (!numero)
        fputs("\nnamespace Lecture\n"
              "-- Lectures proposées, sans axiome. Les arguments sont le sujet,\n"
              "-- le verbe et son complément éventuel, sous forme de lemmes.\n"
              "abbrev Relation := String → String → Option String → Prop\n\n", f);
    fprintf(f, "def phrase_%u (r : Relation) : Prop := %sr \"%s\" \"%s\" ",
            numero + 1, negatif ? "¬ " : "", sujet, verbe);
    if (complement) fprintf(f, "(some \"%s\")\n", objet);
    else fputs("none\n", f);
    return true;
}

static void lectures(FILE *f, const char *s, size_t n)
{
    mbstate_t etat = {0}, encodage = {0};
    Proposition p = {0};
    size_t k = 0;
    unsigned produits = 0;
    /* Borner les annotations sans tronquer le texte restitué. */
    while (produits < 64) {
        wchar_t c = L'.';
        if (n) {
            size_t lu = mbrtowc(&c, s, n, &etat);
            if (!lu || lu > n) break;
            s += lu;
            n -= lu;
        } else if (!k && !p.n) break;
        if (c == 0x2019 || c == 0x02bc) c = 39;
        if (iswalpha((wint_t)c) || c == 39) {
            char octets[16];
            size_t taille = wcrtomb(octets, (wchar_t)towlower((wint_t)c), &encodage);
            if (p.n >= 4 || taille > 4 || k + taille >= 64) p.ignorer = true;
            if (!p.ignorer) {
                memcpy(p.mots[p.n] + k, octets, taille);
                k += taille;
            }
            continue;
        }
        if (k) {
            ++p.n;
            k = 0;
        }
        if (wcschr(L".?!;\n", c)) {
            if (c != L'?' && predicat(f, &p, produits)) ++produits;
            p = (Proposition){0};
        } else if (!iswspace((wint_t)c)) {
            p.ignorer = true;
        }
    }
    if (produits) fputs("\nend Lecture\n", f);
}

/* N'insérer dans les chaînes Lean que des lettres ukrainiennes minuscules
   et des apostrophes. Vérifier la forme et le lemme issu de l'index. */
static bool ukrainien(const char *mot)
{
    mbstate_t etat = {0};
    size_t n = strlen(mot);
    if (!n) return false;
    while (n) {
        wchar_t c;
        size_t lu = mbrtowc(&c, mot, n, &etat);
        if (!lu || lu > n || !wcschr(L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'", c))
            return false;
        n -= lu;
        mot += lu;
    }
    return true;
}

/* Le dictionnaire compact indexe plusieurs rôles pour une même forme.
   Garder chaque couple distinct de lemme et catégorie sans élire de sens. */
static bool annoter(FILE *f, const char *forme, char vus[][64], unsigned n)
{
    if (!ukrainien(forme)) return false;
    for (unsigned i = 0; i < n; ++i)
        if (!strcmp(vus[i], forme)) return false;
    if (!n)
        fputs("\nnamespace Lexique\n"
              "-- Candidats de l'index compact. Une case vide indique un lemme indéterminé.\n"
              "-- n nom, v verbe, j adjectif ou participe, b adverbe, h verbe ambigu, ? hors index.\n", f);
    strcpy(vus[n], forme);
    LectureMot liste[MAX_LECTURES];
    unsigned total = lectures_vesum(forme, liste);
    unsigned ecrits = 0;
    for (unsigned i = 0; i < total; ++i) {
        if (*liste[i].lemme && !ukrainien(liste[i].lemme)) continue;
        fprintf(f, "def mot_%u_%u : String × String × String := (\"%s\", \"%s\", \"%c\")\n",
                n + 1, ++ecrits, forme, liste[i].lemme, liste[i].categorie);
    }
    if (!ecrits)
        fprintf(f, "def mot_%u_1 : String × String × String := (\"%s\", \"\", \"?\")\n",
                n + 1, forme);
    return true;
}

/* Ce parcours est indépendant de la longueur et de la syntaxe des phrases.
   Un mot trop long est écarté en entier, sans analyser son préfixe. */
static void lexique(FILE *f, const char *s, size_t n)
{
    char vus[128][64], forme[64];
    unsigned total = 0;
    size_t k = 0;
    mbstate_t etat = {0};
    while ((n || k) && total < 128) {
        wchar_t c = L' ';
        if (n) {
            size_t lu = mbrtowc(&c, s, n, &etat);
            if (lu > n) break;
            if (!lu) lu = 1;
            s += lu;
            n -= lu;
        }
        if (c == 0x2019 || c == 0x02bc) c = 39;
        if (iswalpha((wint_t)c) || c == 39) {
            if (k == sizeof forme) continue;
            char octets[16];
            mbstate_t sortie = {0};
            size_t taille = wcrtomb(octets, (wchar_t)towlower((wint_t)c), &sortie);
            if (taille >= sizeof forme - k) {
                k = sizeof forme;
                continue;
            }
            memcpy(forme + k, octets, taille);
            k += taille;
        } else {
            if (k && k < sizeof forme) {
                forme[k] = 0;
                if (annoter(f, forme, vus, total)) ++total;
            }
            k = 0;
        }
    }
    if (total) fputs("\nend Lexique\n", f);
}

static int compiler(FILE *sortie, const char *texte, size_t taille, bool compter)
{
    if (!lexique_texte()) return 5;
    int code = produire_texte(sortie, texte, taille, compter);
    if (code) return code;
    lectures(sortie, texte, taille);
    lexique(sortie, texte, taille);
    if (!compter) {
        code = discours(sortie, texte, taille);
        if (code) return code;
        fputs("\n#eval do\n  if !Discours.sature || Discours.statut != Discours.statutPropose then\n    throw (IO.userError \"Désaccord sur la déduction.\")\n  IO.println Discours.statut\n", sortie);
    }
    return ferror(sortie) ? 5 : 0;
}

int compiler_texte(FILE *sortie, const char *texte, size_t taille)
{
    return compiler(sortie, texte, taille, true);
}

int compiler_discours(FILE *sortie, const char *texte, size_t taille)
{
    if (est_relations(texte, taille)) return compiler_relations(sortie, texte, taille);
    return compiler(sortie, texte, taille, false);
}

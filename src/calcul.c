/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "calcul.h"
#include "entete.h"
#include "numeraux.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char *const cardinaux[LANGUES][11] = {
    [UK] = {"нуль", "один", "два", "три", "чотири", "п'ять", "шість", "сім", "вісім", "дев'ять", "десять"},
    [FR] = {"zéro", "un", "deux", "trois", "quatre", "cinq", "six", "sept", "huit", "neuf", "dix"},
    [EN] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten"}
};
static const char *const genitifs[] = {
    "нуля", "одного", "двох", "трьох", "чотирьох", "п'яти", "шести", "семи", "восьми", "дев'яти", "десяти"
};

bool nombre_cardinal(const char *mot, unsigned langue, unsigned *valeur)
{
    size_t n = strlen(mot);
    if (n && n <= 4 && (n == 1 || *mot != '0') && strspn(mot, "0123456789") == n) {
        *valeur = (unsigned)strtoul(mot, NULL, 10);
        return true;
    }
    for (unsigned i = 0; i <= 10; ++i) {
        if (!strcmp(mot, cardinaux[langue][i])) {
            *valeur = i;
            return true;
        }
    }
    return false;
}

typedef struct {
    const char *suite;
    unsigned langue;
    Expression *e;
} Lecture;

static bool prendre(Lecture *l, const char *groupe)
{
    size_t n = strlen(groupe);
    if (strncmp(l->suite, groupe, n) || (l->suite[n] && l->suite[n] != ' '))
        return false;
    l->suite += n;
    if (*l->suite == ' ')
        ++l->suite;
    return true;
}

static int ajouter(Lecture *l, NoeudCalcul noeud)
{
    Expression *e = l->e;
    if (e->n == 2 * PHRASES - 1)
        return -1;
    e->noeuds[e->n] = noeud;
    if (noeud.operation == '-' || noeud.operation == '/')
        e->entier_relatif = true;
    return (int)e->n++;
}

/* Le génitif est attendu après « до » et « від ». */
static int nombre(Lecture *l, bool genitif)
{
    unsigned v;
    if (l->langue == UK && !genitif) {
        unsigned longueur = prefixe_numeral(l->suite, &v);
        if (!longueur)
            return -1;
        l->suite += longueur;
        return ajouter(l, (NoeudCalcul){.nombre = v});
    }
    char mot[OCTETS];
    size_t n = strcspn(l->suite, " ");
    if (!n || n >= sizeof mot)
        return -1;
    memcpy(mot, l->suite, n);
    mot[n] = 0;
    if (genitif && l->langue == UK && (*mot < '0' || *mot > '9')) {
        for (v = 0; v <= 10 && strcmp(mot, genitifs[v]); ++v) {}
        if (v > 10)
            return -1;
    } else if (!nombre_cardinal(mot, l->langue, &v)) {
        return -1;
    }
    prendre(l, mot);
    return ajouter(l, (NoeudCalcul){.nombre = v});
}

static int operation(Lecture *l, char signe, int a, int b)
{
    if (a < 0 || b < 0)
        return -1;
    return ajouter(l, (NoeudCalcul){signe, (unsigned)a, (unsigned)b, 0});
}

static int somme(Lecture *l, unsigned profondeur);

static int facteur(Lecture *l, unsigned profondeur)
{
    if (!prendre(l, "("))
        return nombre(l, false);
    if (profondeur >= 16)
        return -1;
    int a = somme(l, profondeur + 1);
    return prendre(l, ")") ? a : -1;
}

/* Deux niveaux de priorité. Les opérations du même niveau se lisent de gauche à droite. */
static int produit(Lecture *l, unsigned profondeur)
{
    static const char *const fois[] = {"помножити на", "fois", "times"};
    static const char *const sur[] = {"поділити на", "divisé par", "divided by"};
    int a = facteur(l, profondeur);
    while (a >= 0) {
        char signe;
        if (prendre(l, "*") || prendre(l, fois[l->langue]) ||
            (l->langue == UK && prendre(l, "на")) ||
            (l->langue == EN && prendre(l, "multiplied by")))
            signe = '*';
        else if (prendre(l, "/") || prendre(l, sur[l->langue]) ||
                 (l->langue == UK && prendre(l, "розділити на")))
            signe = '/';
        else
            break;
        a = operation(l, signe, a, facteur(l, profondeur));
    }
    return a;
}

static int somme(Lecture *l, unsigned profondeur)
{
    static const char *const plus[] = {"плюс", "plus", "plus"};
    static const char *const moins[] = {"мінус", "moins", "minus"};
    int a = produit(l, profondeur);
    while (a >= 0) {
        char signe;
        if (prendre(l, "+") || prendre(l, plus[l->langue]))
            signe = '+';
        else if (prendre(l, "-") || prendre(l, moins[l->langue]))
            signe = '-';
        else
            break;
        a = operation(l, signe, a, produit(l, profondeur));
    }
    return a;
}

/* Les cadres indiquent les rôles. Dans « відніми 2 від 7 », le premier
   nombre lu est le second opérande. L'arbre construit est celui de 7 - 2. */
typedef struct {
    unsigned langue;
    const char *debut, *lien;
    char signe;
    bool inverse;
} Cadre;

static const Cadre cadres[] = {
    {UK, "до", "додай", '+', false}, {UK, "до", "додати", '+', false},
    {UK, "від", "відніми", '-', false}, {UK, "від", "відняти", '-', false},
    {UK, "додай", "до", '+', true}, {UK, "відніми", "від", '-', true},
    {UK, "додайте", "до", '+', true}, {UK, "додати", "до", '+', true},
    {UK, "додай", "і", '+', false}, {UK, "додайте", "і", '+', false},
    {UK, "додати", "і", '+', false},
    {UK, "помнож", "на", '*', false}, {UK, "поділи", "на", '/', false},
    {UK, "сума", "і", '+', false}, {UK, "суму", "і", '+', false},
    {UK, "різниця", "і", '-', false}, {UK, "різницю", "і", '-', false},
    {UK, "добуток", "і", '*', false}, {UK, "частка", "і", '/', false},
    {UK, "частку", "і", '/', false},
    {FR, "ajoute", "à", '+', true}, {FR, "soustrais", "de", '-', true},
    {FR, "multiplie", "par", '*', false}, {FR, "divise", "par", '/', false},
    {FR, "la somme de", "et", '+', false}, {FR, "le produit de", "et", '*', false},
    {EN, "add", "to", '+', true}, {EN, "subtract", "from", '-', true},
    {EN, "multiply", "by", '*', false}, {EN, "divide", "by", '/', false},
    {EN, "the sum of", "and", '+', false}, {EN, "the product of", "and", '*', false}
};

/* La formule de politesse peut précéder la consigne ou suivre le verbe. */
static void politesse(Lecture *l)
{
    if (l->langue == UK && (prendre(l, ", будь ласка") || prendre(l, "будь ласка")))
        prendre(l, ",");
}

static int phrase(Lecture *l)
{
    static const char *const debuts[LANGUES][18] = {
        [UK] = {"скільки дорівнює", "скільки", "чому дорівнює", "обчисли", "обчисліть",
                "знайди", "яка", "який", "визнач", "визначте", "порахуй", "порахуйте", "знайдіть", NULL},
        [FR] = {"combien font", "combien vaut", "combien fait", "calcule",
                "quelle est", "quel est", NULL},
        [EN] = {"what is", "how much is", "calculate", "find", NULL}
    };
    politesse(l);
    if (l->langue == UK && (prendre(l, "скільки буде") || prendre(l, "що буде") ||
                            prendre(l, "скільки вийде") || prendre(l, "що вийде"))) {
        if (!prendre(l, ", якщо"))
            prendre(l, "якщо");
    } else {
        for (unsigned i = 0; debuts[l->langue][i]; ++i)
            if (prendre(l, debuts[l->langue][i]))
                break;
    }
    politesse(l);
    for (size_t i = 0; i < sizeof cadres / sizeof *cadres; ++i) {
        const Cadre *c = &cadres[i];
        Lecture essai = *l;
        if (l->langue != c->langue || !prendre(&essai, c->debut))
            continue;
        politesse(&essai);
        bool paire = !strcmp(c->lien, "і");
        /* « Додай два і три » emploie les cardinaux, « сума двох і трьох »
           le génitif. */
        bool ajout = !strcmp(c->debut, "додай") || !strcmp(c->debut, "додайте") ||
                     !strcmp(c->debut, "додати");
        bool genitif = paire && !ajout && !prendre(&essai, "чисел");
        unsigned debut = l->e->n;
        int a = nombre(&essai, genitif || !strcmp(c->debut, "до") || !strcmp(c->debut, "від"));
        if (!prendre(&essai, c->lien) && !(paire && (prendre(&essai, "та") || prendre(&essai, "й")))) {
            l->e->n = debut;
            continue;
        }
        int b = nombre(&essai, genitif || c->inverse);
        *l = essai;
        return c->inverse ? operation(l, c->signe, b, a) : operation(l, c->signe, a, b);
    }
    return somme(l, 0);
}

int analyser_calcul(const char *texte, unsigned langue, Expression *e)
{
    Lecture l = {texte, langue, e};
    *e = (Expression){0};
    int racine = phrase(&l);
    static const char *const egalite[] = {"дорівнює", "égale", "equals"};
    /* Un signe égal terminal demande le résultat. Toute valeur qui suit
       le signe reste une affirmation à vérifier. */
    bool signe = prendre(&l, "=");
    if (signe && langue == UK && !*l.suite && racine >= 0 && e->noeuds[racine].operation)
        return 0;
    if (signe || prendre(&l, egalite[langue])) {
        e->affirmation = true;
        if (!nombre_cardinal(l.suite, langue, &e->annonce)) {
            static const char *const datifs[] = {
                "нулю", "одному", "двом", "трьом", "чотирьом", "п'яти", "шести",
                "семи", "восьми", "дев'яти", "десяти"
            };
            if (langue != UK)
                return 2;
            unsigned i = 0;
            while (i <= 10 && strcmp(l.suite, datifs[i]))
                ++i;
            if (i > 10)
                return 2;
            e->annonce = i;
        }
        l.suite += strlen(l.suite);
    }
    if (racine < 0 || *l.suite)
        return 2;
    return 0;
}

static bool identiques(const Expression *a, unsigned i, const Expression *b, unsigned j)
{
    const NoeudCalcul *x = &a->noeuds[i], *y = &b->noeuds[j];
    if (x->operation != y->operation)
        return false;
    if (!x->operation)
        return x->nombre == y->nombre;
    return identiques(a, x->gauche, b, y->gauche) && identiques(a, x->droite, b, y->droite);
}

bool meme_calcul(const Expression *a, const Expression *b)
{
    return a->n && a->n == b->n && a->affirmation == b->affirmation &&
           a->annonce == b->annonce && identiques(a, a->n - 1, b, b->n - 1);
}

/* Chaque entrée et chaque résultat intermédiaire tiennent sur 32 bits signés.
   Le produit de deux de ces valeurs tient donc sur 64 bits. */
int evaluer_calcul(const Expression *e, int *resultat)
{
    int64_t valeurs[2 * PHRASES - 1];
    for (unsigned i = 0; i < e->n; ++i) {
        const NoeudCalcul *n = &e->noeuds[i];
        int64_t a = n->operation ? valeurs[n->gauche] : 0;
        int64_t b = n->operation ? valeurs[n->droite] : 0;
        int64_t v = n->nombre;
        switch (n->operation) {
        case '+': v = a + b; break;
        case '-': v = a - b; break;
        case '*': v = a * b; break;
        case '/':
            if (!b || a % b) {
                fputs("Division par zéro ou quotient non entier.\n", stderr);
                return 3;
            }
            v = a / b;
            break;
        }
        if (v < INT32_MIN || v > INT32_MAX) {
            fputs("Résultat intermédiaire hors limites.\n", stderr);
            return 3;
        }
        valeurs[i] = v;
    }
    *resultat = (int)valeurs[e->n - 1];
    if (e->affirmation && valeurs[e->n - 1] != e->annonce) {
        fputs("Égalité fausse. Vérifier le résultat annoncé.\n", stderr);
        return 3;
    }
    return 0;
}

/* Ne jamais insérer le texte de la saisie dans le code Lean. */
static void ecrire(FILE *f, const Expression *e, unsigned i, bool parenthese)
{
    const NoeudCalcul *n = &e->noeuds[i];
    if (!n->operation) {
        fprintf(f, "%u", n->nombre);
        return;
    }
    if (parenthese) fputc('(', f);
    bool produit_parent = n->operation == '*' || n->operation == '/';
    char gauche = e->noeuds[n->gauche].operation;
    ecrire(f, e, n->gauche, produit_parent && (gauche == '+' || gauche == '-'));
    fprintf(f, " %c ", n->operation);
    char droite = e->noeuds[n->droite].operation;
    ecrire(f, e, n->droite, produit_parent || droite == '+' || droite == '-');
    if (parenthese) fputc(')', f);
}

int proposer_calcul(FILE *f, const Expression *e)
{
    if (e->affirmation) {
        for (unsigned i = FR; i <= EN; ++i) {
            ecrire(f, e, e->n - 1, false);
            fprintf(f, " = %u.\n", e->annonce);
        }
        return ferror(f) ? 5 : 0;
    }
    fputs("Combien font ", f);
    ecrire(f, e, e->n - 1, false);
    fputs(" ?\nWhat is ", f);
    ecrire(f, e, e->n - 1, false);
    fputs("?\n", f);
    return ferror(f) ? 5 : 0;
}

/* Chaque retrait exige une quantité suffisante à cet instant du récit. */
static void etapes(FILE *f, const Probleme *p, const char *type)
{
    fprintf(f, "\n-- Objet du décompte (%s). Une étape par quantité retenue.\n",
            p->objet);
    fprintf(f, "def phrase_1 : %s := %u\n", type, p->quantites[0]);
    for (unsigned i = 1; i < p->n; ++i) {
        if (p->signes[i] == '-')
            fprintf(f, "theorem retrait_%u : %u ≤ phrase_%u := by decide\n",
                    i + 1, p->quantites[i], i);
        fprintf(f, "def phrase_%u := phrase_%u %c %u\n",
                i + 1, i, p->signes[i], p->quantites[i]);
    }
    fprintf(f, "theorem interpretation : phrase_%u = ukrainien := rfl\n", p->n);
}

/* Le proposeur fournit une seule expression dans la langue source. */
void produire_calcul_uk(FILE *f, const Expression *e, int resultat)
{
    fprintf(f, "\nnamespace Calcul\n\ndef ukrainien : %s := ", e->entier_relatif ? "Int" : "Nat");
    ecrire(f, e, e->n - 1, false);
    fprintf(f, "\ntheorem resultat : ukrainien = %d := by decide\nend Calcul\n", resultat);
}

int produire_calcul(FILE *f, const Expression expressions[LANGUES], int resultat,
                    const Probleme *probleme)
{
    static const char *const noms[] = {"ukrainien", "francais", "anglais"};
    const Expression *ref = &expressions[UK];
    const char *type = ref->entier_relatif ? "Int" : "Nat";
    fputs(ENTETE_LEAN "namespace Calcul\n\n", f);
    for (unsigned l = 0; l < LANGUES; ++l) {
        fprintf(f, "def %s : %s := ", noms[l], type);
        ecrire(f, &expressions[l], expressions[l].n - 1, false);
        fputc('\n', f);
    }
    fputs("\ntheorem accord_fr : francais = ukrainien := rfl\n"
          "theorem accord_en : anglais = ukrainien := rfl\n", f);
    if (probleme)
        etapes(f, probleme, type);
    fprintf(f, "theorem resultat : ukrainien = %d := by decide\n\nend Calcul\n\n#eval (", resultat);
    ecrire(f, ref, ref->n - 1, false);
    fprintf(f, " : %s)\n", type);
    return ferror(f) ? 5 : 0;
}

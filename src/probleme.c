/* Author : Dmytro Shytyi , date 20:12:2026 */
#include "probleme.h"
#include "calcul.h"
#include "numeraux.h"
#include <string.h>

/* Une phrase compte un seul objet, dans un seul lieu. */
enum { MOI, TABLE, RECEVOIR, ACHETER, DONNER, RETIRER, MANGER, POSER, PRENDRE };
typedef struct {
    unsigned langue;
    char signe;
    unsigned action;
    const char *debut;
} Formule;

static const Formule formules[] = {
    {UK, '=', MOI, "у мене"}, {UK, '=', MOI, "в мене"},
    {UK, '=', MOI, "я маю"}, {UK, '=', MOI, "я мав"}, {UK, '=', MOI, "я мала"},
    {UK, '+', RECEVOIR, "мені дали"}, {UK, '+', RECEVOIR, "мені подарували"},
    {UK, '+', RECEVOIR, "я отримав"}, {UK, '+', RECEVOIR, "я отримала"},
    {UK, '+', ACHETER, "я купив"}, {UK, '+', ACHETER, "я купила"},
    {UK, '-', RETIRER, "у мене забрали"}, {UK, '-', RETIRER, "в мене забрали"},
    {UK, '-', DONNER, "я віддав"}, {UK, '-', DONNER, "я віддала"},
    {UK, '-', MANGER, "я з'їв"}, {UK, '-', MANGER, "я з'їла"},
    {UK, '=', TABLE, "на столі"},
    {UK, '+', POSER, "на стіл поклали"}, {UK, '+', POSER, "на стіл додали"},
    {UK, '-', PRENDRE, "зі столу взяли"}, {UK, '-', PRENDRE, "зі столу забрали"},
    {UK, '-', PRENDRE, "зі столу я забрав"}, {UK, '-', PRENDRE, "зі столу я забрала"},

    {FR, '=', MOI, "j'ai"}, {FR, '=', MOI, "j'avais"},
    {FR, '+', RECEVOIR, "on m'a donné"}, {FR, '+', RECEVOIR, "j'ai reçu"},
    {FR, '+', ACHETER, "j'ai acheté"}, {FR, '+', RECEVOIR, "on m'en a donné"},
    {FR, '-', DONNER, "j'ai donné"}, {FR, '-', RETIRER, "on m'a pris"},
    {FR, '-', MANGER, "j'ai mangé"},
    {FR, '=', TABLE, "il y avait"}, {FR, '=', TABLE, "il y a"},
    {FR, '+', POSER, "on a ajouté"}, {FR, '+', POSER, "on a posé"},
    {FR, '-', PRENDRE, "on a retiré"}, {FR, '-', PRENDRE, "on a pris"},

    {EN, '=', MOI, "i have"}, {EN, '=', MOI, "i had"},
    {EN, '+', RECEVOIR, "i received"}, {EN, '+', RECEVOIR, "i was given"},
    {EN, '+', RECEVOIR, "i got"}, {EN, '+', ACHETER, "i bought"},
    {EN, '-', DONNER, "i gave away"}, {EN, '-', DONNER, "i gave"},
    {EN, '-', MANGER, "i ate"}, {EN, '-', RETIRER, "someone took"},
    {EN, '=', TABLE, "there were"}, {EN, '=', TABLE, "there was"},
    {EN, '=', TABLE, "there are"}, {EN, '=', TABLE, "there is"},
    {EN, '+', POSER, "someone added"}, {EN, '-', PRENDRE, "someone removed"}
};

/* Accepter seulement un segment entier, jamais le début d'un mot. */
static bool prendre(const char **texte, const char *segment)
{
    size_t n = strlen(segment);
    if (strncmp(*texte, segment, n) || ((*texte)[n] && (*texte)[n] != ' '))
        return false;
    *texte += n;
    if (**texte == ' ')
        ++*texte;
    return true;
}

static const Formule *prefixe(const char **s, unsigned langue, bool initial)
{
    for (size_t i = 0; i < sizeof formules / sizeof *formules; ++i) {
        const Formule *f = &formules[i];
        if (f->langue == langue && (f->signe == '=') == initial && prendre(s, f->debut))
            return f;
    }
    return NULL;
}

typedef struct {
    const char *objet, *singulier, *accusatif, *petit, *pluriel;
} Nom;

/* Pour l'ukrainien, la dernière dizaine décide entre 2, 12 et 22. */
static const Nom noms[LANGUES][3] = {
    [UK] = {{"pomme", "яблуко", "яблуко", "яблука", "яблук"},
            {"livre", "книга", "книгу", "книги", "книг"},
            {"livre", "книжка", "книжку", "книжки", "книжок"}},
    [FR] = {{"pomme", "pomme", NULL, NULL, "pommes"},
            {"livre", "livre", NULL, NULL, "livres"}},
    [EN] = {{"pomme", "apple", NULL, NULL, "apples"},
            {"livre", "book", NULL, NULL, "books"}}
};

static const char *forme(const Nom *nom, unsigned langue, unsigned n, bool accusatif)
{
    if (langue != UK)
        return n == 1 || (langue == FR && !n) ? nom->singulier : nom->pluriel;
    if (n % 100 >= 11 && n % 100 <= 14)
        return nom->pluriel;
    if (n % 10 == 1)
        return accusatif ? nom->accusatif : nom->singulier;
    return n % 10 >= 2 && n % 10 <= 4 ? nom->petit : nom->pluriel;
}

static bool cardinal(const char *mot, unsigned langue, unsigned *n)
{
    if (langue == UK && (!strcmp(mot, "одне") || !strcmp(mot, "одна") || !strcmp(mot, "одну")))
        *n = 1;
    else if (langue == UK && !strcmp(mot, "дві"))
        *n = 2;
    else if (langue == FR && !strcmp(mot, "une"))
        *n = 1;
    else
        return nombre_cardinal(mot, langue, n);
    return true;
}

static bool accord(const char *mot, unsigned langue, unsigned n, bool pomme, bool accusatif)
{
    if (*mot >= '0' && *mot <= '9')
        return true;
    if (langue == UK && n == 1)
        return !strcmp(mot, pomme ? "одне" : accusatif ? "одну" : "одна");
    if (langue == UK && n == 2)
        return !strcmp(mot, pomme ? "два" : "дві");
    if (langue == FR && n == 1)
        return !strcmp(mot, pomme ? "une" : "un");
    return true;
}

static int erreur(unsigned code, unsigned langue, unsigned i, const char *raison)
{
    static const char *const langues[] = {"UK", "FR", "EN"};
    fprintf(stderr, "%s, phrase %u. %s\n", langues[langue], i + 1, raison);
    return (int)code;
}

static int mouvement(const char *s, unsigned langue, unsigned i, Probleme *p)
{
    const Formule *f = prefixe(&s, langue, i == 0);
    if (!f)
        return erreur(2, langue, i, i ? "Action inconnue." : "Situation initiale attendue.");
    p->actions[i] = f->action;
    bool table = f->action == TABLE || f->action == POSER || f->action == PRENDRE;
    if (!i) {
        p->table = table;
        p->present = !strcmp(f->debut, "я маю") || !strcmp(f->debut, "j'ai") ||
                     !strcmp(f->debut, "il y a") || !strcmp(f->debut, "i have") ||
                     !strcmp(f->debut, "there is") || !strcmp(f->debut, "there are");
    }
    if (p->table != table)
        return erreur(3, langue, i, "Changement de lieu ou de propriétaire.");
    if (f->action == MANGER && strcmp(p->objet, "pomme"))
        return erreur(3, langue, i, "Cet objet ne peut pas être mangé.");

    bool accusatif = i || !strncmp(f->debut, "я ", strlen("я "));
    bool feminin = false, pluriel = false;
    if (langue == UK && !accusatif) {
        feminin = prendre(&s, "була") || (table && prendre(&s, "лежала"));
        if (!feminin)
            pluriel = prendre(&s, "були") || (table && prendre(&s, "лежали"));
        if (!feminin && !pluriel && !prendre(&s, "було") && !(table && prendre(&s, "лежало"))) {
            p->present = true;
            if (table && prendre(&s, "лежать"))
                pluriel = true;
            else if (!prendre(&s, "є") && table)
                prendre(&s, "лежить");
        }
    }
    if (f->signe == '+') {
        if (langue == UK) prendre(&s, "ще");
        if (langue == FR) prendre(&s, "encore");
    }

    char mot[64];
    size_t taille = strcspn(s, " ");
    if (!taille || taille >= sizeof mot)
        return erreur(2, langue, i, "Nombre attendu.");
    memcpy(mot, s, taille);
    mot[taille] = 0;
    unsigned n;
    if (*mot == '-' || (taille > 4 && strspn(mot, "0123456789") == taille))
        return erreur(3, langue, i, "Quantité hors des limites de 0 à 9999.");
    unsigned longueur = langue == UK ? prefixe_numeral(s, &n) : 0;
    if (longueur)
        s += longueur;
    else if (!cardinal(mot, langue, &n) || !prendre(&s, mot))
        return erreur(2, langue, i, "Nombre entier attendu entre 0 et 9999.");
    if (n > 9999)
        return erreur(3, langue, i, "Quantité supérieure à 9999.");
    if (langue == EN && f->action == TABLE) {
        bool singulier = !strcmp(f->debut, "there is") || !strcmp(f->debut, "there was");
        if (singulier != (n == 1))
            return erreur(2, langue, i, "Accord du verbe incorrect.");
    }
    if (langue == EN && f->signe == '+')
        prendre(&s, "more");

    const Nom *nom = NULL;
    for (unsigned j = 0; j < 3 && noms[langue][j].objet; ++j) {
        const Nom *candidat = &noms[langue][j];
        if (prendre(&s, forme(candidat, langue, n, accusatif))) {
            nom = candidat;
            break;
        }
    }
    if (!i && !nom)
        return erreur(2, langue, i, "Pomme ou livre attendu avec le bon accord.");
    if (!i)
        strcpy(p->objet, nom->objet);
    if (nom && strcmp(nom->objet, p->objet))
        return erreur(3, langue, i, "Changement d'objet dans le récit.");
    bool pomme = !strcmp(p->objet, "pomme");
    bool un = n % 10 == 1 && n % 100 != 11;
    if (!accord(mot, langue, n, pomme, accusatif) || (feminin && (pomme || !un)) ||
        (pluriel && un))
        return erreur(2, langue, i, "Accord du nombre ou du verbe incorrect.");

    if (langue == FR && f->signe == '+') prendre(&s, "de plus");
    if (langue == EN && !strcmp(f->debut, "i gave")) prendre(&s, "away");
    if (langue == EN && f->action == RETIRER && !prendre(&s, "from me"))
        return erreur(2, langue, i, "Origine du retrait absente.");
    if (p->table && langue != UK) {
        const char *lieu = langue == FR ? (f->signe == '-' ? "de la table" : "sur la table")
                          : !i ? "on the table" : f->signe == '+' ? "to the table" : "from the table";
        if (!prendre(&s, lieu) && !i)
            return erreur(2, langue, i, "Lieu initial manquant.");
    }
    if (*s)
        return erreur(2, langue, i, "Fin de phrase ou flexion de l'objet incorrecte.");
    p->signes[i] = f->signe;
    p->quantites[i] = n;
    return 0;
}

static bool fin_question(const char *s, unsigned langue, bool table)
{
    if (langue == FR) {
        if (table)
            return !strcmp(s, "y a - t - il sur la table") ||
                   !strcmp(s, "reste - t - il sur la table");
        return !strcmp(s, "ai - je") || !strcmp(s, "ai - je maintenant") ||
               !strcmp(s, "me reste - t - il") || !strcmp(s, "est - ce que j'ai");
    }
    if (langue == EN) {
        if (table)
            return !strcmp(s, "are on the table") || !strcmp(s, "are on the table now") ||
                   !strcmp(s, "are left on the table");
        return !strcmp(s, "do i have") || !strcmp(s, "do i have now") ||
               !strcmp(s, "do i have left");
    }
    return false;
}

/* En ukrainien, le lieu et l'objet peuvent précéder ou suivre le verbe.
   N'accepter qu'une occurrence de chaque élément de la question. */
static int question_finale(const char *s, unsigned langue, unsigned i, const Probleme *p)
{
    static const char *const demande[] = {"скільки", "combien de", "how many"};
    if (!prendre(&s, demande[langue]))
        return erreur(2, langue, i, "Question finale sur le nombre d'objets attendue.");
    bool objet = false, lieu = false, temps = false, verbe = false;
    while (*s) {
        if (!objet) {
            for (unsigned j = 0; j < 3 && noms[langue][j].objet; ++j) {
                const Nom *nom = &noms[langue][j];
                if (!prendre(&s, nom->pluriel))
                    continue;
                if (strcmp(nom->objet, p->objet))
                    return erreur(3, langue, i, "La question porte sur un autre objet.");
                objet = true;
                break;
            }
        }
        if (langue != UK)
            return objet && fin_question(s, langue, p->table) ? 0 :
                erreur(2, langue, i, "Question finale incompatible avec le récit.");
        if (!*s) break;
        if (!temps && (prendre(&s, "тепер") || prendre(&s, "зараз") || prendre(&s, "всього")))
            temps = true;
        else if (!verbe && (prendre(&s, "залишилося") || prendre(&s, "залишилось") ||
                            prendre(&s, "залишилися") || prendre(&s, "стало") || prendre(&s, "є")))
            verbe = true;
        else if (!lieu && prendre(&s, "на столі")) {
            if (!p->table)
                return erreur(3, langue, i, "La question porte sur un autre lieu.");
            lieu = true;
        } else if (!lieu && (prendre(&s, "у мене") || prendre(&s, "в мене"))) {
            if (p->table)
                return erreur(3, langue, i, "La question porte sur un autre lieu.");
            lieu = true;
        } else
            return erreur(2, langue, i, "Formulation de la question inconnue.");
    }
    /* Une seule sorte d'objet a été admise. Le verbe permet la reprise. */
    return objet || verbe ? 0 : erreur(2, langue, i, "Objet absent de la question.");
}

int lire_probleme(const Ligne *lignes, unsigned n, unsigned langue, Probleme *p)
{
    if (!lignes || !p || langue >= LANGUES)
        return 2;
    if (n < 2 || n > PHRASES)
        return erreur(n < 2 ? 2 : 3, langue, n < 2 ? n : PHRASES,
                      "Un récit demande une situation initiale et une question, au plus 40 phrases.");
    Probleme resultat = {.n = n - 1};
    unsigned solde = 0;
    size_t pos = 0;
    for (unsigned i = 0; i < n; ++i) {
        const char *s = lignes[i].texte;
        if (!memchr(s, 0, LONGUEUR))
            return erreur(2, langue, i, "Phrase trop longue.");
        if (i == n - 1) {
            int code = question_finale(s, langue, i, &resultat);
            if (code) return code;
            break;
        }
        int code = mouvement(s, langue, i, &resultat);
        if (code) return code;
        unsigned q = resultat.quantites[i];
        char signe = resultat.signes[i];
        if (signe == '-' && q > solde)
            return erreur(3, langue, i, "Retrait supérieur à la quantité disponible.");
        solde = signe == '-' ? solde - q : solde + q;
        size_t reste = sizeof resultat.expression - pos;
        int ecrit = i ? snprintf(resultat.expression + pos, reste, " %c %u", signe, q)
                      : snprintf(resultat.expression, reste, "%u", q);
        if (ecrit < 0 || (size_t)ecrit >= reste)
            return erreur(3, langue, i, "Expression trop longue.");
        pos += (size_t)ecrit;
    }
    *p = resultat;
    return 0;
}

int proposer_probleme(FILE *f, const Probleme *p)
{
    if (!f || !p || !p->n || p->n >= PHRASES || !memchr(p->objet, 0, sizeof p->objet))
        return 2;
    unsigned j = !strcmp(p->objet, "pomme") ? 0 : 1;
    if (j && strcmp(p->objet, "livre"))
        return 2;
    for (unsigned langue = FR; langue <= EN; ++langue) {
        const Nom *nom = &noms[langue][j];
        bool fr = langue == FR;
        for (unsigned i = 0; i < p->n; ++i) {
            unsigned n = p->quantites[i];
            const char *debut, *lieu = "";
            switch (p->actions[i]) {
            case MOI:
                if (fr) debut = p->present ? "J'ai" : "J'avais";
                else debut = p->present ? "I have" : "I had";
                break;
            case TABLE:
                if (fr) debut = p->present ? "Il y a" : "Il y avait";
                else if (p->present) debut = n == 1 ? "There is" : "There are";
                else debut = n == 1 ? "There was" : "There were";
                lieu = fr ? " sur la table" : " on the table";
                break;
            case RECEVOIR: debut = fr ? "On m'a donné" : "I received"; break;
            case ACHETER: debut = fr ? "J'ai acheté" : "I bought"; break;
            case DONNER: debut = fr ? "J'ai donné" : "I gave away"; break;
            case MANGER: debut = fr ? "J'ai mangé" : "I ate"; break;
            case RETIRER:
                debut = fr ? "On m'a pris" : "Someone took";
                lieu = fr ? "" : " from me";
                break;
            case POSER:
                debut = fr ? "On a ajouté" : "Someone added";
                lieu = fr ? " sur la table" : " to the table";
                break;
            case PRENDRE:
                debut = fr ? "On a retiré" : "Someone removed";
                lieu = fr ? " de la table" : " from the table";
                break;
            default: return 2;
            }
            if (fprintf(f, "%s %u %s%s.\n", debut, n, forme(nom, langue, n, false), lieu) < 0)
                return 5;
        }
        const char *fin = fr ? (p->table ? "y a-t-il sur la table ?" : "ai-je maintenant ?")
                             : (p->table ? "are on the table now?" : "do I have now?");
        if (fprintf(f, "%s %s %s\n", fr ? "Combien de" : "How many", nom->pluriel, fin) < 0)
            return 5;
    }
    return ferror(f) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "inventaire.h"
#include "etiquettes.h"
#include "noms.h"
#include "numeraux.h"
#include "calcul.h"
#include <string.h>

/* Une proposition est un ensemble de rôles. L'ordre des compléments est libre. */
static bool dans(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    for (const char *s = liste; *s;) {
        size_t k = strcspn(s, " ");
        if (n == k && !memcmp(mot, s, n))
            return true;
        s += k;
        if (*s) ++s;
    }
    return false;
}

static int incomplet(unsigned i, const char *raison)
{
    fprintf(stderr, "Inventaire, phrase %u. %s\n", i + 1, raison);
    return 2;
}

static int erreur(unsigned i, const char *raison)
{
    fprintf(stderr, "Inventaire, phrase %u. %s\n", i + 1, raison);
    return 3;
}

static bool attribuer(char champ[64], const char *mot)
{
    if (!mot || !*mot || strlen(mot) >= 64 || (*champ && strcmp(champ, mot)))
        return false;
    strcpy(champ, mot);
    return true;
}

static char accord_nombre(unsigned n)
{
    if (n % 100 >= 11 && n % 100 <= 14) return 'm';
    if (n % 10 == 1) return 's';
    return n % 10 >= 2 && n % 10 <= 4 ? 'f' : 'm';
}

static char action(const char *mot, unsigned l)
{
    static const char *const plus[] = {
        "купив купила отримав отримала знайшов знайшла додав додала зібрав зібрала приніс принесла дали подарували поклали додали плюс",
        "reçois reçoit gagne ajoute achète", "receive receives gains buys adds"
    };
    static const char *const moins[] = {
        "забрали взяли віддав віддала подарував подарувала з'їв з'їла витратив витратила продав продала загубив загубила мінус",
        "perds perd donne retire vend", "lose loses gives removes sells"
    };
    if (dans(mot, plus[l])) return '+';
    if (dans(mot, moins[l])) return '-';
    return 0;
}

/* Le dictionnaire fournit le lemme. Le rôle grammatical sélectionne la lecture.
   Un mot sans rôle ne devient jamais une opération implicite. */
static const char *ordinal(const char *mot)
{
    if (dans(mot, "першому першій")) return "перший";
    if (dans(mot, "другому другій")) return "другий";
    if (dans(mot, "третьому третій")) return "третій";
    return NULL;
}

static bool ukrainien(const char *mot, const char *avant, Mouvement *m, bool demande)
{
    if (dans(mot, "у в на а й та і ще також маю потім тоді згодом вранці сьогодні учора вчора зараз тепер спочатку якщо було була були є має мають мав мала лежить лежать лежало лежали лежала знаходиться знаходяться зберігається зберігаються росте ростуть це -"))
        return true;
    if (demande && dans(mot, "скільки визнач визначте порахуй порахуйте обчисли обчисліть знайди знайдіть будь ласка всіх усіх обох їх них усього всього загалом сумарно спільно разом кількість загальна загальну сума суму яка буде вийде стало залишилося залишилось залишаться ж додати скласти складіть треба"))
        return true;
    if (demande && dans(mot, "різниця різницю")) {
        m->action = '-';
        return true;
    }
    if (dans(mot, "я мене мені"))
        return attribuer(m->acteur, "я");
    char lemme[64];
    if (ordinal(mot))
        return attribuer(m->acteur, ordinal(mot));
    if (ordinal(avant) && nom_vesum(mot, 'l', lemme))
        return true;
    if (dans(avant, "у в") && nom_vesum(mot, 'p', lemme))
        return attribuer(m->acteur, lemme);
    if (dans(avant, "у в на") && nom_vesum(mot, 'l', lemme))
        return attribuer(m->acteur, lemme);
    if (nom_vesum(mot, demande ? 'm' : accord_nombre(m->valeur), lemme))
        return attribuer(m->objet, lemme);
    if (nom_vesum(mot, 'n', lemme))
        return attribuer(m->acteur, lemme);
    return false;
}

/* Les traductions peuvent conserver un lemme ukrainien comme étiquette
   quand il n'existe pas de traduction enregistrée pour ce nom. */
static bool lire_traduction(const char *mot, unsigned l, bool sujet, Mouvement *m, bool demande)
{
    if ((l == FR && dans(mot, "je j'ai moi")) || (l == EN && dans(mot, "me i")))
        return attribuer(m->acteur, "я");
    if (demande) {
        if (dans(mot, l == EN ? "what is the total how many are there in altogether together does have of for" :
                                 "quel quelle est le la de des combien en tout au total ensemble pour y a t il -"))
            return true;
        if (dans(mot, l == EN ? "difference" : "différence")) {
            m->action = '-';
            return true;
        }
    } else if (dans(mot, l == EN ? "has have had and there is are more" : "il y a ai avait et encore"))
        return true;
    return attribuer(sujet ? m->acteur : m->objet, identite(mot, l, sujet));
}

static int proposition(const char *const *mots, unsigned n, unsigned l, unsigned ligne,
                       bool demande, Inventaire *inv)
{
    Mouvement m = {.phrase = ligne, .action = demande ? '?' : '='};
    unsigned position = n, longueur = 0;
    for (unsigned j = 0; j < n; ++j) {
        unsigned valeur;
        unsigned k = l == UK ? lire_numeral(mots + j, n - j, &valeur)
                             : (unsigned)nombre_cardinal(mots[j], l, &valeur);
        if (!k) continue;
        if (position != n || demande)
            return incomplet(ligne, "Plusieurs valeurs sans relation explicite.");
        position = j;
        longueur = k;
        m.valeur = valeur;
        j += k - 1;
    }
    if (!demande && position == n)
        return incomplet(ligne, "Quantité manquante.");
    bool interrogation = false, encore = false;
    for (unsigned j = 0; j < n; ++j) {
        if (j == position) {
            j += longueur - 1;
            continue;
        }
        const char *mot = mots[j], *avant = j ? mots[j - 1] : "";
        if (!demande && !strcmp(mot, l == UK ? "ще" : l == FR ? "encore" : "more"))
            encore = true;
        if (demande && dans(mot, l == UK ? "скільки визнач визначте порахуй порахуйте обчисли обчисліть знайди знайдіть яка сума різниця" :
                                 l == EN ? "how what total difference" : "combien quel quelle total différence"))
            interrogation = true;
        /* Les questions sur le stock d’origine ou sur un attribut des
           objets demandent une autre relation qu’un simple inventaire. */
        if (l == UK && ((demande && dans(mot, "спочатку ніг лап крил коліс")) ||
                        (!demande && !inv->n && dans(mot, "зібрав зібрала зібрали"))))
            return incomplet(ligne, "Relation entre quantités à préciser.");
        char signe = action(mot, l);
        if (signe && !demande) {
            if (m.action != '=')
                return incomplet(ligne, "Deux mouvements pour une seule quantité.");
            m.action = signe;
            continue;
        }
        bool acteur = demande ? dans(avant, l == FR ? "pour" : "for does") : j < position;
        if (l == UK ? !ukrainien(mot, avant, &m, demande) :
                      !lire_traduction(mot, l, acteur, &m, demande))
            return incomplet(ligne, "Rôle du mot ou accord à préciser.");
    }
    if (demande) {
        if (!interrogation || inv->question.action)
            return incomplet(ligne, "Une seule question attendue.");
        inv->question = m;
        return 0;
    }
    if (inv->n == PHRASES)
        return erreur(ligne, "Limite de mouvements dépassée.");
    if (!*m.objet) {
        if (!inv->n)
            return incomplet(ligne, "Objet initial manquant.");
        for (unsigned i = 0; i < inv->n; ++i)
            if (!attribuer(m.objet, inv->faits[i].objet))
                return erreur(ligne, "Plusieurs objets possibles.");
    }
    /* « Ще » augmente un stock existant. Un autre propriétaire ou un
       autre objet ouvre un stock distinct. Sans propriétaire explicite,
       le contrôle ci-dessous exige une seule attribution possible. */
    if (encore && m.action == '=') {
        if (!inv->n)
            return erreur(ligne, "Stock initial manquant pour cet ajout.");
        for (unsigned i = 0; i < inv->n; ++i) {
            const Mouvement *f = &inv->faits[i];
            if (!strcmp(m.objet, f->objet) && (!*m.acteur || !strcmp(m.acteur, f->acteur))) {
                m.action = '+';
                break;
            }
        }
    }
    if (!*m.acteur && m.action == '=' && inv->n &&
        inv->faits[inv->n - 1].phrase == ligne && *inv->faits[inv->n - 1].acteur)
        strcpy(m.acteur, inv->faits[inv->n - 1].acteur);
    if (!*m.acteur && m.action != '=' && inv->n) {
        for (unsigned i = 0; i < inv->n; ++i)
            if (!strcmp(m.objet, inv->faits[i].objet) && *inv->faits[i].acteur &&
                !attribuer(m.acteur, inv->faits[i].acteur))
                return erreur(ligne, "Plusieurs propriétaires possibles.");
    }
    inv->faits[inv->n++] = m;
    return 0;
}

static bool meme_cle(const Mouvement *a, const Mouvement *b)
{
    return !strcmp(a->acteur, b->acteur) && !strcmp(a->objet, b->objet);
}

/* Contrôler chaque stock séparément, puis retenir les mouvements visés.
   Un autre propriétaire ne peut pas financer un retrait impossible. */
static int projeter(Inventaire *inv, Probleme *p)
{
    Mouvement *q = &inv->question;
    if (!*q->objet) {
        for (unsigned i = 0; i < inv->n; ++i)
            if (!attribuer(q->objet, inv->faits[i].objet))
                return erreur(q->phrase, "Plusieurs objets possibles.");
    }
    strcpy(p->objet, q->objet);
    unsigned soldes[PHRASES] = {0};
    for (unsigned i = 0; i < inv->n; ++i) {
        const Mouvement *f = &inv->faits[i];
        unsigned k = 0;
        while (k < i && !meme_cle(f, &inv->faits[k])) ++k;
        if (k < i && f->action == '=')
            return erreur(f->phrase, "Deux stocks initiaux pour le même propriétaire et le même objet.");
        if (k == i && f->action != '=')
            return erreur(f->phrase, "Stock initial manquant pour ce mouvement.");
        if (f->action == '-' && soldes[k] < f->valeur)
            return erreur(f->phrase, "Retrait supérieur à la quantité disponible.");
        soldes[k] = f->action == '-' ? soldes[k] - f->valeur : soldes[k] + f->valeur;
        if (strcmp(f->objet, q->objet) || (*q->acteur && strcmp(f->acteur, q->acteur)))
            continue;
        p->signes[p->n] = !p->n ? '=' : f->action == '-' ? '-' : '+';
        p->quantites[p->n++] = f->valeur;
    }
    if (!p->n)
        return erreur(q->phrase, "Aucun stock ne correspond à la question.");
    if (q->action == '-') {
        if (p->n != 2 || p->signes[1] != '+')
            return erreur(q->phrase, "Deux quantités sont nécessaires pour la différence.");
        unsigned a = p->quantites[0], b = p->quantites[1];
        p->quantites[0] = a >= b ? a : b;
        p->quantites[1] = a >= b ? b : a;
        p->signes[1] = '-';
    }
    size_t pos = 0;
    for (unsigned i = 0; i < p->n; ++i) {
        int n = i ? snprintf(p->expression + pos, sizeof p->expression - pos, " %c %u",
                            p->signes[i], p->quantites[i])
                  : snprintf(p->expression, sizeof p->expression, "%u", p->quantites[i]);
        if (n < 0 || (size_t)n >= sizeof p->expression - pos)
            return 3;
        pos += (size_t)n;
    }
    return 0;
}

int inventaire_lire(const Ligne *lignes, unsigned n, unsigned l, Inventaire *inv, Probleme *p)
{
    *inv = (Inventaire){0};
    *p = (Probleme){0};
    char second[64] = "";
    for (unsigned i = 0; i < n; ++i) {
        Ligne copie = lignes[i];
        const char *mots[MOTS];
        unsigned k = 0;
        /* Reconnaître la question avant ou après les faits. Dans une seule
           phrase, la conjonction « якщо » peut introduire les données. */
        bool demande = i + 1 == n && n > 1 && !inv->question.action;
        const char *condition = l == UK ? "якщо" : l == FR ? "si" : "if";
        const char *combien = l == UK ? "скільки" : l == FR ? "combien" : "how";
        char *suite = NULL;
        for (char *s = strtok_r(copie.texte, " ", &suite); s; s = strtok_r(NULL, " ", &suite)) {
            if (!strcmp(s, condition)) {
                if (k) {
                    int code = proposition(mots, k, l, i, true, inv);
                    if (code) return code;
                    k = 0;
                }
                demande = false;
                continue;
            }
            if (!strcmp(s, combien) && !k)
                demande = true;
            /* Dans « у Маші й Василя », la préposition vaut pour les deux noms. */
            if (demande && l == UK && k >= 2 &&
                (dans(mots[k - 1], "і й та") ||
                 (dans(mots[k - 1], "у в") && dans(mots[k - 2], "і й та")))) {
                char nom[64];
                if (nom_vesum(s, 'p', nom)) {
                    if (*second) return erreur(i, "Plus de deux propriétaires dans la question.");
                    strcpy(second, nom);
                    continue;
                }
            }
            if (!strcmp(s, ",") || (!demande && dans(s, l == UK ? "і та а й" : l == FR ? "et" : "and"))) {
                if (!demande && k) {
                    int code = proposition(mots, k, l, i, false, inv);
                    if (code) return code;
                    k = 0;
                }
                continue;
            }
            if (k == MOTS)
                return erreur(i, "Phrase trop longue.");
            mots[k++] = s;
        }
        if (!k) return erreur(i, "Proposition absente.");
        int code = proposition(mots, k, l, i, demande, inv);
        if (code) return code;
    }
    if (!inv->n || !inv->question.action)
        return incomplet(n - 1, "Question ou quantité manquante.");
    /* La somme des deux personnes est le total uniquement si elles sont
       les deux seules à détenir l'objet demandé. */
    if (*second) {
        Mouvement *q = &inv->question;
        bool a = false, b = false;
        for (unsigned i = 0; i < inv->n; ++i) {
            const Mouvement *f = &inv->faits[i];
            if (*q->objet && strcmp(f->objet, q->objet)) continue;
            if (*q->acteur && !strcmp(f->acteur, q->acteur)) a = true;
            else if (!strcmp(f->acteur, second)) b = true;
            else return erreur(q->phrase, "Le total inclut un autre propriétaire.");
        }
        if (!a || !b) return erreur(q->phrase, "Deux propriétaires distincts attendus.");
        q->acteur[0] = 0;
    }
    return projeter(inv, p);
}

bool inventaire_accord(const Inventaire *a, const Inventaire *b)
{
    if (a->n != b->n || a->question.action != b->question.action ||
        !meme_cle(&a->question, &b->question))
        return false;
    for (unsigned i = 0; i < a->n; ++i) {
        const Mouvement *x = &a->faits[i], *y = &b->faits[i];
        if (!meme_cle(x, y) || x->action != y->action || x->valeur != y->valeur)
            return false;
    }
    return true;
}

int inventaire_proposer(FILE *f, const Inventaire *inv)
{
    for (unsigned l = FR; l <= EN; ++l) {
        bool fr = l == FR;
        for (unsigned i = 0; i < inv->n; ++i) {
            const Mouvement *m = &inv->faits[i];
            if (i)
                fputs(m->phrase == inv->faits[i - 1].phrase ? ", " : ".\n", f);
            bool moi = !strcmp(m->acteur, "я");
            if (*m->acteur && !moi)
                fprintf(f, "%s ", etiquette(m->acteur, l, true, 0));
            const char *verbe = m->action == '+' ? (fr ? "reçoit" : "receives") :
                m->action == '-' ? (fr ? "perd" : "loses") :
                *m->acteur ? (fr ? "a" : "has") : (fr ? "Il y a" : "There are");
            if (moi)
                verbe = m->action == '+' ? (fr ? "Je reçois" : "I receive") :
                        m->action == '-' ? (fr ? "Je perds" : "I lose") : (fr ? "J'ai" : "I have");
            fprintf(f, "%s %u %s", verbe, m->valeur, etiquette(m->objet, l, false, m->valeur));
        }
        const Mouvement *q = &inv->question;
        /* Les traductions placent toujours la question après les faits. */
        bool jointe = false;
        for (unsigned i = 0; i < inv->n; ++i)
            if (inv->faits[i].phrase == q->phrase)
                jointe = true;
        fputs(jointe ? ", " : ".\n", f);
        fputs(q->action == '-' ? (fr ? "Différence " : "Difference ") :
              (fr ? "Combien de " : "How many "), f);
        fputs(etiquette(q->objet, l, false, 2), f);
        if (*q->acteur)
            fprintf(f, " %s %s", fr ? "pour" : "for", !fr && !strcmp(q->acteur, "я")
                    ? "me" : etiquette(q->acteur, l, true, 0));
        else if (q->action != '-')
            fputs(fr ? " au total" : " in total", f);
        fputs(fr ? " ?\n" : "?\n", f);
    }
    return ferror(f) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <stdint.h>
#include <string.h>

/* Un prix par article, une seule devise et au plus une remise globale.
   Une mention de budget reste distincte d'un achat. */
enum { ARTICLES = 8, LIMITES = 128 };
typedef struct {
    char objet[64];
    unsigned quantite, prix;
} Article;

typedef struct {
    const char *mots[LIMITES];
    unsigned n;
    Article achats[ARTICLES];
    unsigned nombre, remise, budget, groupes;
    bool reduction, rendu, economie, depense, unitaire;
    unsigned question;
    int monnaie;
} Panier;

static bool parmi(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    for (const char *s = liste; *s;) {
        size_t k = strcspn(s, " ");
        if (n == k && !memcmp(mot, s, k)) return true;
        s += k + (s[k] != 0);
    }
    return false;
}

static const char *mot(const Panier *p, int i)
{
    return i >= 0 && (unsigned)i < p->n ? p->mots[i] : "";
}

static int devise(const char *s)
{
    if (parmi(s, "грн гривня гривні гривень гривню гривнях uah")) return 1;
    if (parmi(s, "долар долари доларів долара долару usd")) return 2;
    if (parmi(s, "євро eur")) return 3;
    if (parmi(s, "копійка копійки копійок копійку коп")) return 4;
    if (parmi(s, "цент центи центів")) return 5;
    return 0;
}

/* Conserver les limites des propositions et isoler les symboles monétaires.
   Les prix fractionnaires réclament un autre modèle d'unité. */
static bool preparer(const char *texte, size_t taille, Ligne *ligne)
{
    char copie[LONGUEUR];
    size_t k = 0;
    for (size_t i = 0; i < taille; ++i) {
        char c = texte[i];
        if (!c || k + 6 >= sizeof copie) return false;
        if ((c == '.' || c == ',') && i && i + 1 < taille &&
            texte[i - 1] >= '0' && texte[i - 1] <= '9' &&
            texte[i + 1] >= '0' && texte[i + 1] <= '9') return false;
        const char *symbole = NULL;
        if (c == '$') symbole = " usd ";
        else if (c == '%') symbole = " pct ";
        else if (taille - i >= 3 && !memcmp(texte + i, "₴", 3)) symbole = " uah ";
        else if (taille - i >= 3 && !memcmp(texte + i, "€", 3)) symbole = " eur ";
        if (symbole) {
            if (c != '$' && c != '%') i += 2;
            memcpy(copie + k, symbole, 5);
            k += 5;
        } else {
            copie[k++] = strchr(".!?:;\r\n", c) ? ',' : c;
        }
    }
    copie[k] = 0;
    return !normaliser_calcul(copie, ligne);
}

static bool prix(const char *s)
{
    return parmi(s, "коштує коштував коштувала коштувало коштуватиме");
}

static bool objet(const char *s, char nom[64])
{
    return !devise(s) && (nom_vesum(s, 's', nom) || nom_vesum(s, 'f', nom) ||
                           nom_vesum(s, 'm', nom));
}

/* Les deux propositions peuvent apparaître dans les deux ordres.
   L'identité de l'article est donnée par son lemme, jamais par sa position. */
static int inscrire(Panier *p, const char *nom, unsigned valeur, bool montant)
{
    if (!valeur) return 3;
    unsigned i = 0;
    while (i < p->nombre && strcmp(p->achats[i].objet, nom)) ++i;
    if (i == ARTICLES) return 3;
    Article *a = &p->achats[i];
    if (i == p->nombre) {
        strcpy(a->objet, nom);
        ++p->nombre;
    }
    unsigned *champ = montant ? &a->prix : &a->quantite;
    if (*champ) return 3;
    *champ = valeur;
    return 0;
}

/* Un groupe répète la même quantité pour chacun de ses membres. */
static bool par_personne(const Panier *p, int i)
{
    if (parmi(mot(p, i - 1), "його її їх своїх цих")) --i;
    return parmi(mot(p, i - 1), "з із") &&
           parmi(mot(p, i - 2), "кожного кожної") && !strcmp(mot(p, i - 3), "для");
}

static bool montant_verse(const Panier *p, int avant)
{
    const char *don = "дає дають дала дав дали передав передала заплатив заплатила";
    if (parmi(mot(p, avant), "було мав мала") ||
        (!strcmp(mot(p, avant), "з") && !strcmp(mot(p, avant - 1), "починає")))
        return true;
    return p->rendu && (parmi(mot(p, avant), don) || parmi(mot(p, avant - 1), don));
}

static int lire_panier(Panier *p)
{
    char dernier[64] = "";
    int fin = -1;
    for (int i = 0; i < (int)p->n;) {
        unsigned valeur;
        int lus = (int)lire_numeral(p->mots + i, p->n - (unsigned)i, &valeur);
        if (!lus) {
            if (*mot(p, i) >= '0' && *mot(p, i) <= '9') return 3;
            ++i;
            continue;
        }
        int j = i + lus;
        const char *apres = mot(p, j);
        if (parmi(apres, "pct відсотків відсотки відсоток процентів проценти процент")) {
            if (!p->reduction || p->remise || valeur > 100 || !valeur) return 3;
            p->remise = valeur;
            i = j + 1;
            continue;
        }
        int avant = i - 1;
        bool prefixe = parmi(mot(p, avant), "usd uah eur");
        int unite = devise(prefixe ? mot(p, avant) : apres);
        if (prefixe) --avant;
        const char *lien = mot(p, avant);
        if (!unite) {
            if (!objet(apres, dernier)) return 3;
            if (par_personne(p, i)) {
                if (!valeur || p->groupes || p->nombre != 1) return 3;
                p->groupes = valeur;
                dernier[0] = 0;
            } else if (i >= (int)p->question && p->nombre == 1 &&
                       p->achats[0].quantite == valeur && p->achats[0].prix &&
                       !strcmp(p->achats[0].objet, dernier) && !strcmp(lien, "за")) {
                /* La question peut rappeler la quantité déjà tarifée. */
                dernier[0] = 0;
            } else if (valeur != 1 || !prix(mot(p, j + 1))) {
                int code = inscrire(p, dernier, valeur, false);
                if (code) return code;
            }
            fin = j;
            i = j + 1;
            continue;
        }
        i = j + !prefixe;
        char nom[64] = "";
        if (!strcmp(lien, "по") || (!strcmp(lien, "за") &&
                parmi(mot(p, i), "кожен кожна кожне кожну кожний"))) {
            bool relatif = parmi(mot(p, avant - 1), "коштують коштували коштує коштував коштувала") &&
                           parmi(mot(p, avant - 2), "які який яка яке") &&
                           avant > fin && avant - fin <= 8;
            if (!*dernier || (avant != fin + 1 && !relatif)) return 3;
            strcpy(nom, dernier);
        } else if (prix(lien) || (parmi(lien, "становить складає") &&
                   parmi(mot(p, avant - 2), "кожної кожного однієї одного") &&
                   parmi(mot(p, avant - 3), "ціна вартість"))) {
            if (!objet(mot(p, avant - 1), nom)) return 3;
        } else if (p->reduction &&
                   (parmi(lien, "як становить складає ціна вартість") ||
                    (!strcmp(mot(p, avant - 1), "за") && !strcmp(mot(p, avant - 2), "ціна")))) {
            if (p->nombre) return 3;
        } else if (montant_verse(p, avant)) {
            if (p->budget || !valeur) return 3;
            p->budget = valeur;
            continue;
        } else {
            return 3;
        }
        int code = inscrire(p, nom, valeur, true);
        if (code) return code;
        dernier[0] = 0;
    }
    return 0;
}

/* Une seule personne effectue les achats. Ne pas additionner deux
   paniers si le texte cite plusieurs acheteurs. */
static bool acheteur_unique(const Panier *p)
{
    char acteur[64] = "";
    const char *pronom = NULL;
    for (unsigned i = 0; i < p->n; ++i) {
        const char *s = p->mots[i];
        char nom[64];
        if (parmi(s, "я він вона")) {
            if (pronom && strcmp(pronom, s)) return false;
            pronom = s;
        }
        if (parmi(s, "я брат сестра мама тато батько мати")) strcpy(nom, s);
        else if (!nom_vesum(s, 'n', nom)) continue;
        if (*acteur && strcmp(acteur, nom)) return false;
        strcpy(acteur, nom);
    }
    return true;
}

/* Si la question désigne un objet sans quantité explicite, vérifier
   qu'il s'agit bien de l'unique article du panier. */
static bool cible(Panier *p)
{
    bool singulier = false, tarif = false, article_seul = false;
    for (unsigned i = p->question; i < p->n; ++i) {
        const char *s = p->mots[i];
        if (!strcmp(s, "якщо")) break;
        unsigned v;
        if (lire_numeral(p->mots + i, p->n - i, &v)) break;
        if (prix(s)) singulier = true;
        if (!strcmp(s, "ціна")) tarif = true;
        if (parmi(s, "кожен кожна кожне кожну кожний")) p->unitaire = true;
        if (p->rendu && parmi(mot(p, (int)i + 1), "поверне віддасть видасть дасть")) continue;
        if (parmi(s, "грошей вартість ціна сума знижкою знижки покупку покупка покупки покупець "
                     "покупниця підсумку решти здачі решта здача всього разом загалом")) continue;
        char nom[64];
        if (!objet(s, nom)) continue;
        if (p->rendu || p->nombre != 1 || strcmp(p->achats[0].objet, nom)) return false;
        /* « Скільки коштує яблуко ? » demande le prix unitaire.
           « Скільки коштують яблука ? » demande le total du panier. */
        if (nom_vesum(s, 's', NULL)) article_seul = true;
        if (tarif && !nom_vesum(s, 'm', NULL)) p->unitaire = true;
    }
    if (singulier && article_seul) p->unitaire = true;
    return !p->unitaire || (p->nombre == 1 && !p->rendu && !p->groupes && !p->economie);
}

static int total(const Panier *p, Ligne *formule)
{
    if (!p->nombre || p->reduction != (p->remise != 0) ||
        (p->rendu && !p->budget) || (p->economie && !p->remise) ||
        (p->remise && p->nombre != 1)) return 3;
    char somme[LONGUEUR] = "";
    unsigned montant = 0;
    size_t k = 0;
    for (unsigned i = 0; i < p->nombre; ++i) {
        Article a = p->achats[i];
        if (p->unitaire || (!a.quantite && p->remise)) a.quantite = 1;
        if (!a.quantite || !a.prix) return 3;
        int n = a.quantite == 1
            ? snprintf(somme + k, sizeof somme - k, "%s%u", i ? " + " : "", a.prix)
            : snprintf(somme + k, sizeof somme - k, "%s%u * %u", i ? " + " : "", a.quantite, a.prix);
        if (n < 0 || (size_t)n >= sizeof somme - k) return 3;
        k += (size_t)n;
        montant += a.quantite * a.prix;
    }
    int n;
    if (p->groupes) {
        if (p->nombre != 1 || p->rendu || p->remise ||
            (uint64_t)montant * p->groupes > INT32_MAX) return 3;
        n = snprintf(formule->texte, LONGUEUR, "%s * %u", somme, p->groupes);
    } else if (p->remise) {
        uint64_t reduction = (uint64_t)montant * p->remise;
        if (p->rendu || reduction > INT32_MAX || reduction % 100) return 3;
        if (p->economie)
            n = snprintf(formule->texte, LONGUEUR, "%s * %u / 100", somme, p->remise);
        else
            n = snprintf(formule->texte, LONGUEUR, "%s - %s * %u / 100", somme, somme, p->remise);
    } else if (p->rendu) {
        if (montant > p->budget) return 3;
        n = snprintf(formule->texte, LONGUEUR, "%u - ( %s )", p->budget, somme);
    } else {
        n = snprintf(formule->texte, LONGUEUR, "%s", somme);
    }
    return n > 0 && n < LONGUEUR ? 0 : 3;
}

int tarifs(const char *texte, size_t taille, Ligne *formule)
{
    Ligne ligne;
    Panier p = {0};
    if (!texte || !taille || !formule || !preparer(texte, taille, &ligne)) return 2;
    bool tarif = false, interdit = false;
    char *suite = NULL;
    for (char *s = strtok_r(ligne.texte, " ", &suite); s; s = strtok_r(NULL, " ", &suite)) {
        if (p.n == LIMITES) return 2;
        p.mots[p.n++] = s;
        int unite = devise(s);
        if (unite && p.monnaie && p.monnaie != unite) interdit = true;
        if (unite) p.monnaie = unite;
        if (parmi(s, "знижка знижкою знижку знижки")) p.reduction = true;
        if (prix(s) || parmi(s, "по ціна вартість кожен кожна кожне кожну кожний")) tarif = true;
        if (parmi(s, "скільки яка який визнач обчисли порахуй")) {
            if (p.question) interdit = true;
            p.question = p.n;
        }
        if (parmi(s, "не більше менше дорожче дешевше ще додатково удвічі вдвічі втричі замість "
                     "щодня щомісяця щотижня прибуток рази разів податок доставку "
                     "рік роки років місяць місяці місяців день днів тиждень тижні тижнів "
                     "початкова початкову початковою спочатку попередня до окремо "
                     "залишок половину половина без лише тільки або решту + - * / = ( )"))
            interdit = true;
        if (!p.question) continue;
        if (parmi(s, "здачі решти решта здача залишиться залишилось залишилося")) p.rendu = true;
        if (parmi(s, "заощадить зекономить заощаджу зекономлю заощадите зекономите заощадив заощадила") ||
            (!strcmp(s, "знижки") && !strcmp(mot(&p, (int)p.n - 2), "сума"))) p.economie = true;
        if (prix(s) || parmi(s, "коштують коштуватимуть витратив витратила витрачу витратить "
                     "витратили витратять сплатила сплатив сплатить сплачу заплатить заплачу "
                     "заплатили заплатила заплатив заплатити заплатите заплатять вартість ціна"))
            p.depense = true;
    }
    if (!p.monnaie || (!tarif && !p.reduction) || !p.question ||
        (!p.rendu && !p.depense && !p.economie)) return 2;
    if (interdit || !acheteur_unique(&p)) return 3;
    /* Une réduction réservée à un rang donné ne peut pas s'appliquer au total. */
    if (p.reduction)
        for (unsigned i = 0; i < p.n; ++i)
            if (parmi(p.mots[i], "перший першу перше другий другу друге третій третю третє "
                                 "першого першої другого другої третього третьої "
                                 "наступний наступну наступне останній останню останнє")) return 3;
    if (lire_panier(&p) || !cible(&p)) return 3;
    return total(&p, formule);
}

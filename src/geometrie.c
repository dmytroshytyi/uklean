/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "geometrie.h"
#include "numeraux.h"
#include <stdlib.h>
#include <string.h>

/* La flexion donne un rôle possible. Le lecteur doit encore identifier
   séparément la forme, la quantité de figures et la mesure demandée. */
typedef enum { FIGURE, QUALIFICATIF, SUPPORT, PROPRIETE, DROIT, REGULIER, LIAISON } Role;
typedef struct {
    const char *mot;
    Role role;
    unsigned valeur, ordre;
    bool pluriel;
} Entree;

static const Entree index_geo[] = {
#include "geometrie.inc"
};

static int comparer_mot(const void *cle, const void *element)
{
    const Entree *e = element;
    return strcmp(cle, e->mot);
}

static const Entree *chercher(const char *mot)
{
    return bsearch(mot, index_geo, sizeof index_geo / sizeof *index_geo,
                   sizeof *index_geo, comparer_mot);
}

bool vocabulaire_geometrique(const char *mot)
{
    return chercher(mot) != NULL;
}

static bool parmi(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (k == n && !memcmp(mot, liste, k)) return true;
        liste += k + (liste[k] == ' ');
    }
    return false;
}

bool question_geometrique(const char *texte)
{
    Ligne copie;
    if (strlen(texte) >= sizeof copie.texte) return false;
    strcpy(copie.texte, texte);
    char *suite = NULL;
    const char *avant = "", *precedent = "";
    for (char *mot = strtok_r(copie.texte, " ", &suite); mot; mot = strtok_r(NULL, " ", &suite)) {
        const Entree *e = chercher(mot);
        /* « В один бік » exprime la direction d'un trajet. Les autres
           propriétés géométriques de la phrase gardent leur priorité. */
        bool trajet = !strcmp(mot,"бік") && !strcmp(precedent,"один") && parmi(avant,"в у");
        if (!trajet && e && e->role == PROPRIETE) return true;
        avant = precedent;
        precedent = mot;
    }
    return false;
}

static unsigned quantite(const char *const *mots, unsigned n, unsigned *valeur)
{
    static const char *const cas[] = {
        "", "одному одній одного", "двох обох", "трьох", "чотирьох",
        "п'яти", "шести", "семи", "восьми", "дев'яти", "десяти"
    };
    for (unsigned i = 1; i < sizeof cas / sizeof *cas; ++i)
        if (parmi(*mots, cas[i])) {
            *valeur = i;
            return 1;
        }
    return lire_numeral(mots, n, valeur);
}

static int refuser(void)
{
    fputs("Géométrie. Préciser une forme et une seule mesure déterminée.\n", stderr);
    return 3;
}

int lire_figure(const Ligne *lignes, unsigned n, Geometrie *g)
{
    if (!n || n > 2) return refuser();
    Ligne copies[2];
    const char *mots[MOTS];
    unsigned total = 0;
    for (unsigned j = 0; j < n; ++j) {
        copies[j] = lignes[j];
        char *suite = NULL;
        for (char *s = strtok_r(copies[j].texte, " ", &suite); s; s = strtok_r(NULL, " ", &suite)) {
            if (total == MOTS) return refuser();
            mots[total++] = s;
        }
    }

    const Entree *forme = NULL, *adjectif = NULL, *objet = NULL, *propriete = NULL;
    unsigned nombre = 0, ordre = 0;
    bool demande = false, somme = false, droit = false, degres = false;
    bool regulier = false, interieur = false;
    for (unsigned i = 0; i < total; ++i) {
        const char *mot = mots[i];
        if (!strcmp(mot, ",")) continue;
        unsigned valeur;
        unsigned lus = quantite(mots + i, total - i, &valeur);
        if (lus) {
            unsigned apres = i + lus;
            if (!valeur || apres == total) return refuser();
            const Entree *suivant = chercher(mots[apres]);
            /* L'ordre d'un polygone et le nombre de polygones sont distincts. */
            if (i && parmi(mots[i - 1], "з із зі") && suivant &&
                suivant->role == PROPRIETE && suivant->valeur == COTES) {
                if (ordre || valeur < 3) return refuser();
                ordre = valeur;
                i = apres;
            } else {
                if (nombre || !suivant || (suivant->role != FIGURE &&
                    suivant->role != QUALIFICATIF && suivant->role != REGULIER &&
                    suivant->role != SUPPORT)) return refuser();
                nombre = valeur;
                i = apres - 1;
            }
            continue;
        }
        const Entree *e = chercher(mot);
        if (!e) return refuser();
        switch (e->role) {
        case FIGURE:
            if (forme) return refuser();
            forme = e;
            break;
        case QUALIFICATIF:
            if (adjectif) return refuser();
            adjectif = e;
            break;
        case SUPPORT:
            if (parmi(mot, "формі форми форму форма формою план плані плану контур контуру контурі"))
                break;
            if (objet) return refuser();
            objet = e;
            break;
        case PROPRIETE:
            if (propriete) return refuser();
            propriete = e;
            break;
        case DROIT: droit = true; break;
        case REGULIER: regulier = true; break;
        case LIAISON:
            if (parmi(mot, "скільки кількість число визнач визначте порахуй порахуйте обчисли обчисліть знайди знайдіть"))
                demande = true;
            if (parmi(mot, "сума суму")) somme = demande = true;
            if (parmi(mot, "градусів градусах")) degres = true;
            if (!strcmp(mot, "внутрішніх")) interieur = true;
            break;
        }
    }
    if (!demande || !propriete || (!forme && !(objet && adjectif))) return refuser();
    /* Dans « прямокутний трикутник », le nom impose le triangle.
       Une pièce rectangulaire est modélisée par son contour extérieur. */
    if (forme && adjectif && !(adjectif->valeur == RECTANGLE &&
        (forme->valeur == TRIANGLE || forme->valeur == PAVE))) return refuser();
    const Entree *modele = forme ? forme : adjectif;
    if (!nombre && (modele->pluriel || (objet && objet->pluriel))) return refuser();
    if (ordre && (modele->valeur != POLYGONE || modele->ordre)) return refuser();
    if (modele->valeur == POLYGONE && !modele->ordre && !ordre) return refuser();
    if (regulier && modele->valeur > POLYGONE) return refuser();
    if ((somme || droit || degres || interieur) && propriete->valeur != ANGLES) return refuser();
    if ((somme && droit) || (degres && !somme)) return refuser();

    *g = (Geometrie){
        .forme = (Forme)modele->valeur,
        .mesure = droit ? ANGLES_DROITS : somme ? SOMME_ANGLES : (Mesure)propriete->valeur,
        .nombre = nombre ? nombre : 1,
        .ordre = ordre ? ordre : modele->ordre
    };
    return 0;
}

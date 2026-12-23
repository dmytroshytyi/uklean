/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "relations_interne.h"
#include "texte.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static const char titre[] = "Відношення.";
static const char espaces[] = " \t\r\n";

static size_t debut(const char *s, size_t n)
{
    size_t i = 0;
    while (i < n && s[i] && strchr(espaces, s[i])) ++i;
    return i;
}

bool est_relations(const char *s, size_t n)
{
    size_t i = debut(s, n);
    return n - i >= sizeof titre - 1 && !memcmp(s + i, titre, sizeof titre - 1);
}

/* Les noms sont opaques. Le même alphabet est reconnu en C17 et en Wasm.
   Aucun fragment de code, séparateur de réponse ou commentaire n'est admis. */
static bool symbole(const char *mot)
{
    if (*mot == '$') ++mot;
    if (!*mot) return false;
    mbstate_t etat = {0};
    size_t n = strlen(mot);
    bool initial = true;
    while (n) {
        wchar_t c;
        size_t lu = mbrtowc(&c, mot, n, &etat);
        if (!lu || lu > n) return false;
        if (!(c >= '0' && c <= '9') && !(c >= 'A' && c <= 'Z') &&
            !(c >= 'a' && c <= 'z') && !wcschr(
               L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюяАБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ", c)
            && (initial || !wcschr(L"_-'’ʼ", c))) return false;
        initial = false;
        mot += lu;
        n -= lu;
    }
    return true;
}

typedef struct {
    const char *reste, *mot;
    char *libre;
} Lecteur;

/* Les mots terminés par zéro occupent au plus deux octets par octet lu.
   Un mot trop long ou inconnu de la grammaire interrompt tout le bloc. */
static bool avancer(Lecteur *l)
{
    const char *s = l->reste + strspn(l->reste, espaces);
    size_t n = strcspn(s, " \t\r\n.,?");
    if (n > 63) return false;
    bool ponctuation = !n && *s;
    if (ponctuation) n = 1;
    l->mot = l->libre;
    memcpy(l->libre, s, n);
    l->libre[n] = 0;
    l->libre += n + 1;
    l->reste = s + n;
    return !n || ponctuation || symbole(l->mot);
}

static bool est(const Lecteur *l, const char *mot)
{
    return !strcmp(l->mot, mot);
}

static bool lire_motif(Lecteur *l, Motif *m)
{
    m->negatif = est(l, "не") || est(l, "Не");
    if (m->negatif && !avancer(l)) return false;
    while (*l->mot && !strchr(".,?", *l->mot) && !est(l, "і")) {
        if (m->n == PLACES || est(l, "Якщо") || est(l, "то") || est(l, "Чи") ||
            est(l, "Не") || est(l, "не")) return false;
        m->mots[m->n++] = l->mot;
        if (!avancer(l)) return false;
    }
    return m->n != 0;
}

static unsigned chercher(const Liens *e, const char *nom)
{
    unsigned i = 0;
    while (i < e->n && strcmp(e->noms[i], nom)) ++i;
    return i;
}

/* Une conclusion ne peut introduire aucune variable libre. Cela exclut
   aussi les variables dans un fait initial. Les questions restent séparées. */
static bool sure(const PhraseRelation *p)
{
    Liens e = {0};
    for (unsigned i = 0; i <= p->n; ++i) {
        const Motif *m = i < p->n ? &p->conditions[i] : &p->conclusion;
        for (unsigned j = 0; j < m->n; ++j) {
            const char *x = m->mots[j];
            if (*x != '$' || chercher(&e, x) < e.n) continue;
            if (e.n == VARIABLES || (i == p->n && !p->question)) return false;
            e.noms[e.n++] = x;
        }
    }
    return true;
}

static bool lire_phrase(Lecteur *l, PhraseRelation *p)
{
    p->question = est(l, "Чи");
    if (p->question && !avancer(l)) return false;
    if (!p->question && est(l, "Якщо")) {
        do {
            if (p->n == CONDITIONS || !avancer(l) || !lire_motif(l, &p->conditions[p->n++]))
                return false;
        } while (est(l, "і"));
        if (!est(l, ",") || !avancer(l) || !est(l, "то") || !avancer(l)) return false;
    }
    return lire_motif(l, &p->conclusion) && est(l, p->question ? "?" : ".") && sure(p);
}

bool lier_mots(const Motif *m, const Motif *f, Liens *e)
{
    if (m->n != f->n) return false;
    for (unsigned i = 0; i < m->n; ++i) {
        const char *x = m->mots[i], *y = f->mots[i];
        if (*x != '$') {
            if (strcmp(x, y)) return false;
        } else {
            unsigned k = chercher(e, x);
            if (k < e->n) {
                if (strcmp(e->valeurs[k], y)) return false;
            } else {
                if (k == VARIABLES) return false;
                e->noms[k] = x;
                e->valeurs[e->n++] = y;
            }
        }
    }
    return true;
}

bool instancier(Motif *m, const Liens *e)
{
    for (unsigned i = 0; i < m->n; ++i) {
        if (*m->mots[i] != '$') continue;
        unsigned k = chercher(e, m->mots[i]);
        if (k == e->n) return false;
        m->mots[i] = e->valeurs[k];
    }
    return true;
}

unsigned indice_fait(const Relations *r, const Motif *m)
{
    for (unsigned i = 0; i < r->faits; ++i) {
        const Motif *f = &r->etapes[i].fait;
        if (f->negatif != m->negatif || f->n != m->n) continue;
        unsigned j = 0;
        while (j < m->n && !strcmp(m->mots[j], f->mots[j])) ++j;
        if (j == m->n) return i;
    }
    return FAITS;
}

/* Parcourir uniquement les faits déjà établis. Revenir aux liaisons du
   préfixe avant chaque essai, y compris après un échec en milieu de motif. */
static bool joindre(Relations *r, EtapeRelation *t, unsigned k, Liens *e,
                    unsigned premier, unsigned avant,
                    VisiteRelation visite, void *contexte)
{
    const PhraseRelation *p = &r->phrases[t->phrase];
    if (k == p->n) {
        t->fait = p->conclusion;
        if (!instancier(&t->fait, e)) return false;
        if (visite) return visite(contexte, t);
        if (indice_fait(r, &t->fait) != FAITS) return true;
        if (r->faits == FAITS) return false;
        r->etapes[r->faits++] = *t;
        return true;
    }
    const Motif *m = &p->conditions[k];
    unsigned n = e->n;
    for (unsigned i = premier; i < avant; ++i) {
        if (r->essais == r->limite) return false;
        ++r->essais;
        const Motif *f = &r->etapes[i].fait;
        e->n = n;
        if (m->negatif != f->negatif || !lier_mots(m, f, e)) continue;
        t->appuis[k] = i;
        if (!joindre(r, t, k + 1, e, 0, avant, visite, contexte)) return false;
    }
    e->n = n;
    return true;
}

bool visiter_relations(Relations *r, VisiteRelation visite, void *contexte)
{
    r->essais = 0;
    for (unsigned i = 0; i < r->n; ++i) {
        if (r->phrases[i].question) continue;
        EtapeRelation t = {.phrase = i};
        Liens e = {0};
        if (!joindre(r, &t, 0, &e, 0, r->faits, visite, contexte)) return false;
    }
    return true;
}

bool saturer_relations(Relations *r, unsigned budget)
{
    unsigned debut_tour = 0;
    r->tours = r->faits = r->essais = 0;
    r->limite = budget < ESSAIS ? budget : ESSAIS;
    for (;;) {
        unsigned avant = r->faits;
        for (unsigned i = 0; i < r->n; ++i) {
            const PhraseRelation *p = &r->phrases[i];
            if (p->question || (!p->n && r->tours)) continue;
            EtapeRelation t = {.phrase = i};
            Liens e = {0};
            /* Les règles à une condition ne relisent que les faits
               du dernier tour. Les jointures conservent le préfixe. */
            unsigned premier = p->n == 1 ? debut_tour : 0;
            if (!joindre(r, &t, 0, &e, premier, avant, NULL, NULL)) return false;
        }
        if (avant == r->faits) return true;
        debut_tour = avant;
        ++r->tours;
    }
}

static bool ajouter(Relations *r, unsigned question, Liens e, unsigned oui, unsigned non)
{
    if (r->total == REPONSES) return false;
    r->reponses[r->total++] = (Reponse){e, question, oui, non};
    return true;
}

static bool interroger(Relations *r)
{
    for (unsigned i = 0; i < r->n; ++i) {
        if (!r->phrases[i].question) continue;
        unsigned debut_reponses = r->total;
        const Motif *m = &r->phrases[i].conclusion;
        for (unsigned j = 0; j < r->faits; ++j) {
            Motif f = r->etapes[j].fait;
            Liens e = {0};
            if (!lier_mots(m, &f, &e)) continue;
            f.negatif = !f.negatif;
            unsigned autre = indice_fait(r, &f);
            if (autre < j) continue;
            bool oui = r->etapes[j].fait.negatif == m->negatif;
            if (!ajouter(r, i, e, oui ? j : autre, oui ? autre : j)) return false;
        }
        if (r->total == debut_reponses && !ajouter(r, i, (Liens){0}, FAITS, FAITS))
            return false;
    }
    return true;
}

static int lire_bloc(Relations *r, const char *texte, size_t taille, char *mots, bool bibliotheque)
{
    if (!est_relations(texte, taille) || memchr(texte, 0, taille)) return 2;
    char *copie = malloc(taille + 1);
    if (!copie) return 5;
    int code = 0;
    memcpy(copie, texte, taille);
    copie[taille] = 0;
    Lecteur l = {.reste = copie + debut(texte, taille) + sizeof titre - 1, .libre = mots};
    do {
        if (!avancer(&l)) { code = 2; break; }
        if (!*l.mot && r->n) break;
        if (r->n == ENONCES || !lire_phrase(&l, &r->phrases[r->n])) { code = 2; break; }
        if (bibliotheque && !r->phrases[r->n].n) { code = 2; break; }
        ++r->n;
    } while (true);
    if (code) fprintf(stderr, "Bloc de relations incorrect, phrase %u. Vérifier les variables et la ponctuation.\n", r->n + 1);
    free(copie);
    return code;
}

/* Exporter uniquement les règles écrites. Le processus appelant ne publie
   ce flux qu'après validation du texte par Lean. */
int compiler_bibliotheque(FILE *sortie, const char *texte, size_t taille, FILE *export)
{
    if (!est_relations(texte, taille)) return 2;
    int code = memchr(texte, 0, taille) ? 2 : produire_texte(sortie, texte, taille, false);
    if (code == 2) fputs("Bloc de relations UTF-8 attendu, au plus 16 000 unités UTF-16.\n", stderr);
    if (code) return code;
    Relations *r = calloc(1, sizeof *r);
    char *mots = malloc(2 * taille + 1);
    if (!r || !mots) { code = 5; goto fin; }
    code = lire_bloc(r, texte, taille, mots, false);
    if (code) goto fin;
    if (export) {
        unsigned n = 0;
        fprintf(export, "%s\n", titre);
        for (unsigned i = 0; i < r->n; ++i) if (r->phrases[i].n) {
            ecrire_regle(export, &r->phrases[i]);
            ++n;
        }
        if (!n) {
            fputs("Aucune règle explicite à exporter.\n", stderr);
            code = 2;
            goto fin;
        }
    }
    if (!saturer_relations(r, ESSAIS) || !interroger(r)) {
        fputs("Limite des relations atteinte. Aucune réponse partielle.\n", stderr);
        code = 3;
    } else code = emettre_relations(sortie, r);
fin:
    free(mots);
    free(r);
    return code;
}

int compiler_relations(FILE *sortie, const char *texte, size_t taille)
{
    return compiler_bibliotheque(sortie, texte, taille, NULL);
}

#ifndef __wasm__
/* L'atelier lit les fichiers choisis par l'utilisateur en JavaScript. */
/* Valider le fichier à part, avant de rendre les règles visibles dans le
   texte effectivement transmis à Lean. Aucun code Lean n'est importé. */
int importer_regles(const char *chemin, char *texte, size_t *taille, size_t capacite)
{
    if (!est_relations(texte, *taille) || *taille >= capacite) return 2;
    FILE *f = fopen(chemin, "rb");
    if (!f) { perror(chemin); return 5; }
    char *bloc = malloc(capacite);
    int code = 5;
    size_t n = bloc ? fread(bloc, 1, capacite, f) : 0;
    bool erreur = ferror(f);
    if (fclose(f) || erreur || !bloc) { free(bloc); return 5; }
    Relations *r = calloc(1, sizeof *r);
    char *mots = malloc(2 * n + 1);
    if (r && mots) {
        code = n == capacite ? 2 : lire_bloc(r, bloc, n, mots, true);
        if (!code) {
            size_t i = debut(bloc, n) + sizeof titre - 1;
            if (n - i >= capacite - *taille) code = 2;
            else {
                texte[(*taille)++] = '\n';
                memcpy(texte + *taille, bloc + i, n - i);
                *taille += n - i;
            }
        }
        if (code == 2) fputs("Bibliothèque de règles ukrainiennes attendue.\n", stderr);
    }
    free(r);
    free(mots);
    free(bloc);
    return code;
}
#endif

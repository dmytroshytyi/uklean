/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une catégorie reçoit un poids dans l'unité de la question. Un effectif
   désigne cette catégorie par son nom, son adjectif ou l'action répétée.
   Identifier les couples avant de calculer permet d'inverser leur ordre. */
enum { MAX_QUANTITES = 24 };
typedef struct {
    int pos, fin, debut, limite, acteur;
    char valeur[16];
    bool poids, relatif, utilise, retrait, initial;
} Quantite;

typedef struct {
    Ligne ligne;
    const char *mot[MOTS];
    char lemme[MOTS][64];
    int n, question, unite, nb, acteurs, cible, categorie;
    char noms[MAX_QUANTITES+1][64];
    bool ecart;
    Quantite q[MAX_QUANTITES];
} Bareme;

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (k == n && !memcmp(s,liste,k)) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static const char *mot(const Bareme *b, int i)
{
    return i >= 0 && i < b->n ? b->mot[i] : "";
}

static bool contient(const Bareme *b, int a, int z, const char *liste)
{
    for (int i = a; i < z; ++i)
        if (est(mot(b,i),liste)) return true;
    return false;
}

/* VESUM fournit les noms. Pour les adjectifs substantivés, comparer le
   radical après retrait des marques de genre, nombre et cas. */
static size_t radical(const char *s, bool action)
{
    static const char *const verbes[] = {
        "нулися","нулася","нувся","илися","ався","ився","ання","ення","іння",
        "ала","ила","яли","али","или","ив","ав","ло","ла","ли",NULL
    };
    static const char *const flexions[] = {
        "ого","ому","ими","іми","их","іх","ий","ій","ою","ів","у","а","е","о","і","и","ю","я",NULL
    };
    size_t n = strlen(s);
    for (const char *const *f = action ? verbes : flexions; *f; ++f) {
        size_t k = strlen(*f);
        if (n >= k+6 && !strcmp(s+n-k,*f)) return n-k;
    }
    return n;
}

static bool meme(const Bareme *b, int a, int z, bool action)
{
    if (a < 0 || z < 0 || a >= b->n || z >= b->n) return false;
    const char *x = b->mot[a], *y = b->mot[z];
    if (!strcmp(x,y) || !strcmp(x,b->lemme[z]) || !strcmp(y,b->lemme[a])) return true;
    if (*b->lemme[a] && !strcmp(b->lemme[a],b->lemme[z])) return true;
    size_t n = radical(x,action);
    return n >= 6 && n == radical(y,action) && !memcmp(x,y,n);
}

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

/* Un paramètre par nombre écrit en chiffres. Le compilateur de formules
   lit les valeurs réelles sur le texte original, y compris les décimales. */
static bool separer(Bareme *b, const char *texte, size_t taille)
{
    char s[LONGUEUR];
    size_t k = 0;
    for (size_t i = 0; i < taille;) {
        if (k+2 >= sizeof s) return false;
        char c = texte[i++];
        if (c == '-' && i < taille && chiffre(texte[i])) return false;
        if (chiffre(c)) {
            while (i < taille && chiffre(texte[i])) ++i;
            if (i+1 < taille && strchr(".,",texte[i]) && chiffre(texte[i+1])) {
                ++i;
                while (i < taille && chiffre(texte[i])) ++i;
            }
            c = '1';
        } else if (i < taille && (unsigned char)c == 0xc2 &&
                   ((unsigned char)texte[i] == 0xab || (unsigned char)texte[i] == 0xbb)) {
            ++i;
            c = ' ';
        } else if (strchr(";!?.:\n\r",c)) c = ',';
        else if (c == '"') c = ' ';
        s[k++] = c;
    }
    s[k] = 0;
    if (normaliser_calcul(s,&b->ligne)) return false;
    b->question = -1;
    char *suite = NULL;
    for (char *m = strtok_r(b->ligne.texte," ",&suite); m; m = strtok_r(NULL," ",&suite)) {
        if (b->n == MOTS || est(m,"+ * / не безкоштовно або чи кілька декілька невідомо замість половина")) return false;
        if (est(m,"скільки який яка яку яке якій визнач визначте обчисли обчисліть")) {
            if (b->question >= 0) return false;
            b->question = b->n;
        }
        b->mot[b->n++] = m;
    }
    if (b->question < 0 || contient(b,b->question,b->n,"різниця різницю окремо порівну")) return false;
    b->ecart = est(mot(b,b->question-1),"на") && est(mot(b,b->question),"скільки");
    if (b->ecart != contient(b,b->question,b->n,"менше більше")) return false;
    b->unite = b->question+1;
    while (est(mot(b,b->unite),"мій мого її він я його моя це їхній їх загалом всього разом усього загальний загальна підсумковий кінцевий"))
        ++b->unite;
    if (b->unite >= b->n || est(mot(b,b->unite),", 1")) return false;
    return true;
}

static bool limite(const char *s)
{
    return est(s,", і й та а але якщо");
}

static bool relever(Bareme *b)
{
    int slot = 0;
    for (int i = 0; i < b->n; ++i) {
        unsigned v = 0;
        bool relatif = est(b->mot[i],"вдвічі удвічі втричі утричі") && est(mot(b,i+1),"більше");
        int lus = relatif ? 2 : (int)lire_numeral(b->mot+i,(unsigned)(b->n-i),&v);
        if (!lus) continue;
        /* « За одну ... » introduit un tarif unitaire. */
        if (v == 1 && !chiffre(b->mot[i][0]) &&
            (est(mot(b,i-1),"за на для") || contient(b,i+1,i+4,"коштує дає додає приносить займає триває - ="))) continue;
        if (b->nb == MAX_QUANTITES) return false;
        Quantite *q = &b->q[b->nb++];
        q->pos = i;
        q->fin = i+lus;
        q->relatif = relatif;
        if (relatif) strcpy(q->valeur,est(b->mot[i],"вдвічі удвічі") ? "2" : "3");
        else if (chiffre(b->mot[i][0])) q->valeur[0] = (char)('a'+slot++);
        else snprintf(q->valeur,sizeof q->valeur,"%u",v);
        i += lus-1;
    }
    if (b->nb < 4) return false;
    for (int i = 0; i < b->n; ++i)
        for (const char *r = "mfsl"; *r; ++r)
            if (nom_vesum(b->mot[i],*r,b->lemme[i])) break;
    int directs = 0, regles = 0, effectifs = 0;
    for (int i = 0; i < b->nb; ++i) {
        Quantite *q = &b->q[i];
        int avant = i ? b->q[i-1].fin : 0;
        int apres = i+1 < b->nb ? b->q[i+1].pos : b->n;
        q->debut = q->pos;
        while (q->debut > avant && !limite(mot(b,q->debut-1))) --q->debut;
        q->limite = q->fin;
        while (q->limite < apres && !limite(mot(b,q->limite))) ++q->limite;
        bool axe = contient(b,q->fin,q->limite,"уперед вперед назад ліворуч праворуч");
        bool explicite = meme(b,q->fin,b->unite,false) || meme(b,q->pos-1,b->unite,false);
        bool ellipse = q->fin == q->limite || est(mot(b,q->fin),"за");
        q->poids = explicite || ellipse || axe || q->relatif;
        if (!q->poids) { ++effectifs; continue; }
        if (explicite) ++directs;
        q->initial = !est(mot(b,q->pos-1),"- =") &&
            contient(b,q->debut,q->pos,"спочатку початку старті мав мала було мався стоїть стартує");
        q->retrait = contient(b,q->debut,q->pos,"забирає забирають віднімає віднімають знімає зменшує відбирає знімають списують зняли відняли втрачає мінус") ||
                     contient(b,q->fin,q->limite,"назад ліворуч");
        bool reprise = i && ellipse && b->q[i-1].poids && q->debut < q->pos;
        if (!q->initial && (reprise || contient(b,q->debut,q->pos,"за на для кожне кожну кожен кожна по дає дають нараховує нараховують додає приносить триває коштує займає потрібно треба досить вимагає складає становить оцінюється дорівнює має важить - =") ||
                            contient(b,q->fin,q->limite,"за") || q->retrait)) ++regles;
    }
    return directs && regles >= 2 && effectifs >= 2;
}

/* Indexer les personnes par leur prénom VESUM, y compris au génitif. */
static int personne(Bareme *b, int i)
{
    char nom[64];
    const char *s = mot(b,i);
    bool possession = est(mot(b,i-1),"у в для від");
    if (!(possession && nom_vesum(s,'p',nom)) && !nom_vesum(s,'n',nom)) return 0;
    for (int j = 1; j <= b->acteurs; ++j)
        if (!strcmp(nom,b->noms[j])) return j;
    if (b->acteurs == MAX_QUANTITES) return -1;
    strcpy(b->noms[++b->acteurs],nom);
    return b->acteurs;
}

/* Identifier le sous-ensemble demandé sans écarter les autres contraintes. */
static bool selection(Bareme *b)
{
    if (b->question <= b->q[b->nb-1].pos) return !b->ecart;
    int acteur = 0;
    for (int i = 0; i < b->nb; ++i) {
        Quantite *q = &b->q[i];
        if (q->poids) continue;
        for (int j = q->debut; j < q->pos; ++j) {
            int p = personne(b,j);
            if (p < 0) return false;
            if (p) acteur = p;
        }
        q->acteur = acteur;
    }
    int connus = b->acteurs;
    for (int j = b->unite+1; j < b->n; ++j) {
        if (est(mot(b,j-1),"за на для")) {
            for (int i = 0; i < b->nb; ++i) {
                if (b->q[i].poids || !meme(b,b->q[i].fin,j,false)) continue;
                if (b->categorie) return false;
                b->categorie = j;
            }
        }
        int p = personne(b,j);
        if (p < 0 || p > connus) return false;
        if (!p || b->ecart) continue;
        if (b->cible && b->cible != p) return false;
        b->cible = p;
    }
    if (b->ecart && (connus != 2 || b->categorie)) return false;
    return true;
}

/* Une catégorie précède le poids dans « за X дають N » et le suit dans
   « N за X ». Une répétition exprimée en « рази » reprend le verbe. */
static bool correspond(const Bareme *b, const Quantite *q, const Quantite *compte)
{
    bool action = est(mot(b,compte->fin),"раз рази разів");
    int cle = action ? compte->pos-1 : compte->fin;
    for (int i = q->debut; i < q->pos; ++i)
        if (meme(b,cle,i,action)) return true;
    for (int i = q->fin; i+1 < q->limite; ++i)
        if (est(mot(b,i),"за на") && meme(b,cle,i+1,action)) return true;
    return false;
}

int poids(const char *texte, size_t taille, Ligne *f)
{
    if (!texte || !f || !taille || memchr(texte,0,taille)) return 2;
    Bareme b = {0};
    if (!separer(&b,texte,taille) || !relever(&b) || !selection(&b)) return 2;
    int depart = -1, precedent = -1, signe = 1;
    for (int i = 0; i < b.nb; ++i) {
        Quantite *q = &b.q[i];
        if (!q->poids) continue;
        if (q->initial) {
            if (depart >= 0) return 2;
            depart = i;
            continue;
        }
        if (q->relatif) {
            if (precedent < 0 || b.q[precedent].relatif) return 2;
            char facteur[16];
            snprintf(facteur,sizeof facteur,"%.1s*%.8s",q->valeur,b.q[precedent].valeur);
            strcpy(q->valeur,facteur);
        }
        precedent = i;
    }
    if (depart >= 0 && contient(&b,0,b.n,"коштує коштують витрачає витрачають") &&
        contient(&b,b.question,b.n,"залишиться залишилося залишилось")) signe = -1;

    if (depart >= 0 && (b.cible || b.categorie || b.ecart)) return 2;
    char expression[LONGUEUR];
    size_t k = (size_t)snprintf(expression,sizeof expression,"%s",depart < 0 ? "" : b.q[depart].valeur);
    for (int i = 0; i < b.nb; ++i) {
        Quantite *compte = &b.q[i];
        if (compte->poids) continue;
        Quantite *choix = NULL;
        for (int j = 0; j < b.nb; ++j) {
            Quantite *q = &b.q[j];
            if (!q->poids || q->initial || !correspond(&b,q,compte)) continue;
            /* Un tarif « N objets по P » appartient au lot contigu. */
            if (j && j != i+1 && !b.q[j-1].poids && q->debut == b.q[j-1].fin &&
                est(mot(&b,q->pos-1),"по")) continue;
            if (choix) return 2;
            choix = q;
        }
        /* Plusieurs personnes peuvent bénéficier du même barème. */
        if (!choix || (choix->utilise && b.acteurs < 2)) return 2;
        choix->utilise = true;
        if ((b.ecart || b.cible) && !compte->acteur) return 2;
        if (b.cible && compte->acteur != b.cible) continue;
        if (b.categorie && !meme(&b,compte->fin,b.categorie,false)) continue;
        if (k+36 >= sizeof expression) return 2;
        bool moins = choix->retrait || signe < 0;
        if (b.ecart && compte->acteur == 2) moins = !moins;
        const char *op = moins ? "-" : k ? "+" : "";
        k += (size_t)snprintf(expression+k,sizeof expression-k,"%s%s*%s",op,compte->valeur,choix->valeur);
    }
    for (int i = 0; i < b.nb; ++i) {
        Quantite *q = &b.q[i];
        if (!q->poids || q->initial || q->utilise) continue;
        if (!contient(&b,q->debut,q->pos,"зняли відняли") || k+18 >= sizeof expression) return 2;
        k += (size_t)snprintf(expression+k,sizeof expression-k,"-%s",q->valeur);
    }
    if (!k || k+6 >= sizeof f->texte) return 2;
    if (b.ecart) {
        memcpy(f->texte,"abs(",4);
        memcpy(f->texte+4,expression,k);
        strcpy(f->texte+k+4,")");
    } else strcpy(f->texte,expression);
    return 0;
}

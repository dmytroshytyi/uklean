/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une quantité est un nombre d'unités, éventuellement par unité de référence.
   Exemple : гривень / годину, годин / день, днів / тиждень. */
enum { AUCUNE, MINUTE, HEURE, JOUR, SEMAINE, MOIS, AN, USD, UAH, EUR,
       DOUZAINE, PIECE, OBJET, MAXIMUM = 10 };
typedef struct {
    char valeur[12];
    int unite, par, debut, fin;
} Quantite;
typedef struct {
    const char *m[MOTS];
    int n, question, cible, periode, nb, devise, noms;
    char objets[MAXIMUM][64];
    Quantite q[MAXIMUM];
} LectureVente;

static bool est(const char *s, const char *liste)
{
    size_t n = strlen(s);
    while (*liste) {
        size_t k = strcspn(liste, " ");
        if (n == k && !memcmp(s, liste, k)) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static const char *mot(const LectureVente *p, int i)
{
    return i >= 0 && i < p->n ? p->m[i] : "";
}

static bool contient(const LectureVente *p, int i, int fin, const char *liste)
{
    for (; i < fin; ++i) if (est(mot(p, i), liste)) return true;
    return false;
}

static bool duree(int u) { return u >= MINUTE && u <= AN; }
static bool argent(int u) { return u >= USD && u <= EUR; }

static int unite(LectureVente *p, const char *s)
{
    static const char *const formes[] = {
        "", "хвилина хвилини хвилин хвилину хв",
        "годину година години годин год", "день дні днів дня добу доби діб",
        "тиждень тижні тижнів тижня", "місяць місяця місяці місяців", "рік року роки років",
        "долар долари доларів долара usd", "гривня гривні гривень гривню грн uah",
        "євро eur", "дюжину дюжин дюжини", "штуку одиницю"
    };
    for (int i = MINUTE; i < OBJET; ++i) if (est(s, formes[i])) return i;
    char nom[64];
    if (!nom_vesum(s, 'm', nom) && !nom_vesum(s, 'f', nom) &&
        !nom_vesum(s, 's', nom) && !nom_vesum(s, 'l', nom)) return 0;
    for (int i = 0; i < p->noms; ++i)
        if (!strcmp(nom, p->objets[i])) return OBJET+i;
    if (p->noms == MAXIMUM) return 0;
    strcpy(p->objets[p->noms], nom);
    return OBJET+p->noms++;
}

/* Chaque nombre décimal fournit un seul paramètre. Le compilateur relit
   sa valeur sur le texte original, y compris les décimales. */
static bool decouper(LectureVente *p, const char *texte, size_t taille, Ligne *ligne)
{
    char copie[LONGUEUR];
    size_t k = 0;
    for (size_t i = 0; i < taille;) {
        if (k+8 >= sizeof copie) return false;
        char c = texte[i++];
        if (c >= '0' && c <= '9') {
            while (i < taille && texte[i] >= '0' && texte[i] <= '9') ++i;
            if (i+1 < taille && (texte[i] == '.' || texte[i] == ',') &&
                texte[i+1] >= '0' && texte[i+1] <= '9') {
                ++i;
                while (i < taille && texte[i] >= '0' && texte[i] <= '9') ++i;
            }
            copie[k++] = '1';
        } else if (c == '$' || c == '%') {
            memcpy(copie+k, c == '$' ? " usd " : " pct ", 5);
            k += 5;
        } else copie[k++] = strchr(".!?:;\r\n", c) ? ',' : c;
    }
    copie[k] = 0;
    if (normaliser_calcul(copie, ligne)) return false;
    char *suite = NULL;
    p->question = -1;
    for (char *s = strtok_r(ligne->texte, " ", &suite); s; s = strtok_r(NULL, " ", &suite)) {
        if (p->n == MOTS || est(s, "не половину половина половини удвічі вдвічі менше "
                    "більше без окрім крім третину половиною подвоює заощадить - / + * =")) return false;
        if (est(s, "скільки")) {
            if (p->question >= 0) return false;
            p->question = p->n;
        }
        p->m[p->n++] = s;
    }
    return p->question >= 0;
}

static int frequence(const char *s)
{
    if (est(s, "щодня щоденно щоранку")) return JOUR;
    if (est(s, "щотижня")) return SEMAINE;
    if (est(s, "щомісяця")) return MOIS;
    if (est(s, "щогодини")) return HEURE;
    if (est(s, "щороку")) return AN;
    return 0;
}

static bool lire_taux(LectureVente *p)
{
    int slot = 0;
    for (int i = 0; i < p->n; ++i) {
        const char *s = mot(p,i);
        unsigned v = 0;
        int lus = (int)lire_numeral(p->m+i, (unsigned)(p->n-i), &v);
        if (!lus && est(s, "двох дві трьох чотирьох п'яти шести семи")) {
            v = est(s,"двох дві") ? 2 : est(s,"трьох") ? 3 : est(s,"чотирьох") ? 4 :
                est(s,"п'яти") ? 5 : est(s,"шести") ? 6 : 7;
            lus = 1;
        }
        if (!lus) continue;
        if (p->nb == MAXIMUM) return false;
        Quantite *q = &p->q[p->nb++];
        q->debut = i;
        if (*s == '1') q->valeur[0] = (char)('a'+slot++);
        else snprintf(q->valeur, sizeof q->valeur, "%u", v);
        i += lus-1;
        if (est(mot(p,q->debut-1), "usd")) {
            q->unite = USD;
            --q->debut;
        } else q->unite = unite(p, mot(p,i+1));
        q->fin = i+1+(int)(q->unite != 0 && !est(mot(p,q->debut), "usd"));
        if (argent(q->unite)) {
            if (p->devise && p->devise != q->unite) return false;
            p->devise = q->unite;
        }
        const char *apres = mot(p,q->fin);
        q->par = frequence(apres);
        if (est(apres, "за на кожну кожен кожного кожної")) {
            int j = q->fin+1;
            if (est(mot(p,j), "кожен кожну кожне кожний")) ++j;
            int u = unite(p,mot(p,j));
            if (duree(u) || (u >= DOUZAINE && est(apres,"за"))) q->par = u;
        }
    }
    if (p->nb > 1 && p->q[0].unite == JOUR && est(p->q[0].valeur,"1") &&
        est(mot(p,p->q[0].debut-1),"за") && !p->q[1].par) {
        --p->nb;
        memmove(p->q,p->q+1,(size_t)p->nb * sizeof *p->q);
        p->q[0].par = JOUR;
    }
    if (!p->nb || !slot) return false;
    /* Un sujet pluriel avec une quantité individuelle exige un effectif. */
    if (contient(p,0,p->question,"по") && contient(p,0,p->question,"їдять з'їдають отримують заробляють")
        && contient(p,p->question,p->n,"вони")) return false;
    int j = p->question + 1;
    if (contient(p,j,p->n,"першій другій третій першому другому третьому кожній кожному")) return false;
    if (est(mot(p,j), "всього загалом усього")) ++j;
    int cible = unite(p,mot(p,j));
    if (argent(cible) && cible != p->devise) return false;
    if (contient(p,j,p->n,"заробить заробляє заробив заробила отримає виручить виручила виручив грошей заплатить заплатив заплатила витратить"))
        p->cible = p->devise;
    else p->cible = cible;
    for (; j < p->n; ++j) {
        int f = frequence(mot(p,j));
        if (est(mot(p,j), "за на протягом")) {
            int u = unite(p,mot(p,j+1));
            if (duree(u)) f = u;
        }
        if (f) {
            if (p->periode && p->periode != f) return false;
            p->periode = f;
        }
    }
    return p->cible != 0;
}

/* Un mois ou une année ne fixe pas le nombre de jours travaillés. */
static int convertir(int unite_temps, int periode)
{
    if (unite_temps == periode) return 1;
    if (unite_temps == MINUTE && periode == HEURE) return 60;
    if (unite_temps == JOUR && periode == SEMAINE) return 7;
    if (unite_temps == MOIS && periode == AN) return 12;
    return 0;
}

/* La quantité disponible est vendue à la pièce ou à la douzaine.
   Chaque retrait doit suivre un verbe de consommation ou de don. */
static int vendre(LectureVente *p, Ligne *f)
{
    if (p->nb < 2 || !argent(p->cible)) return 2;
    int fin = p->nb-1;
    Quantite *base = p->q, *terme = &p->q[fin], *prix = terme;
    const char *repetitions = "";
    int periode = p->periode;
    if (duree(terme->unite) && !terme->par && terme->debut > p->question) {
        if (fin < 2 || periode) return 2;
        periode = terme->unite;
        repetitions = terme->valeur;
        prix = &p->q[--fin];
    }
    if (base->unite < OBJET || prix->unite != p->cible ||
        !contient(p,0,prix->debut,"продає продасть продав продала продають продали продаю")) return 2;
    if (prix->par != DOUZAINE && prix->par != PIECE && prix->par != base->unite &&
        !est(mot(p,prix->debut-1),"по") &&
        !contient(p,prix->fin,p->question,"кожне кожен кожну кожна")) {
        bool meme = false;
        for (int j = prix->fin+1; j < prix->fin+5; ++j)
            if (unite(p,mot(p,j)) == base->unite) meme = true;
        if (!meme || !est(mot(p,prix->fin),"за")) return 2;
    }
    int facteur = 1;
    if (periode) {
        int cycle = base->par;
        if (!cycle && contient(p,0,base->debut,"щодня щоденно")) cycle = JOUR;
        facteur = convertir(cycle,periode);
        if (!facteur) return 2;
    }
    char stock[160];
    strcpy(stock,base->valeur);
    if (fin > 1 && !contient(p,0,prix->debut,"решту залишок інші решта")) return 2;
    for (int i = 1; i < fin; ++i) {
        Quantite *q = &p->q[i];
        if ((q->unite && q->unite != base->unite) ||
            !contient(p,p->q[i-1].fin,q->debut,"їсть їдять з'їла з'їв з'їдає віддає дарує подарувала подарував "
                       "віддала віддав залишає залишила залишив використав використала використовує витрачає пече бере береже")) return 2;
        strcat(stock,"-");
        strcat(stock,q->valeur);
    }
    snprintf(f->texte,sizeof f->texte,"(%s)*%s%s%s%s%s",stock,prix->valeur,
             prix->par == DOUZAINE ? "/12" : "",*repetitions ? "*" : "",repetitions,
             facteur == 7 ? "*7" : facteur == 60 ? "*60" : facteur == 12 ? "*12" : "");
    return 0;
}

/* Une série de taux constitue un chemin si chaque unité intermédiaire
   admet exactement une continuation et si chaque donnée sert une fois. */
static int chaine(LectureVente *p, Ligne *f)
{
    int courant = p->cible, total = -1;
    bool utilise[MAXIMUM] = {false};
    int reste = p->nb;
    if (duree(courant)) {
        for (int i = 0; i < p->nb; ++i) {
            Quantite *q = &p->q[i];
            if (q->par || duree(q->unite)) continue;
            if (total >= 0) return 2;
            total = i;
        }
        if (total >= 0) {
            courant = p->q[total].unite;
            utilise[total] = true;
            --reste;
        }
    }
    char produit[192] = "";
    bool taux = false;
    while (reste) {
        int choix = -1, facteur = 1;
        for (int i = 0; i < p->nb; ++i) {
            if (utilise[i]) continue;
            int k = convertir(courant,p->q[i].unite);
            if (!k || (k != 1 && reste > 1)) continue;
            if (choix >= 0) return 2;
            choix = i;
            facteur = k;
        }
        if (choix < 0 || !courant) return 2;
        Quantite *q = &p->q[choix];
        if (*produit) strcat(produit,"*");
        strcat(produit,q->valeur);
        if (facteur == 60) strcat(produit,"*60");
        if (facteur == 7) strcat(produit,"*7");
        if (facteur == 12) strcat(produit,"*12");
        utilise[choix] = true;
        --reste;
        courant = q->par;
        if (courant) taux = true;
    }
    if (!taux) return 2;
    if (total >= 0) {
        if (courant != p->cible) return 2;
        snprintf(f->texte,sizeof f->texte,"%s/(%s)",p->q[total].valeur,produit);
    } else {
        int facteur = convertir(courant,p->periode);
        if (!facteur) return 2;
        if (facteur == 1) strcpy(f->texte,produit);
        else snprintf(f->texte,sizeof f->texte,"%s*%d",produit,facteur);
    }
    return 0;
}

int ventes(const char *texte, size_t taille, Ligne *formule)
{
    if (!texte || !formule || !taille || taille >= LONGUEUR || memchr(texte,0,taille)) return 2;
    LectureVente p = {0};
    Ligne ligne;
    if (!decouper(&p,texte,taille,&ligne) || !lire_taux(&p)) return 2;
    Quantite *a = p.q, *b = a+1, *c = b+1, *d = c+1;
    if (contient(&p,0,p.n,"pct прибуток знижка знижкою решти відсотків відсотки")) return 2;
    if (p.nb == 4 && a->unite == p.cible && c->unite == p.cible &&
        duree(a->par) && a->par == c->par && a->par == b->unite && c->par == d->unite &&
        !b->par && !d->par && d->debut < p.question) {
        bool ecart = contient(&p,p.question,p.n,"далі");
        if (!ecart && !contient(&p,p.question,p.n,"всього усього загалом разом")) return 2;
        snprintf(formule->texte,sizeof formule->texte,"%s%s*%s%c%s*%s%s",
                 ecart ? "abs(" : "",a->valeur,b->valeur,ecart ? '-' : '+',
                 c->valeur,d->valeur,ecart ? ")" : "");
        return 0;
    }
    if (!vendre(&p,formule)) return 0;
    /* Deux durées successives à une même cadence. */
    if (p.nb == 3 && a->unite == p.cible && duree(a->par) &&
        b->unite == a->par && c->unite == a->par && !b->par && !c->par &&
        c->debut < p.question && contient(&p,b->fin,c->debut,"ще додатково продовжує")
        && contient(&p,p.question,p.n,"всього загалом усього разом")) {
        snprintf(formule->texte,sizeof formule->texte,"%s*(%s+%s)",a->valeur,b->valeur,c->valeur);
        return 0;
    }
    /* Un prix par lot s'applique à la quantité totale, pas à une journée. */
    if (p.nb == 4 && duree(a->par) && a->par == d->unite && !d->par &&
        a->unite >= OBJET && b->unite == a->unite && !b->par && !c->par &&
        c->unite == p.cible && argent(c->unite) &&
        est(mot(&p,b->debut-1),"по") && est(mot(&p,c->debut-1),"за") &&
        contient(&p,p.question,p.n,"витратить заплатить")) {
        snprintf(formule->texte,sizeof formule->texte,"ceil(%s*%s/%s)*%s",
                 a->valeur,d->valeur,b->valeur,c->valeur);
        return 0;
    }
    /* Rattacher le prix à l'article explicitement nommé au singulier. */
    if (p.nb >= 2 && a->unite >= OBJET && !b->par && argent(b->unite) &&
        est(mot(&p,b->debut-1),"коштує коштував коштувала") &&
        unite(&p,mot(&p,b->debut-2)) == a->unite &&
        est(mot(&p,b->debut-3),"кожна кожний кожен кожне")) b->par = a->unite;
    /* Les répétitions indiquent combien de fois s'applique le premier lot. */
    if (p.nb >= 3 && a->unite >= OBJET && !a->par && duree(b->par) &&
        est(mot(&p,b->debut+1),"раз рази разів") && c->par == a->unite &&
        b->debut == a->fin) a->par = b->unite;
    if (p.nb == 2 && !a->par && !b->par && !p.periode && a->unite >= OBJET &&
        b->unite == p.cible && b->unite != a->unite && b->debut == a->fin+1 &&
        est(mot(&p,a->fin),"по")) b->par = a->unite;
    if (p.nb == 2 && !a->par && !b->par && !p.periode && a->unite >= OBJET &&
        b->unite == p.cible && b->unite != a->unite &&
        contient(&p,a->fin,b->debut,"кожний кожній кожен кожна кожне кожному")) {
        for (int i = a->fin; i < b->debut; ++i)
            if (unite(&p,mot(&p,i)) == a->unite) b->par = a->unite;
    }
    return chaine(&p,formule);
}

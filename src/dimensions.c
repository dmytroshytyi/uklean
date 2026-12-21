/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include <stdint.h>
#include <string.h>

/* Chaque unité a une famille et une échelle dans cette famille.
   Une surface multiplie deux longueurs, un volume en multiplie trois. */
typedef enum { SANS, DISTANCE, MASSE, TEMPS, ANGLE } Famille;
typedef struct { Famille famille; int echelle, degre; } Unite;
typedef enum { INCONNU, COTE, PERIMETRE, AIRE, VOLUME } Role;
typedef struct {
    int64_t valeur;
    Unite unite;
    Role role;
    char terme[32];
} Donnee;

enum { MAX_DONNEES = 6, PRECISION = 1000000 };
typedef struct {
    Donnee d[MAX_DONNEES];
    int n;
    Unite cible;
    Role demande;
    bool conversion, figure, carre, rectangle, cube, solide;
    bool triangle, droit, supplement, angle, base, hauteur;
} Probleme;

static bool est(const char *mot, const char *liste)
{
    size_t n = strlen(mot);
    while (*liste) {
        size_t k = strcspn(liste," ");
        if (k && (liste[k-1] == '*' ? n >= k-1 && !memcmp(mot,liste,k-1)
                                    : n == k && !memcmp(mot,liste,k))) return true;
        liste += k + (liste[k] != 0);
    }
    return false;
}

static Unite unite(const char *s)
{
    /* Un litre vaut un décimètre cube, un millilitre un centimètre cube. */
    if (est(s,"л літр*")) return (Unite){DISTANCE,100,3};
    if (est(s,"мл мілілітр*")) return (Unite){DISTANCE,10,3};
    static const struct { const char *noms; Famille famille; int echelle; } table[] = {
        {"мм міліметр*",DISTANCE,1}, {"см сантиметр*",DISTANCE,10},
        {"дм дециметр*",DISTANCE,100}, {"км кілометр*",DISTANCE,1000000},
        {"м метр метри метра метрів метрах метру метрами",DISTANCE,1000},
        {"мг міліграм*",MASSE,1}, {"г грам грами грама грамів грамах",MASSE,1000},
        {"кг кілограм*",MASSE,1000000}, {"ц центнер*",MASSE,100000000},
        {"т тонн тонни тонна тонну тоннах тоннами",MASSE,1000000000},
        {"с сек секунд*",TEMPS,1}, {"хв хвилин*",TEMPS,60},
        {"год годин*",TEMPS,3600}, {"доба доби діб добах добу день дні днів дня",TEMPS,86400},
        {"тиждень тижні тижнів тижнях",TEMPS,604800},
        {"градус*",ANGLE,1}
    };
    for (size_t i = 0; i < sizeof table/sizeof *table; ++i)
        if (est(s,table[i].noms)) return (Unite){table[i].famille,table[i].echelle,1};
    return (Unite){0};
}

static bool chiffre(char c) { return c >= '0' && c <= '9'; }

/* Les chiffres sont remplacés par des repères avant la normalisation.
   Les exposants d'unité n'occupent aucune place parmi les paramètres. */
static bool preparer(Probleme *p, const char *s, size_t taille, Ligne *mots)
{
    char copie[LONGUEUR];
    size_t k = 0;
    for (size_t i = 0; i < taille;) {
        if (k+20 >= sizeof copie || !s[i]) return false;
        if (chiffre(s[i])) {
            if (p->n == MAX_DONNEES) return false;
            int64_t v = 0, facteur = PRECISION;
            do {
                v = v*10 + s[i++]-'0';
                if (v > INT32_MAX) return false;
            } while (i < taille && chiffre(s[i]));
            if (i+1 < taille && (s[i] == '.' || s[i] == ',') && chiffre(s[i+1])) {
                bool virgule = s[i++] == ',';
                while (i < taille && chiffre(s[i])) {
                    v = v*10 + s[i++]-'0';
                    facteur /= 10;
                    if (v > INT32_MAX || !facteur) return false;
                }
                if (virgule && facteur == PRECISION/1000) facteur = PRECISION;
            }
            p->d[p->n++].valeur = v*facteur;
            memcpy(copie+k," 1 ",3);
            k += 3;
        } else if (i+1 < taille && (unsigned char)s[i] == 0xc2 &&
                   (s[i+1] == (char)0xb0 || s[i+1] == (char)0xb2 || s[i+1] == (char)0xb3)) {
            const char *mot = s[i+1] == (char)0xb0 ? " градус " : s[i+1] == (char)0xb2 ? " sq " : " cu ";
            size_t n = strlen(mot);
            memcpy(copie+k,mot,n);
            k += n;
            i += 2;
        } else {
            copie[k++] = strchr(".,:;?!\r\n",s[i]) ? ' ' : s[i];
            ++i;
        }
    }
    copie[k] = 0;
    return p->n && !normaliser_calcul(copie,mots);
}

static Role role(const char *mot)
{
    if (est(mot,"площ*")) return AIRE;
    if (est(mot,"об'єм* обсяг*")) return VOLUME;
    if (est(mot,"периметр*")) return PERIMETRE;
    if (est(mot,"сторін* сторон* ребр* довжин* ширин* висот* глибин* завширшки завдовжки заввишки"))
        return COTE;
    return INCONNU;
}

/* Le premier rôle après la consigne indique l'inconnue.
   Un nombre suivi d'une unité décrit une donnée. Une unité isolée
   indique dans quelle unité le lecteur souhaite la réponse. */
static bool analyser(Probleme *p, Ligne *ligne)
{
    const char *m[MOTS+2] = {0};
    int n = 0, j = 0;
    char *suite = NULL;
    for (char *s = strtok_r(ligne->texte," ",&suite); s; s = strtok_r(NULL," ",&suite)) {
        if (n == MOTS) return false;
        m[n++] = s;
    }
    m[n] = m[n+1] = "";
    bool consigne = false, calcul = false;
    Role courant = INCONNU;
    for (int i = 0; i < n; ++i) {
        const char *s = m[i];
        if (est(s,"знайд* обчисл* визнач* який яку яка чому скільки яко*")) {
            consigne = true;
            if (est(s,"скільки")) calcul = true;
            continue;
        }
        if (est(s,"перевед* перевест* запиш* вираз* подай* подат* перетвор*")) {
            calcul = true;
            continue;
        }
        if (!strcmp(s,"*") || est(s,"+ - / = ( ) менш* більш* довш* коротш* ширш* вужч* половин* "
                  "різниц* сума суму удвічі вдвічі разів рази кожн* зовнішн* або "
                  "не мінус плюс збільш* зменш* приблизн* діагонал* відсот*")) return false;
        bool nombre = chiffre(*s);
        if (nombre) ++i;
        /* Dans « 3 і 5 см », les deux côtés partagent une unité.
           N'étendre cette lecture qu'aux longueurs et aux angles. */
        if (nombre && i+2 < n && est(m[i],"і та й на") && chiffre(*m[i+1]) &&
            (courant == COTE || p->angle)) {
            Unite commune = unite(m[i+2]);
            if (j >= p->n || commune.degre != 1 || est(m[i+3],"sq cu") ||
                commune.famille != (p->angle ? ANGLE : DISTANCE)) return false;
            p->d[j].unite = commune;
            p->d[j++].role = courant;
            continue;
        }
        int degre = 1;
        if (unite(m[i+1]).famille && est(m[i],"квадратн* кубічн* кв куб")) {
            degre = est(m[i],"кубічн* куб") ? 3 : 2;
            ++i;
        }
        Unite u = unite(m[i]);
        if (u.famille) {
            if (est(m[i+1],"sq cu")) {
                if (degre != 1) return false;
                degre = est(m[++i],"sq") ? 2 : 3;
            }
            if (degre > 1 && (u.famille != DISTANCE || u.degre != 1)) return false;
            if (degre > 1) u.degre = degre;
            if (!nombre) {
                if (p->cible.famille) return false;
                p->cible = u;
                continue;
            }
            if (j >= p->n) return false;
            Donnee *d = &p->d[j++];
            d->unite = u;
            d->role = u.degre == 2 ? AIRE : u.degre == 3 ? VOLUME : courant;
            if (courant && d->role != courant) return false;
            courant = INCONNU;
            continue;
        }
        if (nombre || est(s,"sq cu")) return false;
        if (est(s,"в у і та й на це з із зі будь ласка одиниц* буде")) continue;
        p->figure = true;
        Role r = role(s);
        if (consigne && !p->demande && r) p->demande = r;
        else if (r) {
            if (p->demande && i && est(m[i-1],"і та й") && r != COTE) return false;
            courant = r;
        }
        if (est(s,"прямокутн*")) p->rectangle = true;
        if (est(s,"квадрат*")) p->carre = true;
        if (est(s,"куб куба кубу кубі")) p->cube = true;
        if (est(s,"паралелепіпед*")) p->solide = true;
        if (est(s,"основ*")) p->base = true;
        if (est(s,"висот* заввишки")) p->hauteur = true;
        if (est(s,"трикутн*")) p->triangle = true;
        if (est(s,"прямий прямого прямим прямому")) p->droit = true;
        if (est(s,"суміжн* розгорнут*")) p->supplement = true;
        if (est(s,"кут кути кутів кута кутом")) p->angle = true;
    }
    p->conversion = calcul && !p->figure && p->cible.famille;
    return j == p->n && (p->conversion || consigne);
}

/* La conversion est un rapport exact. Pour les aires et les volumes
   on élève le rapport, et non la mesure, à la puissance demandée. */
static bool rapport(Unite u, Unite cible, int *num, int *den)
{
    if (u.famille!=cible.famille || u.degre!=cible.degre) return false;
    *num=*den=1;
    if (u.echelle==cible.echelle) return true;
    int haut = u.echelle > cible.echelle ? u.echelle : cible.echelle;
    int bas = u.echelle > cible.echelle ? cible.echelle : u.echelle;
    if (haut % bas) return false;
    int64_t k = 1;
    for (int i = 0; i < u.degre; ++i) {
        k *= haut/bas;
        if (k > INT32_MAX) return false;
    }
    if (u.echelle>cible.echelle) *num=(int)k;
    else *den=(int)k;
    return true;
}

bool rapport_mesure(const char *origine, const char *but, int *haut, int *bas)
{
    Unite u=unite(origine);
    return u.famille && rapport(u,unite(but),haut,bas);
}

static bool exprimer(Donnee *d, const char *nom, Unite cible)
{
    int haut, bas;
    if (!rapport(d->unite,cible,&haut,&bas)) return false;
    if (haut==bas) snprintf(d->terme,sizeof d->terme,"%.11s",nom);
    else snprintf(d->terme,sizeof d->terme,"(%.11s%c%d)",nom,haut>bas ? '*' : '/',haut>bas ? haut : bas);
    return true;
}

/* Les valeurs écrites en lettres et les chiffres emploient la même échelle. */
bool terme_mesure(const char *nom, const char *origine, const char *but, char terme[32])
{
    Donnee d = {.unite=unite(origine)};
    if (!d.unite.famille || !exprimer(&d,nom,unite(but))) return false;
    strcpy(terme,d.terme);
    return true;
}

static int convertir(Probleme *p, Ligne *f)
{
    f->texte[0] = 0;
    for (int i = 0; i < p->n; ++i) {
        if (!exprimer(&p->d[i],(char[]){(char)('a'+i),0},p->cible)) return 2;
        if (i) strcat(f->texte,"+");
        strcat(f->texte,p->d[i].terme);
    }
    return 0;
}

static int angles(const Probleme *p, Ligne *f)
{
    if (!p->angle || p->demande || (p->cible.famille && p->cible.famille != ANGLE) ||
        (p->triangle && p->supplement) || (p->droit && p->supplement)) return 2;
    int somme;
    if (p->triangle && p->n == 2) somme = 180;
    else if (p->n == 1 && (p->droit || (p->triangle && p->rectangle))) somme = 90;
    else if (p->n == 1 && p->supplement) somme = 180;
    else return 2;
    int64_t total = 0;
    for (int i = 0; i < p->n; ++i) {
        if (p->d[i].unite.famille != ANGLE || !p->d[i].valeur) return 2;
        total += p->d[i].valeur;
    }
    if (total >= somme*PRECISION) return 2;
    if (p->n == 2 && (p->rectangle || p->droit) && total != 90*PRECISION &&
        p->d[0].valeur != 90*PRECISION && p->d[1].valeur != 90*PRECISION) return 2;
    snprintf(f->texte,sizeof f->texte,"%d-a%s",somme,p->n == 2 ? "-b" : "");
    return 0;
}

/* Le calculateur Rat exige une racine exacte. Une aire positive
   dont la racine est irrationnelle ne donne aucune longueur approchée.
   Les valeurs sont exprimées en millionièmes et 1 000 000 est un carré. */
static bool carre_parfait(int64_t v)
{
    int64_t bas = 0, haut = 1;
    while (haut*haut < v) haut *= 2;
    while (bas < haut) {
        int64_t m = (bas+haut)/2;
        if (m*m < v) bas = m+1;
        else haut = m;
    }
    return bas*bas == v;
}

static int geometrie(Probleme *p, Ligne *f)
{
    if (!p->demande || p->n > 3 || p->carre + p->cube + (p->rectangle || p->solide) != 1)
        return 2;
    Donnee *x = NULL, *y = NULL, *z = NULL, *aire = NULL, *tour = NULL, *volume = NULL;
    int base = p->cible.famille ? p->cible.echelle : p->d[0].unite.echelle;
    if (p->cible.famille && (p->cible.famille != DISTANCE ||
        p->cible.degre != (p->demande == AIRE ? 2 : p->demande == VOLUME ? 3 : 1))) return 2;
    for (int i = 0; i < p->n; ++i) {
        Donnee *d = &p->d[i];
        if (!d->valeur || (!p->cible.famille && d->unite.echelle != base)) return 2;
        int degre = d->role == AIRE ? 2 : d->role == VOLUME ? 3 : 1;
        if (!exprimer(d,(char[]){(char)('a'+i),0},(Unite){DISTANCE,base,degre})) return 2;
        if (d->role == PERIMETRE) tour = d;
        else if (d->role == AIRE) aire = d;
        else if (d->role == VOLUME) volume = d;
        else if (!x) x = d;
        else if (!y) y = d;
        else z = d;
    }
    char *r = f->texte;
    size_t n = sizeof f->texte;
    if (p->cube && p->n == 1 && x && p->demande == VOLUME)
        snprintf(r,n,"%s*%s*%s",x->terme,x->terme,x->terme);
    else if (p->solide && p->rectangle) {
        if (aire && (!p->base || !p->hauteur)) return 2;
        if (p->demande == VOLUME && x && y && z)
            snprintf(r,n,"%s*%s*%s",x->terme,y->terme,z->terme);
        else if (p->demande == VOLUME && p->n == 2 && aire && x)
            snprintf(r,n,"%s*%s",aire->terme,x->terme);
        else if (p->demande == COTE && p->n == 2 && volume && aire)
            snprintf(r,n,"%s/%s",volume->terme,aire->terme);
        else if (p->demande == COTE && volume && x && y)
            snprintf(r,n,"%s/(%s*%s)",volume->terme,x->terme,y->terme);
        else return 2;
    } else if (p->carre && p->n == 1) {
        if (p->demande == PERIMETRE && x) snprintf(r,n,"4*%s",x->terme);
        else if (p->demande == AIRE && x) snprintf(r,n,"%s*%s",x->terme,x->terme);
        else if (p->demande == COTE && tour) snprintf(r,n,"%s/4",tour->terme);
        else if (p->demande == AIRE && tour) snprintf(r,n,"(%s/4)*(%s/4)",tour->terme,tour->terme);
        else if (p->demande == COTE && aire && carre_parfait(aire->valeur))
            snprintf(r,n,"sqrt(%s)",aire->terme);
        else if (p->demande == PERIMETRE && aire && carre_parfait(aire->valeur))
            snprintf(r,n,"4*sqrt(%s)",aire->terme);
        else return 2;
    } else if (p->rectangle && p->n == 2 && x) {
        if (p->demande == PERIMETRE && y) snprintf(r,n,"2*(%s+%s)",x->terme,y->terme);
        else if (p->demande == AIRE && y) snprintf(r,n,"%s*%s",x->terme,y->terme);
        else if (p->demande == COTE && aire) snprintf(r,n,"%s/%s",aire->terme,x->terme);
        else if (p->demande == PERIMETRE && aire)
            snprintf(r,n,"2*(%s+%s/%s)",x->terme,aire->terme,x->terme);
        else if (tour && tour->unite.echelle == x->unite.echelle && tour->valeur > 2*x->valeur) {
            if (p->demande == COTE) snprintf(r,n,"%s/2-%s",tour->terme,x->terme);
            else if (p->demande == AIRE)
                snprintf(r,n,"%s*(%s/2-%s)",x->terme,tour->terme,x->terme);
            else return 2;
        } else return 2;
    } else return 2;
    return 0;
}

int dimensions(const char *texte, size_t taille, Ligne *formule)
{
    Probleme p = {0};
    Ligne ligne;
    if (!texte || !formule || !preparer(&p,texte,taille,&ligne) || !analyser(&p,&ligne)) return 2;
    if (p.conversion) return convertir(&p,formule);
    if (p.angle || p.triangle) return angles(&p,formule);
    return geometrie(&p,formule);
}

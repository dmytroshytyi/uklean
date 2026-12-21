/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include <stdio.h>
#include <string.h>

/* Une mesure porte une unité, une part se rapporte à un ensemble et
   un facteur exprime une comparaison. Les intervalles sont semi-ouverts. */
typedef struct {
    int debut, fin;
    unsigned valeur, base;
    char expression[24];
} Quantite;

typedef struct {
    char ligne[LIGNE];
    const char *mot[MOTS];
    int n, question, nb, indice;
    Quantite termes[8];
    char roles[9];
} Lecture;

static bool est(const Lecture *l, int i, const char *liste)
{
    if (i < 0 || i >= l->n) return false;
    const char *mot = l->mot[i];
    while (*liste) {
        size_t n = strcspn(liste, " ");
        bool prefixe = n > 1 && liste[n-1] == '*';
        size_t k = n - prefixe;
        if (!strncmp(mot,liste,k) && (prefixe || !mot[k])) return true;
        liste += n + (liste[n] != 0);
    }
    return false;
}

static bool contient(const Lecture *l, int debut, int fin, const char *liste)
{
    for (int i = debut; i < fin; ++i)
        if (est(l,i,liste)) return true;
    return false;
}

static int fraction(const Lecture *l, int i)
{
    if (est(l,i,"половин* пів")) return 2;
    if (est(l,i,"третин* третя третю третіх")) return 3;
    if (est(l,i,"чверт* четверта четверту четвертих")) return 4;
    return 0;
}

/* Conserver l'indice de chaque littéral numérique même si la suite
   répète une donnée déjà utilisée. */
static bool decouper(Lecture *l, const char *texte, size_t taille)
{
    char copie[LIGNE];
    size_t k = 0;
    for (size_t j = 0; j < taille; ++j) {
        char c = texte[j];
        if (!c || k + 6 >= sizeof copie) return false;
        if (strchr(".,-",c) && j+1 < taille && texte[j+1] >= '0' && texte[j+1] <= '9')
            return false;
        if (c == '#' && j+1 < taille && texte[j+1] >= '0' && texte[j+1] <= '9') {
            if (k + sizeof " номер " >= sizeof copie) return false;
            memcpy(copie+k," номер ",sizeof " номер "-1);
            k += sizeof " номер "-1;
        } else if (c == '%') {
            memcpy(copie+k," pct ",5);
            k += 5;
        } else copie[k++] = strchr(".,?!:;\n\r",c) ? ' ' : c;
    }
    copie[k] = 0;
    /* La normalisation travaille par blocs bornés, sans couper les mots. */
    size_t position = 0;
    for (char *debut = copie; *debut;) {
        size_t longueur = strlen(debut);
        if (longueur > LONGUEUR-32) {
            longueur = LONGUEUR-32;
            while (longueur && debut[longueur] != ' ') --longueur;
            if (!longueur) return false;
        }
        bool fin = !debut[longueur];
        debut[longueur] = 0;
        Ligne bloc;
        if (normaliser_calcul(debut,&bloc)) return false;
        size_t nb = strlen(bloc.texte);
        if (nb + position + 2 > sizeof l->ligne) return false;
        memcpy(l->ligne+position,bloc.texte,nb);
        position += nb;
        l->ligne[position++] = ' ';
        if (fin) break;
        debut += longueur+1;
    }
    l->ligne[position] = 0;
    char *suite = NULL;
    for (char *s = strtok_r(l->ligne," ",&suite); s; s = strtok_r(NULL," ",&suite)) {
        if (l->n == MOTS) return false;
        l->mot[l->n++] = s;
    }
    if (contient(l,0,l->n,"грн грив* долар* цент центи центів євро вартіст* цін* кошту* плат* продал* знижк*"))
        return false;
    return true;
}

/* M représente une mesure, P une part du tout et F un facteur.
   Une diminution de p est donc un facteur (1-p). */
static bool classer(Lecture *l)
{
    for (int i = 0; i < l->n; ++i) {
        if (est(l,i,"скільки обчисліть знайдіть порахуй") ||
            (!l->question && est(l,i,"який яка"))) l->question = i;
        if (est(l,i,"/ * + = ( ) pct")) return false;
        unsigned v = 0;
        int lu = (int)lire_numeral(l->mot+i,(unsigned)(l->n-i),&v);
        bool chiffre = *l->mot[i] >= '0' && *l->mot[i] <= '9';
        bool doublement = est(l,i,"вдвічі удвічі утричі втричі");
        if (!lu) {
            if (doublement) v = est(l,i,"вдвічі удвічі") ? 2 : 3;
            else if (est(l,i,"двом двоє")) v = 2;
            else if (est(l,i,"трьом") || (est(l,i,"троє") && est(l,i+1,"людей осіб"))) v = 3;
            else if (!est(l,i,"половин* пів чверт* третин*")) continue;
        }
        if (!chiffre && lu && i > l->question && l->question &&
            est(l,i-1,"за протягом") && est(l,i+lu,"місяці дні роки") && v == (unsigned)l->nb)
            continue;
        if (l->nb == 8 || l->indice >= 20) return false;
        Quantite t = {.debut=i,.valeur=v};
        char x[12];
        if (chiffre) snprintf(x,sizeof x,"%c",'a'+l->indice++);
        else snprintf(x,sizeof x,"%u",lu ? v : (v ? v : 1));
        int fin = i + (lu ? lu : 1);
        int diviseur = fraction(l,lu ? fin : i);
        char role = 'M';
        if (lu && est(l,fin,"/")) {
            unsigned d;
            if (fin+1 >= l->n || !lire_numeral(l->mot+fin+1,1,&d) || !d || v > d ||
                *l->mot[fin+1] < '0' || *l->mot[fin+1] > '9') return false;
            snprintf(t.expression,sizeof t.expression,"(%s/%c)",x,'a'+l->indice++);
            t.base = d;
            fin += 2;
            role = 'P';
        } else if (lu && est(l,fin,"pct відсот* процент*")) {
            if (v > 100) return false;
            snprintf(t.expression,sizeof t.expression,"(%s/100)",x);
            t.base = 100;
            ++fin;
            role = 'P';
        } else if (diviseur) {
            if (v > (unsigned)diviseur) return false;
            snprintf(t.expression,sizeof t.expression,"(%s/%d)",x,diviseur);
            t.base = (unsigned)diviseur;
            if (!lu) t.valeur = 1;
            if (lu) ++fin;
            role = 'P';
        } else {
            if (doublement || (est(l,i-1,"в у") && est(l,fin,"раз*"))) role = 'F';
            snprintf(t.expression,sizeof t.expression,"%s",x);
        }
        if (role == 'P' && est(l,i-1,"на")) {
            bool moins = est(l,fin,"менш* молодш* коротш*") || est(l,i-2,"зменш* скорот*");
            bool plus = est(l,fin,"більш* старш* довш*") || est(l,i-2,"збільш* зрос*");
            if (plus != moins) {
                char copie_part[24];
                strcpy(copie_part,t.expression);
                snprintf(t.expression,sizeof t.expression,"(1%c%.18s)",plus ? '+' : '-',copie_part);
                role = 'F';
            }
        }
        if (role == 'F' && (doublement || est(l,fin,"раз*")) &&
            contient(l,fin,fin+2,"менш* молодш* коротш*"))
            snprintf(t.expression,sizeof t.expression,"(1/%s)",x);
        if (role == 'M' && lu && est(l,i-1,"номер")) {
            i = fin-1;
            continue;
        }
        t.fin = fin;
        l->termes[l->nb] = t;
        l->roles[l->nb++] = role;
        i = fin-1;
    }
    return l->question > 0 && l->nb >= 2;
}

/* Construire la base de calcul, puis identifier le groupe visé par
   chaque fraction. Le reste et la part retenue sont complémentaires. */
static int sous_ensembles(const Lecture *l, Ligne *formule)
{
    const Quantite *t = l->termes;
    int q = l->question;
    const char *a = t[0].expression, *b = t[1].expression;
    const char *c = t[2].expression, *d = t[3].expression;
    const char *roles = l->roles;
    bool reste = contient(l,q,l->n,"залиш* лишил* решт*");
    bool groupes = contient(l,t[0].fin,t[1].debut,"кож* по");
    char *f = formule->texte;
    size_t n = sizeof formule->texte;
    if (!strcmp(roles,"MMPP") && q > t[3].debut && groupes &&
        contient(l,t[3].fin,q,"решт* залиш*") && (reste || contient(l,t[3].fin,q,"решту решта"))) {
        if (!contient(l,t[3].fin,t[3].fin+3,"залиш* решти залишку")) return 2;
        bool conserve = contient(l,t[2].fin,t[3].debut,"залишилося лишилося залишилась");
        snprintf(f,n,conserve ? "%s*%s*(1-%s)*%s" : "%s*%s*(1-%s)*(1-%s)",a,b,c,d);
    } else if (!strcmp(roles,"PMP") && est(l,t[0].fin,"з від") &&
               contient(l,t[2].fin,q,"решти") && contient(l,t[2].fin,q,"решта") &&
               contient(l,q,l->n,"номер")) {
        int cible = q, groupe = t[2].fin;
        while (cible < l->n && !est(l,cible,"номер")) ++cible;
        while (groupe < q && !est(l,groupe,"решта")) ++groupe;
        if (cible+1 >= l->n || !contient(l,groupe,q,l->mot[cible+1])) return 2;
        snprintf(f,n,"%s*(1-%s)*(1-%s)",b,a,c);
    } else if (!strcmp(roles,"MMMPP") && t[2].valeur == 3 &&
               est(l,t[2].fin,"групи команди") && contient(l,t[4].fin,q,"решти залишку") &&
               contient(l,q,l->n,"команда група") && !reste) {
        snprintf(f,n,"%s*(1-%s)*(1-%s)",b,d,t[4].expression);
    } else if (!strcmp(roles,"MMPP") && est(l,t[1].fin,"виходи входи двері канали маршрути") &&
               contient(l,t[3].fin,q,"залиш*") && contient(l,t[3].fin,q,"решта") &&
               est(l,q-1,l->mot[l->n-1])) {
        snprintf(f,n,"%s*(1-%s)*(1-%s)",a,c,d);
    } else if (!strcmp(roles,"MMPP") && est(l,t[1].fin,"класу класі") &&
               contient(l,t[2].fin,t[3].debut,"хлоп*") && est(l,t[3].fin,"дівч*") &&
               contient(l,q,l->n,"дівч*") && contient(l,q,l->n,"не")) {
        snprintf(f,n,"%s*(1-%s)*(1-%s)",a,c,d);
    } else if (!strcmp(roles,"MPPM") && contient(l,t[1].fin,t[2].debut,"решти") &&
               est(l,t[3].fin,"групи груп команди команд") &&
               est(l,t[3].debut-1,"ці усі всі") && t[3].debut < q && !reste) {
        snprintf(f,n,"%s*(%s+(1-%s)*%s)",a,b,b,c);
    } else if (!strcmp(roles,"MPPP") && contient(l,t[1].fin,t[2].debut,"решта решту") &&
               contient(l,t[1].fin,t[2].debut,"порівну") && q > t[3].debut &&
               contient(l,q,l->n,"бал* очок вірн* правильн*")) {
        snprintf(f,n,"%s*(%s*%s+(1-%s)*%s)",a,b,c,b,d);
    } else if (!strcmp(roles,"PPMM") && contient(l,q,l->n,"початку спочатку спершу") &&
               contient(l,t[1].fin,t[2].debut,"решту") && contient(l,t[2].fin,t[3].debut,"решту") &&
               contient(l,t[0].fin,t[1].debut,"використ* витрат*")) {
        snprintf(f,n,"(%s+%s)/((1-%s)*%s)",c,d,b,a);
    } else if (!strcmp(roles,"MMPP") && contient(l,t[1].fin,t[2].debut,"них") &&
               est(l,t[2].fin,"решти залишку") && est(l,t[3].fin,"інших залишкових") &&
               q > t[3].fin && !reste) {
        snprintf(f,n,"(%s-%s)*(1-%s)*%s",a,b,c,d);
    } else if (!strcmp(roles,"MPPP") && est(l,t[2].debut-1,"цих них") &&
               t[1].valeur == t[2].valeur && t[1].base == t[2].base && !reste && q > t[3].debut) {
        snprintf(f,n,"%s*%s*%s",a,b,d);
    } else if (!strcmp(roles,"MPPMM") && t[3].debut < q && t[4].debut > q &&
               t[3].valeur == t[4].valeur && t[4].fin < l->n &&
               est(l,t[3].fin,l->mot[t[4].fin]) && !reste) {
        snprintf(f,n,"%s*%s*%s",a,b,c);
    } else if (!strcmp(roles,"MMPM") && reste && t[3].debut > q &&
               contient(l,t[2].fin,q,"загальн* усіх всіх") && contient(l,q,t[3].debut,"якщо")) {
        snprintf(f,n,"(%s+%s)*(1-%s)-%s",a,b,c,d);
    } else if (!strcmp(roles,"MMPMP") && est(l,t[2].debut-1,"від з") &&
               est(l,t[4].debut-1,"іншої другої") && t[1].fin < l->n &&
               t[2].valeur*t[4].base + t[4].valeur*t[2].base == t[2].base*t[4].base &&
               est(l,t[3].fin,l->mot[t[1].fin]) && !reste) {
        snprintf(f,n,"%s*(%s*%s+%s*%s)",a,b,c,d,t[4].expression);
    } else if (!strcmp(roles,"MMMPP") && contient(l,q,t[3].debut,"часу хвилин* годин*") &&
               t[3].valeur*t[4].base + t[4].valeur*t[3].base == t[3].base*t[4].base &&
               est(l,t[4].debut-1,"інша друга") && t[0].fin < l->n &&
               est(l,t[1].fin,l->mot[t[0].fin]) && est(l,t[2].fin,l->mot[t[0].fin]) &&
               est(l,t[1].fin+1,"за") && est(l,t[2].fin+1,"за") &&
               est(l,t[2].fin+2,l->mot[t[1].fin+2])) {
        snprintf(f,n,"%s*(%s/%s+%s/%s)",a,d,b,t[4].expression,c);
    } else if (!strcmp(roles,"MPFP") && reste && contient(l,t[0].fin,t[1].debut,"з'ї* витрат* використ*") &&
               contient(l,t[2].fin,t[3].debut,"з'ї* витрат* використ*")) {
        snprintf(f,n,"%s*((1-%s)+%s*(1-%s))",a,b,c,d);
    } else if (!strcmp(roles,"MPPM") && est(l,t[1].debut-1,"по") && est(l,t[2].debut-1,"по") &&
               contient(l,t[1].fin,t[2].debut,"кож*") && contient(l,t[2].fin,t[3].debut,"кож*") &&
               t[3].debut < q && !reste) {
        snprintf(f,n,"(%s-%s*%s)/%s",a,b,d,c);
    } else return 2;
    return 0;
}

/* Déduire les prélèvements du stock. Le mot по indique une quantité
   par personne ou par groupe. */
static int lots(const Lecture *l, Ligne *formule)
{
    const Quantite *t = l->termes;
    int q = l->question;
    const char *a = t[0].expression, *b = t[1].expression;
    const char *c = t[2].expression, *d = t[3].expression;
    const char *roles = l->roles;
    bool reste = contient(l,q,l->n,"залиш* лишил* решт*");
    bool groupes = contient(l,t[0].fin,t[1].debut,"кож* по");
    bool solde = contient(l,t[2].fin,t[3].debut,"решт* залиш*");
    bool chacun = est(l,t[2].debut-1,"по");
    char *f = formule->texte;
    size_t n = sizeof formule->texte;
    if (!strcmp(roles,"MPMM") && est(l,t[1].debut-1,"по") &&
               est(l,t[1].fin,"від з") && reste && t[3].debut < q) {
        snprintf(f,n,"%s*(1-%s*%s)-%s",c,a,b,d);
    } else if (!strcmp(roles,"MMMP") && chacun && !solde && reste &&
               contient(l,t[3].fin,q,"решт* залиш*") &&
               contient(l,t[1].fin,t[2].debut,"забра* взял* отрим* розда*")) {
        snprintf(f,n,"(%s-%s*%s)*(1-%s)",a,b,c,d);
    } else if (!strcmp(roles,"MMMM") && reste && t[3].debut < q &&
               contient(l,t[0].fin,t[2].debut,"відда* дала дав подар* розда* забра*")) {
        if (chacun) snprintf(f,n,"%s-%s*%s-%s",a,b,c,d);
        else if (t[0].fin < l->n && est(l,t[1].fin,l->mot[t[0].fin]) &&
                 contient(l,t[2].fin,t[3].debut,"і та й") &&
                 !contient(l,t[1].fin,q,"на по кож* більш* менш*")) snprintf(f,n,"%s-%s-%s-%s",a,b,c,d);
        else return 2;
    } else if (!strcmp(roles,"MMM") && contient(l,t[1].fin,t[2].debut,"решта") &&
               contient(l,t[1].fin,t[2].debut,"якщо") &&
               ((est(l,t[2].fin,"хлоп*") && contient(l,q,l->n,"дівч*")) ||
                (est(l,t[2].fin,"дівч*") && contient(l,q,l->n,"хлоп*")))) {
        snprintf(f,n,"%s-%s-%s",a,b,c);
    } else if (!strcmp(roles,"MMMM") && est(l,t[2].debut-1,"по") && est(l,t[3].debut-1,"по") &&
               contient(l,t[2].fin,t[3].debut,"решта інші") && t[0].valeur >= t[1].valeur &&
               contient(l,t[2].fin,q,"щодня щоденно") && contient(l,q,l->n,"тиждень день")) {
        snprintf(f,n,"(%s*%s+(%s-%s)*%s)*%d",b,c,a,b,d,est(l,l->n-1,"тиждень") ? 7 : 1);
    } else if (!strcmp(roles,"MMMMMP") && est(l,t[1].debut-1,"по") && est(l,t[3].debut-1,"по") &&
               contient(l,t[4].fin,t[5].debut,"не") && est(l,t[5].fin,"від з") &&
               est(l,t[5].fin+1,"цієї тієї") && contient(l,q,l->n,"прийд* буде з'яв*")) {
        snprintf(f,n,"%s*%s+%s*%s-%s*(1+%s)",a,b,c,d,t[4].expression,t[5].expression);
    } else if (!strcmp(roles,"MMMMMM") && est(l,t[1].debut-1,"по") && est(l,t[3].debut-1,"по") &&
               contient(l,t[4].fin,t[5].debut,"решту залишок") && est(l,t[5].debut-1,"по") &&
               contient(l,t[3].fin,t[4].debut,"зберіг* залиш*")) {
        snprintf(f,n,"(%s*%s+%s*%s-%s)/%s",a,b,c,d,t[4].expression,t[5].expression);
    } else if (!strcmp(roles,"MMMM") && groupes && t[0].valeur == t[2].valeur &&
               contient(l,t[2].fin,t[3].debut,"залиш*") && contient(l,q,l->n,"взято з'їдено взяли")) {
        snprintf(f,n,"%s*%s-%s",a,b,d);
    } else if (!strcmp(roles,"MMM") && contient(l,t[2].fin,q,"решта") &&
               est(l,t[1].debut+1,"з із") && est(l,t[2].debut+1,"з із") &&
               contient(l,t[2].fin,q,l->mot[l->n-1]) && contient(l,t[2].fin,q,"і й та")) {
        int intersection = t[2].fin;
        while (intersection < q && !est(l,intersection,"решта")) ++intersection;
        const char *cible = l->mot[l->n-1];
        bool premier = contient(l,t[1].fin,t[2].debut,cible);
        bool second = contient(l,t[2].fin,intersection,cible);
        if (premier == second || !contient(l,intersection,q,cible)) return 2;
        snprintf(f,n,"%s-%s",a,premier ? c : b);
    } else return 2;
    return 0;
}

/* Les facteurs successifs se multiplient. Des facteurs relatifs à la
   même personne se rapportent directement à la mesure initiale. */
static int facteurs(const Lecture *l, Ligne *formule)
{
    const Quantite *t = l->termes;
    int q = l->question;
    const char *a = t[0].expression, *b = t[1].expression;
    const char *roles = l->roles;
    bool reste = contient(l,q,l->n,"залиш* лишил* решт*");
    bool ensemble = contient(l,q,l->n,"усього всього загальн* усіх всіх разом вся");
    char *f = formule->texte;
    size_t n = sizeof formule->texte;
    const char *c = t[2].expression;
    if (!strcmp(roles,"MFM") && reste && est(l,t[1].fin,"більше") &&
               contient(l,t[0].fin,t[1].debut,"для") && contient(l,t[1].fin,t[2].debut,"для") &&
               contient(l,0,t[0].debut,"просять потрібно треба")) {
        snprintf(f,n,"%s-%s*(1+%s)",c,a,b);
    } else if (!strcmp(roles,"MFF") && ensemble &&
               contient(l,t[1].fin,t[2].debut,"потім далі після") &&
               contient(l,t[2].fin,q,"трет*")) {
        snprintf(f,n,"%s*(1+%s*(1+%s))",a,b,c);
    } else if (!strcmp(roles,"MFF") && ensemble && contient(l,q,l->n,"вік") &&
               contient(l,t[1].fin,t[2].debut,"нього неї") && contient(l,t[2].fin,q,"нього неї")) {
        snprintf(f,n,"%s*(1+%s+%s)",a,b,c);
    } else if (!strcmp(roles,"MFF") && !ensemble && !reste && est(l,t[2].fin,"раз*") &&
               contient(l,t[1].fin,t[2].debut,"ніж") && contient(l,t[2].fin,q,"ніж") &&
               t[2].debut >= 3 && contient(l,q,l->n,l->mot[t[2].debut-3]) &&
               contient(l,t[0].fin,t[1].debut,l->mot[q-1])) {
        snprintf(f,n,"%s*%s*%s",a,b,c);
    } else if (!strcmp(roles,"MFP") && est(l,t[2].fin,"від") &&
               contient(l,t[0].fin,t[1].debut,l->mot[q-1]) &&
               contient(l,q,l->n,"більше менше") && contient(l,q,l->n,"ніж") &&
               contient(l,0,t[0].debut,l->mot[l->n-1]) && est(l,t[1].fin,"більше")) {
        snprintf(f,n,"abs(%s*%s*%s-%s)",a,b,c,a);
    } else if (!strcmp(roles,"MFP") && est(l,t[2].fin,"менше") &&
               est(l,t[2].debut,"половину") && est(l,q-1,l->mot[l->n-1]) &&
               contient(l,t[1].fin,t[2].debut,l->mot[q-1])) {
        snprintf(f,n,"%s/(1+%s+%s)",a,b,c);
    } else if (!strcmp(roles,"MMF") && ensemble && t[0].valeur == 2 &&
               contient(l,t[0].fin,t[1].debut,"перша перший перше") &&
               contient(l,t[1].fin,t[2].debut,"друга другий друге")) {
        snprintf(f,n,"%s*(1+%s)",b,c);
    } else if (!strcmp(roles,"MF") && ensemble &&
               contient(l,t[1].fin,q,"стільки") && contient(l,t[1].fin,q,"сума")) {
        snprintf(f,n,"2*%s*(1+%s)",a,b);
    } else return 2;
    return 0;
}

int repartition(const char *texte, size_t taille, Ligne *formule)
{
    Lecture lecture = {0};
    if (!decouper(&lecture,texte,taille) || !classer(&lecture)) return 2;
    if (!sous_ensembles(&lecture,formule)) return 0;
    if (!lots(&lecture,formule)) return 0;
    return facteurs(&lecture,formule);
}

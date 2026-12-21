/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include <string.h>

/* Lire les mesures avant de choisir une opération. Les positions des
   nombres restent celles du texte transmis au compilateur de formules. */
enum { AUCUNE, KM, METRE, CM, HEURE, MINUTE, SECONDE, JOUR, KG, LITRE, ML, UAH, NOM };
typedef struct {
    Ligne ligne;
    const char *m[MOTS];
    int n, q, cible, compte;
    int pos[4], unite[4], par[4];
    unsigned valeur[4];
    char noms[6][64];
    int nb_noms;
} Situation;

static bool est(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (k==n && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

static const char *mot(const Situation *s, int i)
{
    return i<0 || i>=s->n ? "" : s->m[i];
}

static bool contient(const Situation *s, int debut, int fin, const char *liste)
{
    for (int i=debut;i<fin;++i) if (est(mot(s,i),liste)) return true;
    return false;
}

/* Les unités abrégées sont explicites. Les autres noms doivent partager
   le même lemme VESUM, y compris au génitif pluriel. */
static int unite(Situation *s, const char *nom)
{
    static const char *const formes[]={
        "", "км кілометр кілометри кілометрів кілометрах", "м метр метри метрів метрах",
        "см сантиметр сантиметри сантиметрів сантиметрах", "год година годину години годин",
        "хв хвилина хвилину хвилини хвилин", "с сек секунда секунду секунди секунд",
        "день дні днів", "кг кілограм кілограми кілограмів", "л літр літри літрів",
        "мл мілілітр мілілітри мілілітрів", "грн гривня гривні гривень гривню"
    };
    for (int i=1;i<NOM;++i) if (est(nom,formes[i])) return i;
    char lemme[64];
    if (!nom_vesum(nom,'m',lemme) && !nom_vesum(nom,'f',lemme) && !nom_vesum(nom,'s',lemme)) {
        /* Pour un pluriel régulier absent de l'index, vérifier le singulier
           de son nom avant de le rattacher à un contenant. */
        size_t n=strlen(nom);
        const char *suffixe=n>strlen("ами") && !strcmp(nom+n-strlen("ами"),"ами") ? "ами" : "ів";
        size_t fin=strlen(suffixe);
        char base[64];
        if (n<=fin || n-fin>=sizeof base || strcmp(nom+n-fin,suffixe)) return 0;
        memcpy(base,nom,n-fin);
        base[n-fin]=0;
        if (!nom_vesum(base,'s',lemme)) return 0;
    }
    for (int i=0;i<s->nb_noms;++i) if (!strcmp(lemme,s->noms[i])) return NOM+i;
    if (s->nb_noms==6) return 0;
    strcpy(s->noms[s->nb_noms],lemme);
    return NOM+s->nb_noms++;
}

static bool lire_mesures(Situation *s, const char *texte, size_t taille)
{
    char copie[LONGUEUR];
    int nb=0;
    size_t k=0;
    for (size_t i=0;i<taille;) {
        if (k+8>=sizeof copie) return false;
        char c=texte[i++];
        if (c>='0' && c<='9') {
            if (nb==4) return false;
            unsigned v=(unsigned)(c-'0');
            while (i<taille && texte[i]>='0' && texte[i]<='9') {
                if (v>9999999) return false;
                v=10*v+(unsigned)(texte[i++]-'0');
            }
            if (i+1<taille && strchr(".,",texte[i]) && texte[i+1]>='0' && texte[i+1]<='9')
                return false;
            s->valeur[nb++]=v;
            copie[k++]='1';
        } else if (c=='%') {
            memcpy(copie+k," pct ",5);
            k+=5;
        } else copie[k++]=strchr("!?.:;\r\n",c) ? ',' : c;
    }
    copie[k]=0;
    if (nb<2 || normaliser_calcul(copie,&s->ligne)) return false;
    char *suite=NULL;
    s->q=-1;
    for (char *m=strtok_r(s->ligne.texte," ",&suite);m;m=strtok_r(NULL," ",&suite)) {
        if (s->n==MOTS || est(m,"+ - * = не ніж або вдвічі удвічі половину половина разів")) return false;
        if (est(m,"скільки яку яка який знайди знайдіть обчисли обчисліть визнач визначте")) {
            if (s->q>=0) return false;
            s->q=s->n;
        }
        if (est(m,"1")) {
            if (s->compte>=nb) return false;
            s->pos[s->compte++]=s->n;
        }
        s->m[s->n++]=m;
    }
    if (s->q<0 || s->compte!=nb) return false;
    for (int i=0;i<nb;++i) {
        int p=s->pos[i];
        s->unite[i]=unite(s,mot(s,p+1));
        if (est(mot(s,p+2),"/")) s->par[i]=unite(s,mot(s,p+3));
    }
    int j=s->q+1;
    if (est(mot(s,j),"всього усього загалом")) ++j;
    s->cible=unite(s,mot(s,j));
    return true;
}

static const char *fraction(const Situation *s, int i, bool pct)
{
    int q=s->q, n=s->n, fin=i+(pct?2:3);
    int part=s->pos[0]==i ? 0 : 1;
    if (s->compte!=(pct?2:3) || s->pos[part]!=i ||
        (!pct && (s->pos[part+1]!=i+2 || !s->valeur[part+1]))) return NULL;
    if (contient(s,fin,n,"/ pct відсотків відсотки відсоток")) return NULL;
    if (!part) {
        if (est(mot(s,fin),"від з із") &&
            (i==q+1 || (i==q+2 && est(mot(s,q+1),"буде становить"))))
            return pct ? "a*b/100" : "a*c/b";
        int mesure=s->unite[s->compte-1];
        if (q>i && s->cible>0 && s->cible<NOM && mesure!=s->cible) return NULL;
        if (pct && s->valeur[0] && s->valeur[0]<=100 && mesure==UAH && q>i &&
            contient(s,0,i,"знижка") && contient(s,fin,s->pos[1],"це становить дорівнює") &&
            contient(s,q,n,"після") && contient(s,q,n,"знижки")) return "100*b/a-b";
        /* Dans la lecture inverse, la mesure connue est la partie. */
        if (s->valeur[0] && contient(s,fin,s->pos[s->compte-1],"це становить становлять дорівнює") &&
            ((q<i && contient(s,q,i,"число")) ||
             (q>i && contient(s,q,n,"увесь весь всієї усієї всього усього початкова без"))))
            return pct ? "100*b/a" : "c*b/a";
        return NULL;
    }
    if (q<fin || !s->unite[0] || s->cible!=s->unite[0] ||
        s->valeur[1]>(pct?100:s->valeur[2])) return NULL;
    bool reste=contient(s,q,n,"залишилося лишилося залишилось лишилось решта");
    for (int j=s->pos[0]+1;j<i;++j) {
        const char *action=mot(s,j);
        if (!est(action,"витратили випили пройшли взяли відрізали продали використали знижка")) continue;
        if (reste) return pct ? "a*(100-b)/100" : "a*(c-b)/c";
        if (contient(s,q,n,action)) return pct ? "a*b/100" : "a*b/c";
    }
    return NULL;
}

/* Les deux dimensions d'une vitesse sont vérifiées séparément. */
static const char *mouvement(Situation *s)
{
    int n=s->n, q=s->q;
    const int *u=s->unite,*p=s->par;
    int distance=0, duree=0;
    for (int i=0;i<n;++i) {
        int x=unite(s,mot(s,i));
        if (x==METRE || x==KM || x==CM) {
            if (distance && distance!=x) return NULL;
            distance=x;
        } else if (x>=HEURE && x<=SECONDE) {
            if (duree && duree!=x) return NULL;
            duree=x;
        }
    }
    if (!distance || !duree || contient(s,0,n,"зупинився зупинка перерва змінив змінила")) return NULL;
    bool trajet=contient(s,q,n,"відстань шлях") || s->cible==distance;
    if (s->compte==2) {
        if (u[0]==distance && u[1]==duree && !p[1]) {
            if (p[0]==duree && trajet) return "a*b";
            if (!p[0] && contient(s,q,n,"швидкість") && s->valeur[1]) return "a/b";
        }
        if (u[0]==distance && u[1]==distance && p[0]==duree && !p[1] &&
            s->cible==duree && s->valeur[0]) return "b/a";
        if (u[0]==duree && u[1]==distance && !p[0] && p[1]==duree && trajet) return "a*b";
    }
    if (s->compte==3 && trajet && u[0]==distance && u[1]==distance && u[2]==duree &&
        p[0]==duree && p[1]==duree && contient(s,0,q,"назустріч") &&
        contient(s,0,q,"одночасно") && contient(s,0,q,"зустрілися зустрілись"))
        return "(a+b)*c";
    if (s->compte==4 && trajet && u[0]==u[2] && u[1]==u[3] && p[0]==p[2] && p[1]==p[3] &&
        ((u[0]==duree && u[1]==distance && p[1]==duree) ||
         (u[1]==duree && u[0]==distance && p[0]==duree)) &&
        contient(s,q,n,"два обидва разом всього загалом")) return "a*b+c*d";
    return NULL;
}

/* Un contenant et son contenu ont des unités distinctes. La question
   précise si l'on répartit une quantité ou si l'on totalise des groupes. */
static const char *repartir(Situation *s)
{
    int n=s->n, q=s->q, a=s->pos[0], b=s->pos[1], c=s->pos[2];
    const int *u=s->unite;
    const char *chaque="кожній кожному кожного кожен кожна кожне";
    bool reparti=contient(s,0,q,"порівну рівномірно") && contient(s,q,n,chaque);
    if (s->compte==2 && s->cible==u[0] && u[0]!=u[1]) {
        if (reparti && s->valeur[1] && b<q &&
            (u[0]<NOM || s->valeur[0]%s->valeur[1]==0)) return "a/b";
        if (q>b && contient(s,0,a,chaque) && contient(s,a,b,"усього всього загалом")) return "a*b";
        /* Pour un prix ou une capacité, le nom compté doit correspondre. */
        int nom=0;
        for (int i=0;i<a;++i) if (est(mot(s,i),"один одна одне")) nom=unite(s,mot(s,i+1));
        if (nom && nom!=u[1]) return NULL;
        if (q>b && nom && contient(s,0,a,"містить вміщує") &&
            contient(s,a,b,"придбали купили взяли")) return "a*b";
        if (q<b && a<q) {
            if (u[1]==JOUR && contient(s,0,a,"щодня щоденно") && est(mot(s,b-1),"за протягом"))
                return "a*b";
            if (nom && contient(s,0,a,"вміщує містить") && contient(s,q,b,"вміститься міститься")) return "a*b";
            if (u[0]==UAH && nom && contient(s,0,a,"коштує") && est(mot(s,b-1),"за")) return "a*b";
        }
        if (u[0]==UAH && b<q && s->valeur[1] && contient(s,0,a,"заплатили сплатили віддали") &&
            est(mot(s,b-1),"за")) {
            for (int i=q;i<n;++i)
                if (est(mot(s,i),"один одна одне") && unite(s,mot(s,i+1))==u[1]) return "a/b";
        }
    }
    if (s->compte==2 && q>b && s->valeur[1] && u[0]==u[1] && s->cible>=NOM) {
        if (contient(s,a,b,"розрізали поділили розклали розділили") && est(mot(s,b-1),"по"))
            return "a/b";
        if (u[0]==LITRE && contient(s,0,a,"наповнити заповнити") &&
            contient(s,a,b,"відром відрами") && contient(s,q,n,"відер")) return "ceil(a/b)";
    }
    if (s->compte==3 && q>c) {
        if (reparti && u[0]==u[1] && u[0]==s->cible && u[2]!=u[1] &&
            s->valeur[2] && contient(s,b,c,"усі увесь всі весь") &&
            !contient(s,a,b,"витратили використали продали")) return "(a+b)/c";
        if (u[0]>=NOM && u[0]!=u[1] && u[1]==u[2] && s->cible==u[1] && contient(s,a,b,chaque)) {
            if (contient(s,b,c,"ще окремо") && contient(s,q,n,"всього усього загалом разом")) return "a*b+c";
            if ((unsigned long long)s->valeur[0]*s->valeur[1]<s->valeur[2]) return NULL;
            if (contient(s,b,c,"продали взяли забрали них") &&
                contient(s,q,n,"лишилося лишилось залишилося залишилось")) return "a*b-c";
            if ((contient(s,b,c,"вільними вільні") && contient(s,q,n,"зайнято зайняті")) ||
                (contient(s,b,c,"зайнято зайняті") && contient(s,q,n,"вільні вільно"))) return "a*b-c";
        }
    }
    if (s->compte==4 && s->cible==UAH && u[0]>=NOM && u[2]>=NOM && u[1]==UAH && u[3]==UAH &&
        est(mot(s,b-1),"по") && est(mot(s,s->pos[3]-1),"по") &&
        contient(s,q,n,"заплатили виручили витратили сплатили разом")) return "a*b+c*d";
    return NULL;
}

/* Après le stock initial, chaque verbe détermine le signe de la variation.
   Une coordination peut reprendre le dernier verbe de retrait. */
static const char *bilan(const Situation *s)
{
    int q=s->q, n=s->n, a=s->pos[0], b=s->pos[1], c=s->pos[2];
    if (q<=b || s->compte>3 || s->cible!=s->unite[0] || s->cible!=s->unite[1]) return NULL;
    const char *retrait="використали прибрали забрали взяли узяли впало продали витратили поїхало "
                        "відрізали віддали з'їли вилучили випили";
    const char *ajout="привезли додали приїхало принесли купили надійшло долили поклали";
    bool reste=contient(s,q,n,"лишилося залишилося лишилось залишилось");
    bool total=contient(s,q,n,"всього усього загалом разом двох");
    bool fin=contient(s,q,n,"стало тепер зараз");
    if (s->compte==2 && est(mot(s,q-1),"на") &&
        contient(s,q,n,"довша довший важчий важча дорожчий дорожча менше більше нижча нижчий коротша вища вищий вище"))
        return "abs(a-b)";
    if (contient(s,0,n,"одночасно паралельно щодня кожен кожного кожному кожній по") ||
        contient(s,0,q,"більше менше")) return NULL;
    /* Deux propriétaires explicites passent par le contrôle trilingue
       de l'inventaire, qui vérifie aussi leurs identités. */
    if (a==2 && est(mot(s,a-2),"у в") && est(mot(s,b-2),"у в")) return NULL;
    bool moins=contient(s,a,b,retrait), plus=contient(s,a,b,ajout);
    if (s->compte==2) {
        /* Avec deux états connus, la question peut porter sur le changement.
           Exiger la même action dans le récit et dans la question. */
        if (contient(s,b-3,b,"лишилося залишилося лишилось залишилось стало") &&
            contient(s,0,a,"було були мав мала мали спочатку стояло лежало") &&
            moins!=plus && !reste && !total) {
            const char *actions = moins ? retrait : ajout;
            int compte = 0;
            bool meme = false;
            for (int j=a+1; j<b; ++j) {
                const char *verbe = mot(s,j);
                if (!est(verbe,actions)) continue;
                ++compte;
                meme = contient(s,q,n,est(verbe,"взяли узяли") ? "взяли узяли" : verbe);
            }
            if (compte!=1 || !meme) return NULL;
            if (moins && s->valeur[0]>=s->valeur[1]) return "a-b";
            if (plus && s->valeur[1]>=s->valeur[0]) return "b-a";
            return NULL;
        }
        if (reste && moins && !plus && s->valeur[0]>=s->valeur[1]) return "a-b";
        if (fin && plus && !moins) return "a+b";
        if (total && !moins && !reste) return "a+b";
        if (contient(s,0,a,"висадили посадили зібрали продали") &&
            contient(s,a,b,"висадили посадили зібрали продали") &&
            contient(s,q,n,"висадили посадили зібрали продали") && !reste) return "a+b";
    }
    if (s->compte!=3 || s->cible!=s->unite[2] || q<c || !(fin || reste)) return NULL;
    bool retire=contient(s,b,q,retrait), ajoute=contient(s,b,q,ajout);
    if (plus && !moins && retire && !ajoute && s->valeur[0]+s->valeur[1]>=s->valeur[2])
        return "a+b-c";
    if (moins && !plus && !ajoute && (retire || contient(s,b,c,"ще і та й")) &&
        s->valeur[0]>=s->valeur[1]+s->valeur[2]) return "a-b-c";
    return NULL;
}

int situations(const char *texte, size_t taille, Ligne *formule)
{
    Situation s={0};
    if (!texte || !formule || !taille || taille>=LONGUEUR || memchr(texte,0,taille) ||
        !lire_mesures(&s,texte,taille)) return 2;
    const char *calcul=NULL;
    for (int j=0;j<s.compte;++j) {
        int i=s.pos[j];
        bool pct=est(mot(&s,i+1),"pct відсотків відсотки відсоток");
        if (pct || est(mot(&s,i+1),"/")) {
            calcul=fraction(&s,i,pct);
            if (!calcul) return 2;
            break;
        }
    }
    if (!calcul && contient(&s,0,s.n,"/ швидкість швидкістю")) calcul=mouvement(&s);
    else if (!calcul) {
        for (int i=0;i<s.compte;++i) if (!s.unite[i]) return 2;
        /* Un total de noms différents exige une catégorie commune explicite. */
        if (s.compte==2 && s.unite[0]>=NOM && s.unite[1]>=NOM && s.unite[0]!=s.unite[1] &&
            s.q>s.pos[1] && s.cible==s.unite[0] && contient(&s,s.q,s.n,"загалом") &&
            contient(&s,s.pos[0],s.pos[1],"і та") && !contient(&s,0,s.q,"по кожен кожному")) return 3;
        calcul=repartir(&s);
        if (!calcul) calcul=bilan(&s);
    }
    if (!calcul) return 2;
    strcpy(formule->texte,calcul);
    return 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "noms.h"
#include "numeraux.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Un sommet représente la quantité d'une personne. Chaque relation impose
   une équation, par exemple A - 2*B = 3 ou A + B + C = 40. Une même
   personne peut intervenir dans plusieurs groupes qui se recouvrent. */
enum { PERSONNES=10, FAITS=18, CALCULS=512 };
typedef struct { int32_t n,d; int gauche,droite; char op; } Expression;
typedef struct {
    const char *nom[PERSONNES];
    int nb, lignes, taille;
    int ligne[FAITS][PERSONNES+1];
    Expression e[CALCULS];
    bool erreur, relation;
    char unite[64];
    int groupe, effectif;
} Reseau;

static int garder(Reseau *r, int64_t n, int64_t d, char op, int x, int y)
{
    if (d<0) { n=-n; d=-d; }
    int64_t a=llabs(n), b=d;
    while (b) { int64_t reste=a%b; a=b; b=reste; }
    if (!d || llabs(n)/a>INT32_MAX || d/a>INT32_MAX || r->taille>=CALCULS) {
        r->erreur=true;
        return 0;
    }
    int i=r->taille++;
    r->e[i]=(Expression){(int32_t)(n/a),(int32_t)(d/a),x,y,op};
    return i;
}

static int entier(Reseau *r, int n)
{
    return n<=1 ? n : garder(r,n,1,0,0,0);
}

/* Conserver à la fois la valeur rationnelle pour le choix du pivot et
   l'expression symbolique que Lean devra recalculer. */
static int calcul(Reseau *r, int x, char op, int y)
{
    if (r->erreur) return 0;
    if ((op=='+' || op=='-') && !y) return x;
    if (op=='+' && !x) return y;
    if ((op=='*' || op=='/') && y==1) return x;
    if (op=='*' && x==1) return y;
    if (op=='*' && (!x || !y)) return 0;
    if (op=='-' && x==y) return 0;
    if (op=='/' && x==y && r->e[x].n) return 1;
    bool negatif_x=r->e[x].op=='-' && !r->e[x].gauche;
    bool negatif_y=r->e[y].op=='-' && !r->e[y].gauche;
    if (negatif_y && (op=='-' || op=='+'))
        return calcul(r,x,op=='-' ? '+' : '-',r->e[y].droite);
    if (negatif_x && op=='+') return calcul(r,y,'-',r->e[x].droite);
    if ((op=='*' || op=='/') && (negatif_x || negatif_y)) {
        int v=calcul(r,negatif_x ? r->e[x].droite : x,op,negatif_y ? r->e[y].droite : y);
        return negatif_x==negatif_y ? v : calcul(r,0,'-',v);
    }
    if (op=='-' && !x && r->e[y].op=='-')
        return calcul(r,r->e[y].droite,'-',r->e[y].gauche);
    int64_t a=r->e[x].n, b=r->e[x].d, c=r->e[y].n, d=r->e[y].d;
    if (!r->e[x].op && !r->e[y].op && op=='+' && a+c<=INT32_MAX)
        return entier(r,(int)(a+c));
    if (op=='*') return garder(r,a*c,b*d,op,x,y);
    if (op=='/') return garder(r,a*d,b*c,op,x,y);
    return garder(r,a*d+(op=='+' ? b*c : -b*c),b*d,op,x,y);
}

static bool ecrire(const Reseau *r, int i, Ligne *f, size_t *n, unsigned profondeur)
{
    if (*n+16>=sizeof f->texte || profondeur>=29) return false;
    Expression e=r->e[i];
    if (!e.op) *n+=(size_t)snprintf(f->texte+*n,sizeof f->texte-*n,"%d",e.n);
    else if (e.op>='a' && e.op<='z') f->texte[(*n)++]=e.op;
    else {
        f->texte[(*n)++]='(';
        if (!ecrire(r,e.gauche,f,n,profondeur+1) || *n+2>=sizeof f->texte) return false;
        f->texte[(*n)++]=e.op;
        if (!ecrire(r,e.droite,f,n,profondeur+1) || *n+2>=sizeof f->texte) return false;
        f->texte[(*n)++]=')';
    }
    f->texte[*n]=0;
    return true;
}

/* Élimination de Gauss-Jordan. Chaque colonne exige un pivot indépendant.
   Les lignes supplémentaires doivent confirmer la même solution. */
static bool resoudre(Reseau *r)
{
    int (*m)[PERSONNES+1]=r->ligne;
    if (r->erreur || r->nb<2 || r->lignes<r->nb || !r->relation) return false;
    if (r->groupe) {
        if (r->effectif && r->effectif!=r->nb) return false;
        for (int i=0;i<r->nb;++i) m[r->groupe-1][i]=1;
    }
    for (int i=0;i<r->nb;++i) {
        /* Un fait direct donne une formule plus courte qu'une somme. */
        int p=-1, meilleur=INT_MAX;
        for (int j=i;j<r->lignes;++j) {
            if (!r->e[m[j][i]].n) continue;
            int cout=m[j][i]!=1;
            for (int k=i+1;k<r->nb;++k) if (r->e[m[j][k]].n) cout+=2;
            if (cout<meilleur) { p=j; meilleur=cout; }
        }
        if (p<0) return false;
        int pivot=m[p][i];
        for (int k=i;k<=PERSONNES;++k) {
            int v=m[p][k];
            m[p][k]=m[i][k];
            m[i][k]=v ? calcul(r,v,'/',pivot) : 0;
        }
        for (int j=0;j<r->lignes;++j) {
            if (j==i || !r->e[m[j][i]].n) continue;
            int facteur=m[j][i];
            for (int k=i;k<=PERSONNES;++k)
                m[j][k]=calcul(r,m[j][k],'-',calcul(r,facteur,'*',m[i][k]));
        }
        if (r->erreur) return false;
    }
    for (int i=0;i<r->lignes;++i) {
        Expression v=r->e[m[i][PERSONNES]];
        if (v.n<0 || v.d!=1 || (i>=r->nb && v.n)) return false;
    }
    return true;
}

typedef struct {
    char texte[LIGNE];
    const char *mot[MOTS];
    bool majuscule[MOTS], debut[MOTS], virgule[MOTS];
    int valeur[MOTS], longueur[MOTS], n;
} Mots;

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

static const char *mot(const Mots *p, int i)
{
    return i>=0 && i<p->n ? p->mot[i] : "";
}

static int chercher(const Mots *p, int a, int b, const char *liste)
{
    for (int i=a;i<b;++i) if (est(mot(p,i),liste)) return i;
    return -1;
}

static bool chiffre(char c) { return c>='0' && c<='9'; }

static bool lire_reseau(Reseau *r, Mots *p, const char *texte, size_t taille)
{
    mbstate_t entree={0}, sortie={0};
    size_t k=0;
    bool debut=true, virgule=false, actif=false;
    int slot=0;
    for (size_t i=0;i<taille;) {
        if (p->n>=MOTS || k+6>=sizeof p->texte) return false;
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (c==0x2019 || c==0x02bc) c='\'';
        bool nombre=c>='0' && c<='9';
        if (iswalpha((wint_t)c) || nombre || c=='\'' ||
            (c=='-' && actif && i<taille && !chiffre(texte[i]))) {
            if (!actif) {
                p->debut[p->n]=debut;
                p->virgule[p->n]=virgule;
                p->majuscule[p->n]=iswupper((wint_t)c)!=0;
                p->mot[p->n++]=p->texte+k;
                debut=virgule=false;
            }
            if (nombre) {
                if (actif || slot>=26) return false;
                int64_t n=c-'0', d=1;
                while (i<taille && chiffre(texte[i])) {
                    n=n*10+(texte[i++]-'0');
                    if (n>INT32_MAX) return false;
                }
                if (i+1<taille && (texte[i]=='.' || texte[i]==',') && chiffre(texte[i+1])) {
                    char signe=texte[i++];
                    while (i<taille && chiffre(texte[i])) {
                        n=n*10+(texte[i++]-'0');
                        d*=10;
                        if (n>INT32_MAX || d>1000000) return false;
                    }
                    if (signe==',' && d==1000) d=1;
                }
                p->longueur[p->n-1]=1;
                p->valeur[p->n-1]=garder(r,n,d,(char)('a'+slot++),0,0);
                p->texte[k++]='#';
                p->texte[k++]=0;
                continue;
            }
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,(wchar_t)towlower((wint_t)c),&sortie);
            if (n>4) return false;
            memcpy(p->texte+k,octets,n);
            k+=n;
            actif=true;
        } else {
            if (actif) p->texte[k++]=0;
            actif=false;
            if (wcschr(L".!?;",c)) debut=true;
            else if (c==',') virgule=true;
            else if (!iswspace((wint_t)c) && !wcschr(L":—–",c)) return false;
        }
    }
    p->texte[k]=0;
    return !r->erreur;
}

static const char *const plus="більше більша більший далі старша старший старше";
static const char *const moins="менше менший менша молодша молодший молодше";
static const char *const facteur="удвічі вдвічі утричі втричі вчетверо учетверо половину половина третину чверть четверту";
static const char *const total="разом всього усього загалом всіх усіх сумарний загальний загальна загальну сума сумі суму поділили розділили поділити";
static const char *const demande="скільки знайди знайдіть визнач визначте обчисли обчисліть який яка яке";

static bool personne(const Mots *p, int i)
{
    const char *s=mot(p,i);
    return i>=0 && i<p->n && p->majuscule[i] && !est(s,demande) && !est(s,total) &&
        !est(s,"це у в і а та якщо на за про з його вона він вони їхній їхня його її тепер зараз лише результат вік віку ферма ціна кількість після коли тоді як четверо троє двоє серед всього");
}

static bool meme(const char *a, const char *b)
{
    if (!strcmp(a,b)) return true;
    size_t n=0;
    while (a[n] && b[n]) {
        if (a[n]==b[n]) { ++n; continue; }
        if (n>=4 && ((!strncmp(a+n,"і",2) && !strncmp(b+n,"и",2)) ||
                     (!strncmp(b+n,"і",2) && !strncmp(a+n,"и",2)))) { n+=2; continue; }
        break;
    }
    while (n && ((unsigned char)a[n]&0xc0)==0x80) --n;
    const char *fin="а и у о я ю і ї ом ів еві ові ий ою ею";
    return n>=4 && (!a[n] || est(a+n,fin)) && (!b[n] || est(b+n,fin));
}

static int identifier(Reseau *r, const char *nom)
{
    int k=-1;
    for (int i=0;i<r->nb;++i) if (meme(r->nom[i],nom)) {
        if (k>=0) return -1;
        k=i;
    }
    if (k>=0) return k;
    if (r->nb>=PERSONNES) return -1;
    r->nom[r->nb]=nom;
    return r->nb++;
}

/* Les unités fléchies ont le même lemme dans VESUM. */
static bool unite(Reseau *r, const char *mot)
{
    char lemme[64];
    if (est(mot,"роки років рік віку вік")) strcpy(lemme,"рік");
    else if (!nom_vesum(mot,'m',lemme) && !nom_vesum(mot,'f',lemme) && !nom_vesum(mot,'s',lemme))
        return true;
    if (!r->unite[0]) strcpy(r->unite,lemme);
    return !strcmp(lemme,r->unite) || meme(lemme,r->unite);
}

static bool participant(const Mots *p, int i)
{
    if (personne(p,i)) return true;
    return est(mot(p,i),"сестра брат мама тато") && est(mot(p,i-1),"його її моя мій");
}

static bool contient_unite(Reseau *r, const Mots *p, int i, int b)
{
    const char *s=mot(p,i);
    if (i>=b || p->debut[i] || p->virgule[i] || participant(p,i) ||
        est(s,plus) || est(s,moins) || est(s,facteur) || est(s,total) ||
        est(s,"у в і а та ніж за від разів рази як він вона на має було її його їх")) return true;
    return unite(r,s);
}

/* Une proposition donne une équation. Les noms avant la mesure forment
   son sujet. Ceux qui la suivent forment la base de comparaison. */
static bool fait(Reseau *r, const Mots *p, int a, int b, unsigned *precedent)
{
    int quantite=0, rapport=0, sens=0, place=b, position=-1;
    bool inverse=false;
    int egal=chercher(p,a,b,"дорівнює стільки");
    int somme=chercher(p,a,b,total);
    if (chercher(p,a,b,"ім'я")>=0) return true;
    if (egal>=0) place=egal;
    for (int i=a;i<b;++i) {
        const char *s=p->mot[i];
        if (est(s,plus) || est(s,moins)) {
            int v=est(s,plus) ? 1 : -1;
            if (sens && v!=sens) return false;
            sens=v;
            if (i<place) place=i;
        }
        if (est(s,facteur)) {
            if (rapport) return false;
            inverse=est(s,"половину половина третину чверть четверту");
            int k=est(s,"втричі утричі третину") ? 3 :
                  est(s,"вчетверо учетверо чверть четверту") ? 4 : 2;
            rapport=entier(r,k);
            if (i<place) place=i;
        }
        if (!p->valeur[i]) continue;
        if (i<place) place=i;
        if (est(mot(p,i+p->longueur[i]),"рази разів")) {
            if (rapport) return false;
            rapport=p->valeur[i];
        } else {
            if (quantite) return false;
            quantite=p->valeur[i];
            position=i;
        }
    }
    if (!quantite && !rapport && egal<0) return !sens;
    if (r->lignes>=FAITS) return false;
    bool lien=sens || rapport || egal>=0;
    unsigned sujet=0, base=0;
    for (int i=a;i<b;++i) {
        if (!participant(p,i) || (i>a && participant(p,i-1) && !p->virgule[i])) continue;
        int j=identifier(r,p->mot[i]);
        if (j<0) return false;
        if (i<place) sujet|=1u<<j;
        else base|=1u<<j;
    }
    if (position>=0) {
        int objet=position+p->longueur[position];
        if (est(mot(p,objet),plus) || est(mot(p,objet),moins)) ++objet;
        if (!contient_unite(r,p,objet,b)) return false;
    }
    if (!sujet && lien && (*precedent & (*precedent-1))==0 &&
        (est(mot(p,a),"це він вона на удвічі вдвічі у в") || p->virgule[a])) sujet=*precedent;
    if (!sujet && !lien && somme>=0) {
        if (r->groupe || base) return false;
        r->groupe=r->lignes+1;
        r->effectif=est(mot(p,a),"двоє") ? 2 : est(mot(p,a),"троє") ? 3 :
                    est(mot(p,a),"четверо") ? 4 : 0;
    } else if (!sujet || (base & sujet)) return false;
    if (!lien && base) return false;
    if (!lien && (sujet & (sujet-1)) && somme<0) return false;
    if (lien) {
        if (!base && sujet!=*precedent && *precedent && !(*precedent & (*precedent-1)) &&
            chercher(p,a,b,"ніж за")<0 && !p->debut[a]) base=*precedent;
        if (!base || (base & sujet)) return false;
        if (((base & (base-1)) || (sujet & (sujet-1))) && somme<0) return false;
        if (quantite && (!sens || !est(mot(p,position-1),"на"))) return false;
        if (rapport && !r->e[rapport].n) return false;
        if (rapport && (inverse || (sens<0 && !quantite))) rapport=calcul(r,1,'/',rapport);
        if (quantite && sens<0) quantite=calcul(r,0,'-',quantite);
        r->relation=true;
    }
    if (sujet & (sujet-1)) r->relation=true;
    int *ligne=r->ligne[r->lignes++];
    for (int i=0;i<r->nb;++i) {
        if (sujet & (1u<<i)) ligne[i]=1;
        if (base & (1u<<i)) ligne[i]=calcul(r,0,'-',rapport ? rapport : 1);
    }
    ligne[PERSONNES]=quantite;
    *precedent=sujet;
    return !r->erreur;
}

static bool faits(Reseau *r, const Mots *p, int a, int b, unsigned *precedent)
{
    int debut=a;
    bool mesure=false;
    for (int i=a;i<b;++i) {
        const char *s=p->mot[i];
        bool liaison=est(s,"і й та а");
        bool rupture=mesure && (liaison || (p->virgule[i] &&
            (participant(p,i) || (est(s,"у в") && participant(p,i+1)))));
        /* Dans « ніж у Віри та Олі разом », les deux noms forment
           une seule base de comparaison. */
        if (rupture && liaison && participant(p,i+1) &&
            est(mot(p,i+2),"разом удвох вдвох") && i+2<b &&
            chercher(p,debut,i,"ніж за")>=0) rupture=false;
        if (i>debut && (p->debut[i] || rupture)) {
            if (!fait(r,p,debut,i,precedent)) return false;
            debut=i+(liaison && rupture);
            mesure=false;
        }
        if (p->valeur[i] || est(s,facteur)) mesure=true;
    }
    return debut>=b || fait(r,p,debut,b,precedent);
}

static bool question(Reseau *r, const Mots *p, int a, int b, Ligne *f)
{
    bool somme=chercher(p,a,b,total)>=0 || chercher(p,a,b,"вдвох удвох утрьох втрьох них вони")>=0;
    bool ecart=chercher(p,a,b,"різниця різницю більше менше")>=0;
    unsigned cible=0;
    for (int i=a+1;i<b;++i) {
        if (p->valeur[i]) return false;
        if (!participant(p,i)) continue;
        int j=identifier(r,p->mot[i]);
        if (j<0) return false;
        cible|=1u<<j;
    }
    if (est(mot(p,a),"скільки") && !contient_unite(r,p,a+1,b)) return false;
    if (chercher(p,a,b,"вага маса ціна вартість коштує коштують батькові батька матері мами тата середнє середня середній середньому")>=0) return false;
    if (!cible && somme) cible=(1u<<r->nb)-1;
    if (!cible || !resoudre(r)) return false;
    int resultat=0, n=0;
    for (int i=0;i<r->nb;++i) if (cible & (1u<<i)) {
        resultat=calcul(r,resultat,n && ecart ? '-' : '+',r->ligne[i][PERSONNES]);
        ++n;
    }
    if (ecart) {
        if (n!=2) return false;
        if (r->e[resultat].n<0) resultat=calcul(r,0,'-',resultat);
    } else if (n>1 && !somme && chercher(p,a,b,"та і й")<0) return false;
    size_t longueur=0;
    return !r->erreur && ecrire(r,resultat,f,&longueur,0);
}

int reseau(const char *texte, size_t taille, Ligne *formule)
{
    if (!texte || !formule || !taille || taille>=LIGNE) return 2;
    Reseau r={0};
    Mots p={0};
    garder(&r,0,1,0,0,0);
    garder(&r,1,1,0,0,0);
    if (!lire_reseau(&r,&p,texte,taille) || chercher(&p,0,p.n,
        "не кожен кожна кожне через тому після раніше згодом вчора завтра щодня щомісяця "
        "щотижня щороку заощадити отримує відсотків відсотки залишилось залишилося залишиться "
        "втратив втратила віддав віддала подарував подарувала потім наступного минулого")>=0) return 2;
    int q=-1;
    for (int i=0;i<p.n;++i) {
        if (est(p.mot[i],demande) && (p.debut[i] || p.virgule[i] ||
            est(p.mot[i],"скільки") || est(mot(&p,i-1),"то"))) {
            if (q>=0) return 2;
            q=i;
        }
        if (p.valeur[i] || est(mot(&p,i+1),"четверту третину") ||
            (est(mot(&p,i-1),"за") && est(p.mot[i],"один одну") &&
             est(mot(&p,i+1),"день годину хвилину"))) continue;
        unsigned v;
        int lus=(int)lire_numeral(p.mot+i,(unsigned)(p.n-i),&v);
        if (!lus || !v) continue;
        p.valeur[i]=entier(&r,(int)v);
        p.longueur[i]=lus;
        i+=lus-1;
    }
    if (q<0) return 2;
    int fin=chercher(&p,q+1,p.n,"якщо знаючи");
    if (fin<0) fin=p.n;
    unsigned precedent=0;
    if (!faits(&r,&p,0,q,&precedent) ||
        !faits(&r,&p,fin+1,p.n,&precedent)) return 2;
    return question(&r,&p,q,fin,formule) ? 0 : 2;
}

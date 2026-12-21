/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "faits.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une proposition d'inventaire décrit un état. Elle ne contient ni
   transfert, ni opération. L'ordre du lieu et du groupe nominal est libre. */
typedef struct {
    Ligne texte;
    const char *m[MOTS];
    unsigned n;
    char lieu[64], qualite[64];
    bool question, ferme, reprise, pluriel, eux;
} Proposition;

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

static bool lieu(const char *s, Proposition *p)
{
    char autre[64];
    bool singulier=nom_vesum(s,'l',p->lieu);
    p->pluriel=nom_vesum(s,'r',autre);
    if (!p->pluriel) return singulier || nom_vesum(s,'u',p->lieu);
    if (singulier && strcmp(autre,p->lieu)) return false;
    strcpy(p->lieu,autre);
    return true;
}

/* Retirer uniquement la désinence, pour rapprocher « білі » et « білих ».
   Le qualificatif du lieu reste distinct de celui de l'objet. */
static bool radical(const char *s, const char *fins, char r[64])
{
    size_t n=strlen(s);
    if (n>=64) return false;
    while (*fins) {
        size_t k=strcspn(fins," ");
        if (n>=k+4 && !memcmp(s+n-k,fins,k)) {
            memcpy(r,s,n-k);
            r[n-k]=0;
            return true;
        }
        fins+=k+(fins[k]!=0);
    }
    return false;
}

static bool emplacement(Proposition *p, const char *const *m, unsigned *i, unsigned n)
{
    if (p->lieu[0] || p->reprise || *i>=n) return false;
    if (est(m[*i],"ньому нім ній них")) {
        p->eux=est(m[*i],"них");
        p->reprise=true;
        ++*i;
        return true;
    }
    if (est(m[*i],"цьому цій цих тому тій тих") && ++*i>=n) return false;
    if (*i+1<n && radical(m[*i],"ому ій ім их іх",p->qualite) &&
        lieu(m[*i+1],p)) {
        *i+=2;
        return true;
    }
    p->qualite[0]=0;
    return lieu(m[(*i)++],p);
}

/* Les formes instrumentales simples complètent le lecteur des cardinaux. */
static unsigned quantite(const char *const *m, unsigned n, bool avec, unsigned *v)
{
    unsigned lus=lire_numeral(m,n,v);
    if (lus || !avec || !n) return lus;
    /* Les dizaines et les cardinaux en -ть conservent leur radical. */
    size_t longueur=strlen(*m);
    const char *const suffixes[]={"ома","ма"};
    for (unsigned j=0;j<2;++j) {
        size_t k=strlen(suffixes[j]);
        if (longueur<=k || longueur>=64 || strcmp(*m+longueur-k,suffixes[j])) continue;
        char racine[64];
        memcpy(racine,*m,longueur-k);
        racine[longueur-k]=0;
        const char *mot=racine;
        if (lire_numeral(&mot,1,v)) return 1;
    }
    static const char *const formes[]={
        "нулем","одним однією","двома","трьома","чотирма","п'ятьма п'ятьома",
        "шістьма шістьома","сьома сімома","вісьма вісьмома","дев'ятьма дев'ятьома",
        "десятьма десятьома"
    };
    for (unsigned i=0;i<sizeof formes/sizeof *formes;++i)
        if (est(*m,formes[i])) { *v=i; return 1; }
    return 0;
}

static bool analyser(Proposition *p, char *s)
{
    if (normaliser_calcul(s,&p->texte)) return false;
    const char *m[MOTS];
    unsigned n=0;
    char *suite=NULL;
    for (char *w=strtok_r(p->texte.texte," ",&suite);w;w=strtok_r(NULL," ",&suite)) {
        if (n==MOTS || strpbrk(w,"+-*/=()")) return false;
        m[n++]=w;
    }
    bool etat=false, total=false;
    for (unsigned i=0;i<n;) {
        const char *w=m[i++];
        if (est(w,"у в на")) {
            if (!emplacement(p,m,&i,n)) return false;
        } else if (est(w,"там тут")) {
            if (p->lieu[0] || p->reprise) return false;
            p->reprise=true;
        } else if (est(w,"скільки")) {
            if (p->question) return false;
            p->question=true;
        } else if (est(w,"всього усього загалом разом")) {
            if (total) return false;
            total=true;
        } else if (est(w,"є лежить лежать стоїть стоять сидять сидить містяться міститься "
                          "знаходяться знаходиться залишилося залишились залишилися залишилось ростуть росте")) {
            if (etat) return false;
            etat=true;
        } else if (est(w,"лише тільки виключно")) {
            if (p->ferme || i==n) return false;
            unsigned v;
            if (!quantite(m+i,n-i,true,&v)) return false;
            for (unsigned j=0;j<p->n;++j)
                if (quantite(p->m+j,p->n-j,true,&v)) return false;
            p->ferme=true;
        } else p->m[p->n++]=w;
    }
    return p->n && (!total || p->question);
}

static char accord(unsigned n)
{
    unsigned v=n%100;
    if (v>=11 && v<=14) return 'm';
    if (v%10==1) return 's';
    return v%10>=2 && v%10<=4 ? 'f' : 'm';
}

/* Un attribut peut être adjectival ou formé par un complément de nom.
   L'objet doit toujours avoir une lecture nominale dans VESUM. */
static int objet(const char *const *m, unsigned n, char role, FaitLu *f)
{
    if (!n || n>2) return 2;
    if (n==2) {
        const char *fins=role=='s' ? "ий ій а я е є у ю" :
                         role=='i' ? "ими іми ою ею им ім" : "их іх і ї";
        if (radical(m[0],fins,f->attribut) && nom_vesum(m[1],role,f->objet))
            return 0;
        f->attribut[0]=0;
        if (!nom_vesum(m[0],role,f->objet) || nom_vesum(m[1],'v',NULL)) return 2;
        if (nom_vesum(m[1],'s',f->attribut) || nom_vesum(m[1],'l',f->attribut)) return 0;
        return 2;
    }
    if (nom_vesum(*m,role,f->objet)) return 0;
    return nom_vesum(*m,'s',NULL) || nom_vesum(*m,'f',NULL) ||
           nom_vesum(*m,'m',NULL) || nom_vesum(*m,'i',NULL) ? 3 : 2;
}

/* Le complément introduit par « з » emploie l'instrumental. Dans une
   phrase déclarative, le cardinal détermine directement l'accord. */
static int enumerer(const Proposition *p, unsigned a, unsigned b, bool avec, Faits *f)
{
    while (a<b) {
        if (f->n>=24) return 3;
        FaitLu *v=&f->donnees[f->n];
        unsigned lus=quantite(p->m+a,b-a,avec,&v->valeur);
        if (!lus) return 2;
        a+=lus;
        unsigned i=a;
        while (i<b && !est(p->m[i],"і й та ,")) ++i;
        int code=objet(p->m+a,i-a,avec ? 'i' : accord(v->valeur),v);
        if (code) return code;
        strcpy(v->lieu,p->lieu);
        ++f->n;
        if (i==b) break;
        a=i+1;
        if (a<b && est(p->m[i],",") && est(p->m[a],"і й та")) ++a;
        if (a==b) return 3;
    }
    return f->n ? 0 : 2;
}

static int question_seule(const Proposition *p, Faits *f)
{
    if (!p->question || !p->lieu[0]) return 2;
    unsigned z=0;
    while (z<p->n && !est(p->m[z],"з із зі")) ++z;
    if (z==p->n) return 2;
    /* La cible peut précéder ou suivre le groupe quantifié. Essayer les
       deux longueurs nominales et refuser si la frontière est ambiguë. */
    unsigned lectures=0;
    int echec=2;
    for (unsigned n=1;n<=2 && n+2<p->n;++n) {
        if (z && z!=n) continue;
        Faits candidat={0};
        unsigned b=z ? p->n : p->n-n;
        int code=enumerer(p,z+1,b,true,&candidat);
        if (!code) code=objet(p->m+(z ? 0 : b),n,'m',&candidat.cible);
        if (code==3) echec=3;
        if (code) continue;
        if (++lectures>1) return 3;
        *f=candidat;
        f->ferme=p->ferme;
        strcpy(f->cible.lieu,p->lieu);
    }
    return lectures ? 0 : echec;
}

int lire_faits(const char *texte, size_t taille, Faits *f)
{
    if (!texte || !f || !taille || taille>=LIGNE || memchr(texte,0,taille)) return 2;
    char copie[LIGNE];
    memcpy(copie,texte,taille);
    copie[taille]=0;
    /* Une virgule peut séparer le constat et la question. Les autres
       virgules restent dans l'énumération des groupes nominaux. */
    for (char *p=copie; *p; ++p) if (*p==',') {
        char *q=p+1+strspn(p+1," \t");
        if (!strncmp(q,"скільки ",strlen("скільки ")) ||
            !strncmp(q,"Скільки ",strlen("Скільки "))) *p=';';
        else if (!strncmp(q,"якщо ",strlen("якщо "))) {
            *p=';';
            memset(q,' ',strlen("якщо "));
        }
    }
    Proposition lignes[2]={0};
    unsigned n=0;
    char *suite=NULL;
    for (char *s=strtok_r(copie,".?!;\r\n",&suite);s;s=strtok_r(NULL,".?!;\r\n",&suite)) {
        s+=strspn(s," \t");
        if (!*s) continue;
        if (n==2 || !analyser(&lignes[n++],s)) return 2;
    }
    *f=(Faits){0};
    if (n==1) return question_seule(lignes,f);
    if (n!=2 || lignes[0].question==lignes[1].question) return 2;
    Proposition *p=&lignes[lignes[0].question ? 1 : 0];
    const Proposition *q=&lignes[lignes[0].question ? 0 : 1];
    if (p->reprise && p!=lignes && q->lieu[0] && (!p->eux || q->pluriel))
        strcpy(p->lieu,q->lieu);
    if (!p->lieu[0] || q->ferme || (q->reprise && q==lignes) ||
        (q->eux && !p->pluriel)) return 2;
    int code=objet(q->m,q->n,'m',&f->cible);
    if (code) return code;
    code=enumerer(p,0,p->n,false,f);
    if (code) return code;
    f->ferme=p->ferme;
    strcpy(f->cible.lieu,q->lieu[0] ? q->lieu : p->lieu);
    if (f->ferme && strcmp(p->lieu,f->cible.lieu)) return 3;
    if (p->qualite[0] && q->qualite[0] && strcmp(p->qualite,q->qualite)) return 3;
    return 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les indices portent sur les octets avant le passage aux minuscules.
   Ne jamais effacer un opérateur, une négation ou un mot inconnu. */
bool ir_tokeniser(RecitIR *t, const char *texte, size_t n)
{
    if (!n || n>=LIGNE || memchr(texte,0,n)) return false;
    size_t i=0;
    while (i<n) {
        if (strchr(" \n\t\r",texte[i])) { ++i; continue; }
        if (t->n==IR_MOTS) return false;
        MotIR *m=&t->mots[t->n++];
        m->ancre.debut=(uint16_t)i;
        m->espace_avant=i && texte[i-1]==' ';
        size_t k=0;
        mbstate_t entree={0}, sortie={0};
        bool nombre=texte[i]>='0' && texte[i]<='9';
        while (i<n) {
            wchar_t c;
            size_t lu=mbrtowc(&c,texte+i,n-i,&entree);
            if (!lu || lu>n-i) return false;
            if (c==0x2019 || c==0x02bc) c=39;
            bool chiffre=c>='0' && c<='9';
            bool decimal=(c=='.' || c==',') && i+1<n && texte[i+1]>='0' && texte[i+1]<='9';
            bool lettre=iswalpha((wint_t)c) || c==39;
            if (k && !(nombre?(chiffre || decimal):lettre)) break;
            if (!k) m->majuscule=iswupper((wint_t)c)!=0;
            char octets[16];
            size_t taille=wcrtomb(octets,(wchar_t)towlower((wint_t)c),&sortie);
            if (taille>=sizeof m->texte-k) return false;
            memcpy(m->texte+k,octets,taille);
            k+=taille;
            i+=lu;
            if (!nombre && !lettre) break;
        }
        m->texte[k]=0;
        m->ancre.fin=(uint16_t)i;
    }
    t->fin=t->n;
    return t->n>0;
}

const char *ir_mot(const RecitIR *t)
{
    return t->i<t->fin?t->mots[t->i].texte:"";
}

bool ir_est(const char *s, const char *choix)
{
    size_t n=strlen(s);
    while (*choix) {
        size_t k=strcspn(choix," ");
        if (n==k && !memcmp(s,choix,k)) return true;
        choix+=k+(choix[k]!=0);
    }
    return false;
}

bool ir_prendre(RecitIR *t, const char *choix)
{
    if (t->i==t->fin || !ir_est(ir_mot(t),choix)) return false;
    ++t->i;
    return true;
}

static RefIR nombre(RecitIR *t, unsigned debut, Rat x)
{
    AncreIR avant=t->graphe.ancre;
    t->graphe.ancre=(AncreIR){t->mots[debut].ancre.debut,t->mots[t->i-1].ancre.fin};
    RefIR i=ir_constante(&t->graphe,x);
    t->graphe.ancre=avant;
    return i;
}

RefIR ir_lire_nombre(RecitIR *t)
{
    unsigned debut=t->i;
    const char *s=ir_mot(t);
    Rat x=rat_lire(s,strlen(s));
    if (x.d) ++t->i;
    else if (ir_prendre(t,"половину половина половини пів")) x=rat(1,2);
    else if (ir_prendre(t,"третину третина")) x=rat(1,3);
    else if (ir_prendre(t,"чверть чверті")) x=rat(1,4);
    else {
        const char *mots[5];
        unsigned n=0,v;
        while (t->i+n<t->fin && n<5) { mots[n]=t->mots[t->i+n].texte; ++n; }
        unsigned k=lire_numeral(mots,n,&v);
        if (!k) return 0;
        t->i+=k;
        x=rat(v,1);
    }
    RefIR a=nombre(t,debut,x);
    if (t->i+1<t->fin && !strcmp(ir_mot(t),"/")) {
        const char *b=t->mots[t->i+1].texte;
        Rat d=rat_lire(b,strlen(b));
        if (d.d) {
            t->i+=2;
            RefIR den=nombre(t,t->i-1,d);
            a=ir_calcul(&t->graphe,a,'/',den);
        }
    }
    return a;
}

unsigned ir_nom(RecitIR *t, const char *nom)
{
    if (!*nom || strlen(nom)>=64) return 0;
    for (unsigned i=1;i<=t->nb_noms;++i)
        if (!strcmp(t->noms[i],nom)) return i;
    if (t->nb_noms==IR_NOMS) return 0;
    strcpy(t->noms[++t->nb_noms],nom);
    return t->nb_noms;
}

unsigned ir_agent(RecitIR *t, char cas)
{
    if (t->i==t->fin) return 0;
    const char *mot=ir_mot(t);
    char lemme[64];
    unsigned id=0;
    if (ir_est(mot,"він вона воно вони його її їх нього неї них йому їй")) {
        const char *pronom=ir_est(mot,"нього йому")?"його":ir_est(mot,"неї їй")?"її":
                           ir_est(mot,"них")?"їх":mot;
        id=ir_pronom(t->mentions,t->nb_mentions,pronom);
    } else if (t->mots[t->i].majuscule) {
        if (nom_vesum(mot,cas,lemme)) id=ir_nom(t,lemme);
        else if (cas=='n' && nom_vesum(mot,'a',NULL) && nom_vesum(mot,'q',lemme))
            id=ir_nom(t,lemme);
        else if (cas=='n' && !nom_vesum(mot,'v',NULL) && !nom_vesum(mot,'q',NULL))
            id=ir_nom(t,mot);
    }
    if (id) ++t->i;
    return id;
}

unsigned ir_objet(RecitIR *t)
{
    char lemme[64];
    const char *mot=ir_mot(t);
    if (ir_unite(mot).valeur.d) return 0;
    for (const char *c="mfsgqz";*c;++c) {
        if (!nom_vesum(mot,*c,lemme)) continue;
        ++t->i;
        return ir_nom(t,lemme);
    }
    return 0;
}

/* Une unité sans nombre désigne le facteur de conversion demandé. */
RefIR ir_mesure(RecitIR *t, bool avec_nombre)
{
    unsigned debut=t->i;
    if (avec_nombre && ir_est(ir_mot(t),"$ € ₴")) {
        RefIR monnaie=ir_mesure(t,false);
        RefIR prix=ir_lire_nombre(t);
        return monnaie && prix?ir_calcul(&t->graphe,prix,'*',monnaie):0;
    }
    RefIR v=avec_nombre?ir_lire_nombre(t):0;
    if (avec_nombre && !v) return 0;
    Grandeur unite=ir_unite(ir_mot(t));
    if (unite.valeur.d) ++t->i;
    else {
        unsigned objet=ir_objet(t);
        if (!objet) { t->i=debut; return 0; }
        unite=(Grandeur){rat(1,1),ir_dimension(COMPTE_IR,objet,0)};
    }
    RegistreIR *r=&t->graphe;
    AncreIR avant=r->ancre;
    r->ancre=t->mots[t->i-1].ancre;
    RefIR u=ir_nombre(r,unite);
    r->ancre=avant;
    return avec_nombre?ir_calcul(r,v,'*',u):u;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "exemples.h"
#include "noms.h"
#include <limits.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* La première ligne fournit la structure à comparer. Chaque nombre et
   l'inconnue occupent une case. Les autres mots gardent leur position. */
enum { MAX_MOTS=64, MAX_CASES=5 };
typedef struct {
    char mots[MAX_MOTS][OCTETS];
    unsigned valeurs[MAX_CASES], positions[MAX_CASES];
    unsigned n, cases, inconnue;
    bool egalite, erreur;
} ModeleLigne;

static bool chiffre(char c) { return c>='0' && c<='9'; }

static bool case_nombre(ModeleLigne *p, unsigned valeur, bool inconnue)
{
    if (p->cases==MAX_CASES || p->n==MAX_MOTS) return false;
    strcpy(p->mots[p->n],"#");
    p->positions[p->cases]=p->n++;
    p->valeurs[p->cases++]=valeur;
    if (inconnue) {
        if (p->inconnue) p->erreur=true;
        p->inconnue=p->cases;
    }
    return true;
}

/* La ponctuation des arguments distingue f(2,3) de la décimale 2,3.
   Les opérateurs arithmétiques relèvent des autres lecteurs. */
static bool analyser(const char *texte, size_t taille, ModeleLigne *p)
{
    mbstate_t entree={0}, sortie={0};
    unsigned profondeur=0;
    for (size_t i=0;i<taille;) {
        if (p->n==MAX_MOTS) return false;
        if (chiffre(texte[i])) {
            unsigned valeur=0;
            do {
                if (valeur<=10000) valeur=10*valeur+(unsigned)(texte[i]-'0');
                ++i;
            } while (i<taille && chiffre(texte[i]));
            if (valeur>10000) p->erreur=true;
            if (!case_nombre(p,valeur,false)) return false;
            continue;
        }
        wchar_t c;
        size_t lu=mbrtowc(&c,texte+i,taille-i,&entree);
        if (!lu || lu>taille-i) return false;
        i+=lu;
        if (iswspace(c) || c==0x00a0 || c==0x202f) continue;
        if (c==L'?') {
            if (p->inconnue) {
                if (p->inconnue!=p->cases) p->erreur=true;
            } else if (!case_nombre(p,0,true)) return false;
            continue;
        }
        if (c==L'=' || c==L':' || c==L'→' || c==L'⇒' ||
            (c==L'-' && i<taille && texte[i]=='>')) {
            if (i<taille && texte[i]=='>') ++i;
            if (p->egalite) p->erreur=true;
            p->egalite=true;
            strcpy(p->mots[p->n++],"=");
            continue;
        }
        if (c==L'(' || c==L')' || c==L',') {
            if (c==L'(') ++profondeur;
            if (c==L')') {
                if (!profondeur) p->erreur=true;
                else --profondeur;
            }
            if (c==L',' && !profondeur) {
                if (i>1 && i<taille && chiffre(texte[i-2]) && chiffre(texte[i])) p->erreur=true;
                continue;
            }
            p->mots[p->n++][0]=(char)c;
            continue;
        }
        if (c==L'-' || c==L'−') { p->erreur=true; continue; }
        if (!iswalpha(c)) return false;
        size_t k=0;
        for (;;) {
            if (c==0x2019 || c==0x02bc) c=L'\'';
            char octets[MB_LEN_MAX];
            size_t n=wcrtomb(octets,(wchar_t)towlower((wint_t)c),&sortie);
            if (n==(size_t)-1 || k+n>=OCTETS) return false;
            memcpy(p->mots[p->n]+k,octets,n);
            k+=n;
            if (i==taille) break;
            lu=mbrtowc(&c,texte+i,taille-i,&entree);
            if (!lu || lu>taille-i) return false;
            if (!iswalpha(c) && c!=L'\'' && c!=0x2019 && c!=0x02bc) break;
            i+=lu;
        }
        if (!strcmp(p->mots[p->n],"скільки")) {
            if (!case_nombre(p,0,true)) return false;
        } else ++p->n;
    }
    if (profondeur) p->erreur=true;
    return true;
}

static char accord(unsigned n)
{
    if (n%100>=11 && n%100<=14) return 'm';
    if (n%10==1) return 's';
    return n%10>=2 && n%10<=4 ? 'f' : 'm';
}

/* Un nom peut changer de forme immédiatement après un nombre.
   Les mots inventés sont admis dès qu'ils restent identiques. */
static bool meme_mot(const ModeleLigne *p, const ModeleLigne *q, unsigned i)
{
    if (!strcmp(p->mots[i],q->mots[i])) return true;
    for (unsigned j=0;j<p->cases;++j) {
        if (p->positions[j]+1!=i || q->positions[j]+1!=i) continue;
        char a[64],b[64];
        char role=q->inconnue==j+1 ? 'm' : accord(q->valeurs[j]);
        return nom_vesum(p->mots[i],accord(p->valeurs[j]),a) &&
               nom_vesum(q->mots[i],role,b) && !strcmp(a,b);
    }
    return false;
}

static bool alignee(const ModeleLigne *p, const ModeleLigne *q)
{
    if (q->cases!=p->cases) return false;
    /* L'unité du résultat peut être sous-entendue dans la question. */
    if (q->n!=p->n && !(q->inconnue && q->n==p->positions[p->cases-1]+1 &&
                           p->n==q->n+1 && p->mots[q->n][0]!='#')) return false;
    for (unsigned i=0;i<q->n;++i) if (!meme_mot(p,q,i)) return false;
    return true;
}

int lire_exemples(const char *texte, size_t taille, Exemples *e)
{
    if (!texte || !e || !taille || taille>=LIGNE || memchr(texte,0,taille)) return 2;
    ModeleLigne modele={0};
    Exemples serie={0};
    bool demande=false, erreur=false;
    size_t debut=0;
    for (size_t i=0;i<=taille;++i) {
        if (i<taille && !strchr(".;\r\n",texte[i])) continue;
        if (i>0 && i+1<taille && texte[i]=='.' && chiffre(texte[i-1]) && chiffre(texte[i+1]))
            return 2;
        ModeleLigne ligne={0};
        if (!analyser(texte+debut,i-debut,&ligne)) return serie.n>=2 && modele.egalite ? 3 : 2;
        debut=i+1;
        if (!ligne.n) continue;
        if (demande) return 3;
        if (!serie.n) {
            if (ligne.cases<2 || ligne.inconnue) return 2;
            modele=ligne;
            serie.arite=ligne.cases-1;
            /* Au moins un mot ou signe doit relier l'entrée au résultat. */
            if (ligne.positions[serie.arite]<=ligne.positions[serie.arite-1]+1) return 2;
        } else if (!alignee(&modele,&ligne)) {
            /* Des égalités entre unités différentes forment souvent une
               conversion. Une simple suite de signes égal ne suffit pas. */
            if (serie.n<2 || !ligne.inconnue || (modele.egalite && !ligne.egalite)) return 2;
            return 3;
        }
        erreur|=ligne.erreur;
        if (ligne.inconnue) {
            if (ligne.inconnue!=ligne.cases) return 3;
            memcpy(serie.demande,ligne.valeurs,serie.arite*sizeof(unsigned));
            demande=true;
            continue;
        }
        if (serie.n==16) return 3;
        unsigned resultat=ligne.valeurs[serie.arite];
        for (unsigned j=0;j<serie.n;++j)
            if (!memcmp(serie.entrees[j],ligne.valeurs,serie.arite*sizeof(unsigned)) &&
                serie.sorties[j]!=resultat) erreur=true;
        memcpy(serie.entrees[serie.n],ligne.valeurs,serie.arite*sizeof(unsigned));
        serie.sorties[serie.n++]=resultat;
    }
    if (!demande || serie.n<2) return 2;
    if (erreur) return 3;
    *e=serie;
    return 0;
}

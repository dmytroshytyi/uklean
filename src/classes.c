/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "classes.h"
#include "noms.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX_MOTS_CLASSE=6 };
typedef struct {
    char mots[MAX_MOTS_CLASSE][64];
    unsigned n, i;
    bool pluriel, aucun;
    Classe resultat;
} LectureClasse;

static bool est(const char *s, const char *liste)
{
    while (*liste) {
        size_t n=strcspn(liste," ");
        if (!strncmp(s,liste,n) && !s[n]) return true;
        liste+=n+(liste[n]!=0);
    }
    return false;
}

static bool prendre(LectureClasse *l, const char *liste)
{
    if (l->i>=l->n || !est(l->mots[l->i],liste)) return false;
    ++l->i;
    return true;
}

static bool finit(const char *s, const char *fin)
{
    size_t n=strlen(s), k=strlen(fin);
    return n>=k && !memcmp(s+n-k,fin,k);
}

/* Les entrées sont bornées et les identifiants sortants restent ukrainiens. */
static bool normaliser_mot(const char entree[64], char sortie[64])
{
    const char *fin=memchr(entree,0,64);
    if (!fin || fin==entree) return false;
    mbstate_t lecture={0}, ecriture={0};
    size_t k=0;
    for (const char *p=entree;p<fin;) {
        wchar_t c;
        size_t lu=mbrtowc(&c,p,(size_t)(fin-p),&lecture);
        if (!lu || lu>(size_t)(fin-p)) return false;
        p+=lu;
        c=(wchar_t)towlower(c);
        if (c==0x2019 || c==0x02bc) c=39;
        if (!wcschr(L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'—–-",c)) return false;
        char octets[MB_LEN_MAX];
        size_t m=wcrtomb(octets,c,&ecriture);
        if (m>4 || k+m>=64) return false;
        memcpy(sortie+k,octets,m);
        k+=m;
    }
    sortie[k]=0;
    return true;
}

/* Le sujet d'une règle est un nom commun. Un prénom désigne une personne
   particulière. Une lecture singulière et une lecture plurielle concurrentes
   sont départagées par l'accord avec le prédicat. */
static bool sujet(LectureClasse *l)
{
    bool tous=prendre(l,"усі всі");
    bool chaque=!tous && prendre(l,"кожен кожний кожна кожне усякий всякий усяка всяка усяке всяке");
    if (!tous && !chaque) {
        if (prendre(l,"жодні")) tous=l->aucun=true;
        else if (prendre(l,"жоден жодний жодна жодне")) chaque=l->aucun=true;
    }
    if ((tous && !l->pluriel) || (chaque && l->pluriel) || l->i==l->n) return false;
    l->resultat.universel=tous || chaque;
    const char *s=l->mots[l->i++];
    strcpy(l->resultat.forme,s);
    char *nom=l->resultat.sujet;
    if (!l->pluriel && !l->resultat.universel && est(s,"хтось щось він вона воно")) {
        strcpy(nom,s);
        return true;
    }
    if (nom_vesum(s,l->pluriel?'f':'s',nom) && nom_vesum(s,'q',NULL)) return true;
    return !l->pluriel && !l->resultat.universel && nom_vesum(s,'n',nom);
}

static bool meme_verbe(const char *forme, const char *lemme)
{
    char autre[64];
    return nom_vesum(forme,'v',autre) && !strcmp(lemme,autre);
}

/* VESUM fournit le lemme sans le temps. Les formes perfectives comme
   « засне » ont une terminaison de présent mais expriment le futur.
   Exiger un futur synthétique distinct du même lemme, par exemple
   « спатиме » pour « спить » et « навчатиметься » pour « навчаються ». */
bool classe_present(const char *s, bool pluriel, char lemme[64])
{
    if (!nom_vesum(s,'v',lemme) || !strcmp(lemme,"бути")) return false;
    bool pronominal=finit(lemme,"ся");
    char futur[80];
    int base=(int)strlen(lemme)-(pronominal?(int)strlen("ся"):0);
    snprintf(futur,sizeof futur,"%.*s%s",base,lemme,pronominal?"меться":"ме");
    if (!strcmp(futur,s) || !meme_verbe(futur,lemme)) return false;
    snprintf(futur,sizeof futur,"%.*s%s",base,lemme,pronominal?"муться":"муть");
    if (!strcmp(futur,s)) return false;
    if (pluriel)
        return finit(s,"уть") || finit(s,"ють") || finit(s,"ать") || finit(s,"ять") ||
               finit(s,"уться") || finit(s,"ються") || finit(s,"аться") || finit(s,"яться");
    if (finit(s,"е")) {
        /* La forme en -е ressemble aussi à une deuxième personne du pluriel. */
        char autre[80];
        snprintf(autre,sizeof autre,"%.*sуть",(int)(strlen(s)-strlen("е")),s);
        return meme_verbe(autre,lemme);
    }
    return finit(s,"є") || finit(s,"ить") || finit(s,"їть") || finit(s,"їсть") ||
           finit(s,"ється") || finit(s,"еться") || finit(s,"иться") || finit(s,"їться");
}

static bool attribut(const char *mot, bool pluriel, bool etre, char lemme[64])
{
    if (etre && nom_vesum(mot,'i',lemme)) {
        bool plusieurs=finit(mot,"ми") || finit(mot,"ма");
        return plusieurs==pluriel;
    }
    return nom_vesum(mot,pluriel?'f':'s',lemme);
}

/* « жоден ... не » est une négation unique. « не всі » a une autre portée
   et ne doit pas devenir une proposition universelle négative. */
static bool proposition(LectureClasse *l, bool inverse)
{
    bool neg=false, copule=false, tiret=false;
    const char *mot;
    if (inverse) {
        neg=prendre(l,"не");
        copule=prendre(l,"є");
        if (copule) {
            if (!sujet(l) || l->i==l->n) return false;
            mot=l->mots[l->i++];
        } else {
            if (l->i==l->n) return false;
            mot=l->mots[l->i++];
            if (!sujet(l)) return false;
        }
    } else {
        if (!sujet(l)) return false;
        tiret=prendre(l,"— – -");
        neg=prendre(l,"не");
        copule=prendre(l,"є");
        if (!copule && prendre(l,"це")) tiret=true;
        if (!neg) neg=prendre(l,"не");
        if (l->i==l->n) return false;
        mot=l->mots[l->i++];
    }
    if (l->i!=l->n || (l->aucun && !neg)) return false;
    l->resultat.negatif=neg;
    char nom[64], verbe[64];
    bool membre=(!inverse || copule) && attribut(mot,l->pluriel,copule,nom);
    bool action=!copule && !tiret && classe_present(mot,l->pluriel,verbe);
    if (membre==action) return false;
    l->resultat.type=membre?MEMBRE:ACTIVITE;
    strcpy(l->resultat.predicat,membre?nom:verbe);
    return true;
}

bool lire_classe(const char mots[][64], unsigned n, Classe *c)
{
    if (!mots || !c || n<2 || n>MAX_MOTS_CLASSE) return false;
    LectureClasse entree={.n=n};
    for (unsigned i=0;i<n;++i)
        if (!normaliser_mot(mots[i],entree.mots[i])) return false;
    bool trouve=false;
    Classe unique={0};
    for (unsigned ordre=0;ordre<2;++ordre)
        for (unsigned nombre=0;nombre<2;++nombre) {
            LectureClasse l=entree;
            l.pluriel=nombre!=0;
            if (!proposition(&l,ordre!=0)) continue;
            if (trouve) return false;
            unique=l.resultat;
            trouve=true;
        }
    if (trouve) *c=unique;
    return trouve;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "prose.h"
#include "numeraux.h"
#include "noms.h"
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Les champs suivent l'ordre du réseau. Les conditions portent sur le
   paquet reçu. Une action décrit la nouvelle valeur d'un seul champ. */
enum { CHAMPS=24, REGLES=48, JETONS=512, BITS=512 };
/* Un indice non nul désigne un autre champ du paquet reçu. */
typedef struct { unsigned indice, constante; } Operande;
typedef struct {
    const char *nom;
    unsigned largeur, entree, sortie;
    Operande valeur;
    char action;
    bool fourni;
} Champ;
typedef struct { unsigned champ; Operande valeur; const char *test; bool rejet; } Condition;
typedef struct {
    Champ champs[CHAMPS];
    Condition regles[REGLES];
    unsigned n, bits, nr, fournis, cible;
    bool rejete;
} Format;
typedef struct {
    char texte[2*LIGNE];
    const char *mot[JETONS];
    unsigned i, n;
} Lecture;

static bool lexemes(Lecture *l, const char *s, size_t taille)
{
    size_t k=0;
    mbstate_t entree={0}, sortie={0};
    bool ouvert=false;
    while (taille) {
        wchar_t c;
        size_t lu=mbrtowc(&c,s,taille,&entree);
        if (!lu || lu>taille || k+8>=sizeof l->texte || l->n>=JETONS-2) return false;
        taille-=lu;
        s+=lu;
        if (c==0x2019 || c==0x02bc) c=39;
        if (iswalnum(c) || c=='_' || c==39) {
            if (!ouvert) l->mot[l->n++]=l->texte+k;
            char a[MB_LEN_MAX];
            size_t n=wcrtomb(a,(wchar_t)towlower(c),&sortie);
            if (n>4) return false;
            memcpy(l->texte+k,a,n);
            k+=n;
            ouvert=true;
            continue;
        }
        if (ouvert) l->texte[k++]=0;
        ouvert=false;
        if (c=='\n' || c=='\r') {
            if (l->n && !strchr(".;:!?,",*l->mot[l->n-1])) l->mot[l->n++]=".";
            continue;
        }
        if (iswspace(c) || c==0xa0 || c==0x202f) continue;
        if (c==0x2013 || c==0x2014) c=':';
        if (c==0x2264 || c==0x2265 || c==0x2260) {
            l->mot[l->n++]=c==0x2264 ? "<=" : c==0x2265 ? ">=" : "!=";
            continue;
        }
        if (!wcschr(L".,:;=!?<>-()+*",c)) return false;
        l->mot[l->n++]=l->texte+k;
        l->texte[k++]=(char)c;
        if (wcschr(L"<>!=",c) && taille && *s=='=') {
            l->texte[k++]='=';
            ++s;
            --taille;
        }
        l->texte[k++]=0;
    }
    l->texte[k]=0;
    return l->n!=0;
}

static const char *mot(const Lecture *l)
{
    return l->i<l->n ? l->mot[l->i] : "";
}

static bool prendre(Lecture *l, const char *groupe)
{
    const char *s=mot(l);
    size_t n=strlen(s);
    while (*groupe) {
        size_t k=strcspn(groupe," ");
        if (n && n==k && !memcmp(s,groupe,n)) { ++l->i; return true; }
        groupe+=k+(groupe[k]!=0);
    }
    return false;
}

static bool nombre(Lecture *l, unsigned *n)
{
    const char *s=mot(l);
    if (*s>='0' && *s<='9') {
        uint64_t x=0;
        for (;*s;++s) {
            if (*s<'0' || *s>'9') return false;
            x=x*10+(unsigned)(*s-'0');
            if (x>UINT32_MAX) return false;
        }
        *n=(unsigned)x;
        ++l->i;
        return true;
    }
    unsigned lus=lire_numeral(l->mot+l->i,l->n-l->i,n);
    l->i+=lus;
    return lus!=0;
}

static int indice(const Format *p, const char *nom)
{
    for (unsigned j=0;j<p->n;++j)
        if (!strcmp(nom,p->champs[j].nom)) return (int)j;
    return -1;
}

static bool identifiant(const char *s)
{
    size_t n=strlen(s);
    if (!n || n>=64 || (*s>='0' && *s<='9')) return false;
    for (;*s;++s)
        if ((unsigned char)*s<128 && !(*s>='a' && *s<='z') &&
            !(*s>='0' && *s<='9') && *s!='_' && *s!=39) return false;
    return true;
}

static bool separateur(Lecture *l)
{
    bool virgule=prendre(l,",");
    return prendre(l,"і й та") || virgule;
}

static bool declaration(Lecture *l, Format *p)
{
    prendre(l,"у в");
    prendre(l,"пакет заголовок кадр пакеті заголовку кадрі");
    prendre(l,"має містить включає є");
    prendre(l,"такі наступні");
    prendre(l,"поля параметри");
    prendre(l,"заголовка заголовку пакета кадру");
    prendre(l,":");
    do {
        prendre(l,"поле");
        bool inverse=prendre(l,"для під на");
        const char *nom=mot(l);
        if (!identifiant(nom) || p->n>=CHAMPS || indice(p,nom)>=0) return false;
        ++l->i;
        prendre(l,": - =");
        if (inverse && !prendre(l,"виділено відведено передбачено виділили")) return false;
        bool parenthese=prendre(l,"(");
        prendre(l,"має містить займає завдовжки довжиною розміром шириною на у в");
        unsigned largeur;
        if (!nombre(l,&largeur) || !largeur || largeur>32) return false;
        if (prendre(l,"байт байти байтів октет октети октетів")) largeur*=8;
        else if (!prendre(l,"біт біти бітів біта")) return false;
        if (largeur>32 || p->bits+largeur>BITS || (parenthese && !prendre(l,")"))) return false;
        p->champs[p->n++]=(Champ){.nom=nom,.largeur=largeur};
        p->bits+=largeur;
    } while (separateur(l));
    return true;
}

static int champ(Lecture *l, const Format *p)
{
    prendre(l,"значення");
    prendre(l,"поле поля");
    const char *nom=mot(l);
    int i=indice(p,nom);
    /* Le cas grammatical change parfois entre la déclaration et la
       question. Accepter le lemme de VESUM seulement s'il est unique. */
    char lemme[64], forme[64];
    if (i<0 && (nom_vesum(nom,'s',lemme) || nom_vesum(nom,'f',lemme))) {
        for (unsigned j=0;j<p->n;++j) {
            if (!nom_vesum(p->champs[j].nom,'s',forme) || strcmp(lemme,forme)) continue;
            if (i>=0) return -1;
            i=(int)j;
        }
    }
    if (i>=0) ++l->i;
    return i;
}

static bool donnees(Lecture *l, Format *p)
{
    prendre(l,"пакет пакета значення поля");
    prendre(l,":");
    do {
        int i=champ(l,p);
        if (i<0 || p->champs[i].fourni) return false;
        Champ *c=&p->champs[i];
        prendre(l,"= : дорівнює має");
        if (!nombre(l,&c->entree) || (uint64_t)c->entree>=(UINT64_C(1)<<c->largeur)) return false;
        c->fourni=true;
        ++p->fournis;
    } while (separateur(l));
    return true;
}

static const char *comparaison(Lecture *l)
{
    if (prendre(l,"= == дорівнює дорівнювати рівне рівним становить")) return "=";
    if (prendre(l,"!= відрізняється")) { prendre(l,"від"); return "≠"; }
    if (prendre(l,">=")) return "≥";
    if (prendre(l,"<=")) return "≤";
    if (prendre(l,">")) return ">";
    if (prendre(l,"<")) return "<";
    bool non=prendre(l,"не");
    if (non && prendre(l,"дорівнює дорівнювати")) return "≠";
    bool petit=prendre(l,"менше менший менша меншим меншою");
    if (!petit && !prendre(l,"більше більший більша більшим більшою")) return NULL;
    if (prendre(l,"або")) {
        if (non || !prendre(l,"дорівнює дорівнювати")) return NULL;
        return petit ? "≤" : "≥";
    }
    prendre(l,",");
    prendre(l,"за від ніж");
    return petit ? (non ? "≥" : "<") : (non ? "≤" : ">");
}

static bool operande(Lecture *l, const Format *p, Operande *v)
{
    if (nombre(l,&v->constante)) return true;
    int i=champ(l,p);
    if (i<0) return false;
    v->indice=(unsigned)i+1;
    return true;
}

static unsigned valeur_de(const Format *p, Operande v)
{
    return v.indice ? p->champs[v.indice-1].entree : v.constante;
}

static void ecrire(FILE *f, Operande v)
{
    if (v.indice) fprintf(f,"h.f%u",v.indice);
    else fprintf(f,"%u",v.constante);
}

static bool regle(Lecture *l, Format *p)
{
    bool rejeter=prendre(l,"відкинь відкидай відхили відхиляй відкинути відкидати");
    if (rejeter) {
        prendre(l,"пакет кадр");
        prendre(l,",");
    }
    bool si=prendre(l,"якщо коли");
    if (rejeter && !si) return false;
    prendre(l,"вимагай перевір умова");
    prendre(l,":");
    int i=champ(l,p);
    if (i<0 || p->nr==REGLES) return false;
    prendre(l,"має повинен повинна повинно мусить");
    prendre(l,"бути");
    const char *test=comparaison(l);
    Operande v={0};
    if (!test || !operande(l,p,&v)) return false;
    if (si && !rejeter) {
        prendre(l,",");
        prendre(l,"то");
        if (!prendre(l,"відкинь відкидай відхили відхиляй відкинути відкидати")) return false;
        prendre(l,"пакет кадр");
        rejeter=true;
    }
    p->regles[p->nr++]=(Condition){(unsigned)i,v,test,rejeter};
    return true;
}

static bool instruction(Lecture *l, Format *p)
{
    if (prendre(l,"пакет приклад дані значення вхід вхідний надійшов отримано")) return donnees(l,p);
    if (prendre(l,"поверни покажи виведи повернути вивести результат знайди визнач який яка яке скільки")) {
        prendre(l,":");
        prendre(l,"буде стане становить дорівнює");
        int i=champ(l,p);
        if (prendre(l,"після") && !prendre(l,"обробки передачі пересилання оброблення")) return false;
        if (i<0 || p->cible) return false;
        p->cible=(unsigned)i+1;
        return true;
    }
    unsigned debut=l->i;
    int i=champ(l,p);
    char op=prendre(l,"зменш зменши зменшити зменшуй зменшується відніми -") ? '-' :
        prendre(l,"збільш збільши збільшити збільшуй збільшується додай +") ? '+' :
        prendre(l,"помнож помножити множиться *") ? '*' :
        prendre(l,"встанови запиши задай стає отримує") ? '=' : 0;
    if (!op) {
        l->i=debut;
        return regle(l,p);
    }
    if (i<0) i=champ(l,p);
    if (i<0 || p->champs[i].action) return false;
    prendre(l,"на = у в");
    if (!operande(l,p,&p->champs[i].valeur)) return false;
    p->champs[i].action=op;
    return true;
}

/* Le calcul C donne une référence indépendante du programme produit. */
static bool satisfait(unsigned x, const char *test, unsigned y)
{
    if (!strcmp(test,"=")) return x==y;
    if (!strcmp(test,"≠")) return x!=y;
    if (!strcmp(test,"<")) return x<y;
    if (!strcmp(test,"≤")) return x<=y;
    if (!strcmp(test,">")) return x>y;
    return x>=y;
}

/* Deux passages permettent de poser la question avant de définir les champs.
   Seul l'ordre relatif des déclarations fixe la position des bits. */
static bool analyser(Lecture *l, Format *p)
{
    unsigned total=l->n;
    for (unsigned passe=0;passe<2;++passe) {
        for (unsigned i=0;i<total;) {
            unsigned debut=i;
            bool schema=false;
            while (i<total && (l->mot[i][1] || !strchr(".;!?",*l->mot[i]))) {
                l->i=i++;
                if (prendre(l,"біт біти бітів біта байт байти байтів октет октети октетів"))
                    schema=true;
            }
            if (debut==i) return false;
            if (schema==(passe==0)) {
                l->i=debut;
                l->n=i;
                if (!(schema ? declaration(l,p) : instruction(l,p)) || l->i!=i) return false;
                l->n=total;
            }
            ++i;
        }
    }
    if (!p->bits || p->bits%8 || (p->fournis && p->fournis!=p->n) || (p->cible && !p->fournis))
        return false;
    for (unsigned j=0;j<p->nr;++j) {
        Condition *r=&p->regles[j];
        unsigned v=p->champs[r->champ].entree;
        if (satisfait(v,r->test,valeur_de(p,r->valeur))==r->rejet) p->rejete=true;
    }
    for (unsigned j=0;j<p->n;++j) {
        Champ *c=&p->champs[j];
        uint64_t v=c->entree;
        unsigned x=valeur_de(p,c->valeur);
        if (c->action=='+') v+=x;
        if (c->action=='*') v*=x;
        if (c->action=='-') {
            if (v<x) p->rejete=true;
            else v-=x;
        }
        if (c->action=='=') v=x;
        if (v>=(UINT64_C(1)<<c->largeur)) p->rejete=true;
        c->sortie=(unsigned)v;
    }
    return true;
}

/* Un nom libre reste dans un commentaire. Les identifiants Lean, les
   opérateurs et les constantes proviennent uniquement du modèle typé. */
static void entete(FILE *f, const Format *p)
{
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\nnamespace Paquet\n\n"
          "structure Entete where\n",f);
    for (unsigned i=0;i<p->n;++i)
        fprintf(f,"  f%u : Nat  -- %s, %u bits\n",i+1,p->champs[i].nom,p->champs[i].largeur);
    fputs("  deriving DecidableEq, Repr\n\n"
          "def bornes (h : Entete) : Bool :=\n  ",f);
    for (unsigned i=0;i<p->n;++i)
        fprintf(f,"%sdecide (h.f%u < 2 ^ %u)",i ? " &&\n  " : "",i+1,p->champs[i].largeur);
    fputs("\n\n-- Les premiers bits du premier champ passent en premier sur le fil.\n"
          "def encoder (h : Entete) (donnees : List UInt8) : Option (List UInt8) := do\n"
          "  guard (bornes h)\n  let n := 0\n",f);
    for (unsigned i=0;i<p->n;++i)
        fprintf(f,"  let n := n * 2 ^ %u + h.f%u\n",p->champs[i].largeur,i+1);
    fprintf(f,"  return (List.range %u).reverse.map (fun i => UInt8.ofNat (n / 256 ^ i)) ++ donnees\n\n"
            "def decoder (xs : List UInt8) : Option (Entete × List UInt8) := do\n"
            "  guard (xs.length ≥ %u)\n  let (octets, donnees) := xs.splitAt %u\n"
            "  let n := octets.foldl (fun x b => 256 * x + b.toNat) 0\n"
            "  let h : Entete := {\n",p->bits/8,p->bits/8,p->bits/8);
    unsigned reste=p->bits;
    for (unsigned i=0;i<p->n;++i) {
        reste-=p->champs[i].largeur;
        fprintf(f,"    f%u := (n / 2 ^ %u) %% (2 ^ %u)\n",i+1,reste,p->champs[i].largeur);
    }
    fputs("  }\n  return (h, donnees)\n\n",f);
}

static void traitement(FILE *f, const Format *p)
{
    fputs("def autorise (h : Entete) : Bool :=\n  bornes h",f);
    for (unsigned j=0;j<p->nr;++j) {
        const Condition *r=&p->regles[j];
        fprintf(f," &&\n  %sdecide (h.f%u %s ",r->rejet ? "!" : "",r->champ+1,r->test);
        ecrire(f,r->valeur);
        fputc(')',f);
    }
    bool remplace=true;
    for (unsigned i=0;i<p->n;++i) {
        const Champ *c=&p->champs[i];
        if (c->action=='-') {
            fprintf(f," &&\n  decide (h.f%u ≥ ",i+1);
            ecrire(f,c->valeur);
            fputc(')',f);
        }
        if (c->action!='=' || c->valeur.indice) remplace=false;
    }
    fprintf(f,"\n\ndef modifier (%s : Entete) : Entete := {\n",remplace ? "_" : "h");
    for (unsigned i=0;i<p->n;++i) {
        const Champ *c=&p->champs[i];
        fprintf(f,"  f%u := ",i+1);
        if (c->action=='=') ecrire(f,c->valeur);
        else {
            fprintf(f,"h.f%u",i+1);
            if (c->action) {
                fprintf(f," %c ",c->action);
                ecrire(f,c->valeur);
            }
        }
        fputc('\n',f);
    }
    fputs("}\n\ndef traiter (h : Entete) : Option Entete :=\n"
          "  if autorise h && bornes (modifier h) then some (modifier h) else none\n\n"
          "theorem surete (h y : Entete) (ok : traiter h = some y) :\n"
          "    autorise h = true ∧ bornes y = true := by\n"
          "  unfold traiter at ok\n  split at ok\n  · rename_i test\n"
          "    cases ok\n    exact Bool.and_eq_true_iff.mp test\n  · contradiction\n\n"
          "def transmettre (xs : List UInt8) : Option (List UInt8) := do\n"
          "  let (h, donnees) ← decoder xs\n  let y ← traiter h\n  encoder y donnees\n\n",f);
}

static void octets(FILE *f, const Format *p)
{
    unsigned v=0, bits=0;
    fputc('[',f);
    for (unsigned i=0;i<p->n;++i) {
        const Champ *c=&p->champs[i];
        for (unsigned k=c->largeur;k>0;--k) {
            v=2*v+((c->entree>>(k-1))&1u);
            ++bits;
            if (bits%8==0) {
                fprintf(f,"%s%u",bits==8 ? "" : ", ",v);
                v=0;
            }
        }
    }
    fputc(']',f);
}

static void scenario(FILE *f, const Format *p)
{
    if (!p->fournis) {
        fprintf(f,"-- Sans paquet d'essai, afficher la taille de l'en-tête en octets.\n"
                  "#eval (%u : Nat)\n\nend Paquet\n",p->bits/8);
        return;
    }
    fputs("def exemple : Entete := ⟨",f);
    for (unsigned i=0;i<p->n;++i) fprintf(f,"%s%u",i ? ", " : "",p->champs[i].entree);
    fputs("⟩\ndef fil : List UInt8 := ",f);
    octets(f,p);
    fputs("\n\ntheorem codage : encoder exemple [] = some fil := by decide +kernel\n"
          "theorem lecture : decoder fil = some (exemple, []) := by decide +kernel\n"
          "theorem transfert : transmettre fil = ",f);
    if (p->rejete) fputs("none",f);
    else {
        fputs("encoder ⟨",f);
        for (unsigned i=0;i<p->n;++i) fprintf(f,"%s%u",i ? ", " : "",p->champs[i].sortie);
        fputs("⟩ []",f);
    }
    fprintf(f," := by decide +kernel\n\n-- Le programme conserve le rejet comme une valeur distincte.\n"
            "def observation : Option Nat := do\n  let xs ← transmettre fil\n"
            "  let (%s, _) ← decoder xs\n  return ",p->cible ? "h" : "_");
    if (p->cible) fprintf(f,"h.f%u\n",p->cible);
    else fputs("1\n",f);
    fputs("theorem resultat : observation = ",f);
    if (p->rejete) fputs("none",f);
    else fprintf(f,"some %u",p->cible ? p->champs[p->cible-1].sortie : 1);
    fputs(" := by decide +kernel\n#eval observation.getD 0\n\nend Paquet\n",f);
}

int protocole_paquet(const char *texte, size_t taille, Ligne *formule, FILE *sortie)
{
    Lecture l={0};
    Format p={0};
    if (!texte || !formule || !taille || taille>=LIGNE || !lexemes(&l,texte,taille)) return 2;
    bool unite=false, structure=false;
    for (unsigned i=0;i<l.n;++i) {
        l.i=i;
        if (prendre(&l,"біт біти бітів біта байт байти байтів октет октети октетів")) unite=true;
        else if (prendre(&l,"пакет заголовок поле поля заголовка кадр пакеті заголовку")) structure=true;
    }
    if (!unite || !structure) return 2;
    if (!analyser(&l,&p)) return 3;
    const char *statut=!p.fournis ? "taille" : p.rejete ? "rejet" : p.cible ? "champ" : "accord";
    unsigned v=!p.fournis ? p.bits/8 : p.rejete ? 0 : p.cible ? p.champs[p.cible-1].sortie : 1;
    snprintf(formule->texte,sizeof formule->texte,"?paquet %u %u %s %u",p.n,p.bits,statut,v);
    if (!sortie) return 0;
    entete(sortie,&p);
    traitement(sortie,&p);
    scenario(sortie,&p);
    return ferror(sortie) ? 5 : 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "discours.h"
#include "noms.h"
#include "inference.h"
#include "classes.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* Chaque argument conserve sa forme pour ne pas assimiler deux nombres,
   deux temps ou deux prépositions au seul motif que le lemme coïncide. */

typedef enum { SUJET, OBJET, LIEU, GENITIF, INSTRUMENT, ALTERNATIVE, INCONNU } Role;
typedef struct {
    char forme[64], lemme[64], preposition[16];
    Role role;
    bool sujet, objet;
} Argument;

typedef struct {
    unsigned debut, fin, n;
    Emploi emploi;
    bool question, negatif, incertain;
    char verbe[64], forme[64];
    Argument args[MOTS_PHRASE];
} Clause;
typedef struct {
    char mot[MOTS_PHRASE][64];
    unsigned n;
    unsigned debut[MOTS_PHRASE];
    bool incomplet;
} Mots;

static bool est(const char *s, const char *liste)
{
    size_t n=strlen(s);
    while (*liste) {
        size_t k=strcspn(liste," ");
        if (n==k && !memcmp(s,liste,k)) return true;
        liste+=k+(liste[k]!=0);
    }
    return false;
}

static bool lettre(wchar_t c)
{
    return c!=0 && wcschr(L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя'",c)!=NULL;
}

/* Le texte intégral est cité par Texte.original. Aucun mot étranger à
   cet alphabet ne passe dans les littéraux du graphe. */
static bool analyser(const char *forme, char role, char lemme[64])
{
    char resultat[64];
    if (!nom_vesum(forme,role,resultat)) return false;
    size_t i=0, n=strlen(resultat);
    mbstate_t etat={0};
    while (i<n) {
        wchar_t c;
        size_t k=mbrtowc(&c,resultat+i,n-i,&etat);
        if (!k || k>n-i || !lettre(c)) return false;
        i+=k;
    }
    strcpy(lemme,resultat);
    return true;
}

static Role complement(Argument *a)
{
    const char *p=a->preposition;
    if (est(p,"у в на при по") &&
        (analyser(a->forme,'l',a->lemme) || analyser(a->forme,'r',a->lemme))) return LIEU;
    if (est(p,"із з зі до від для без біля після") && analyser(a->forme,'g',a->lemme))
        return GENITIF;
    if ((!*p || est(p,"із з зі над під перед між за")) && analyser(a->forme,'i',a->lemme))
        return INSTRUMENT;
    return INCONNU;
}

static void relever(Argument *a)
{
    a->role=complement(a);
    if (a->role!=INCONNU || *a->preposition) return;
    if (est(a->forme,"я ми ти ви він вона воно вони хтось щось")) {
        strcpy(a->lemme,a->forme);
        a->role=ALTERNATIVE;
        a->sujet=true;
        return;
    }
    if (analyser(a->forme,'n',a->lemme)) {
        a->sujet=true;
        a->objet=nom_vesum(a->forme,'p',NULL);
    } else if (analyser(a->forme,'s',a->lemme)) {
        a->sujet=!strcmp(a->forme,a->lemme);
        a->objet=!a->sujet || !nom_vesum(a->lemme,'a',NULL);
    } else if (analyser(a->forme,'f',a->lemme)) {
        a->sujet=true;
        a->objet=!nom_vesum(a->lemme,'a',NULL);
    } else if (analyser(a->forme,'p',a->lemme) || analyser(a->forme,'g',a->lemme)) {
        a->objet=nom_vesum(a->lemme,'a',NULL) || nom_vesum(a->lemme,'n',NULL);
    }
    if (a->sujet || a->objet) a->role=ALTERNATIVE;
}

/* Essayer chaque sujet compatible avec les cas relevés. Un seul objet
   direct est admis. Une égalité entre deux lectures reste visible. */
static void attribuer(Clause *c)
{
    unsigned solutions=0, sujet=0;
    for (unsigned i=0;i<c->n;++i) {
        if (!c->args[i].sujet) continue;
        unsigned objets=0;
        bool possible=true;
        for (unsigned j=0;j<c->n;++j) {
            Argument *a=c->args+j;
            if (j==i || a->role!=ALTERNATIVE) continue;
            if (!a->objet || ++objets>1) possible=false;
        }
        if (possible) { ++solutions; sujet=i; }
    }
    if (solutions!=1) { c->incertain=true; return; }
    for (unsigned i=0;i<c->n;++i)
        if (c->args[i].role==ALTERNATIVE) c->args[i].role=i==sujet ? SUJET : OBJET;
}

static int ordre(const void *x, const void *y)
{
    const Argument *a=x,*b=y;
    if (a->role!=b->role) return (int)a->role-(int)b->role;
    int r=strcmp(a->preposition,b->preposition);
    return r?r:strcmp(a->forme,b->forme);
}

static void interpreter(Clause *c, const Mots *p)
{
    const char *prep="";
    bool negation=false;
    c->incertain=p->incomplet || (c->question && c->emploi!=LIBRE);
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        if (!i && c->question && est(s,"чи")) continue;
        if (!i && c->emploi==CONDITION && est(s,"якщо")) continue;
        if (!i && c->emploi==CONSEQUENCE && est(s,"то тоді")) continue;
        if (est(s,"якщо то тоді")) c->incertain=true;
        if (est(s,"не") && !negation && !*prep) { negation=true; continue; }
        if (!*prep && est(s,"у в на при по із з зі до від для без біля після над під перед між за")) {
            prep=s;
            if (negation) c->incertain=true;
            continue;
        }
        char lemme[64];
        if (!*prep && analyser(s,'v',lemme)) {
            if (*c->verbe) c->incertain=true;
            else {
                strcpy(c->verbe,lemme);
                strcpy(c->forme,s);
                c->negatif=negation;
                negation=false;
                continue;
            }
        }
        Argument *a=c->args+c->n++;
        strcpy(a->forme,s);
        strcpy(a->preposition,prep);
        prep="";
        relever(a);
        if (negation || a->role==INCONNU) c->incertain=true;
    }
    if (!*c->verbe || negation || *prep) c->incertain=true;
    attribuer(c);
    qsort(c->args,c->n,sizeof *c->args,ordre);
}

/* Le dictionnaire donne les lectures possibles. L'identité de la personne,
   le temps du verbe et les compléments restent distincts. */
static bool nommer(const Mots *m, Clause *c, Proposition *p)
{
    Classe classe;
    if (m->incomplet || !lire_classe(m->mot,m->n,&classe)) return false;
    if (classe.universel && (c->emploi!=LIBRE || c->question)) return false;
    p->variable=classe.universel;
    if (p->variable) snprintf(p->classe,sizeof p->classe,"C %s",classe.sujet);
    else strcpy(p->sujet,classe.forme);
    snprintf(p->predicat,sizeof p->predicat,"%c %s",
             classe.type==MEMBRE?'C':'V',classe.predicat);
    p->negatif=c->negatif=classe.negatif;
    strcpy(c->verbe,classe.type==MEMBRE?"бути":classe.predicat);
    strcpy(c->forme,c->verbe);
    c->n=1;
    c->args[0].role=SUJET;
    strcpy(c->args[0].forme,classe.forme);
    strcpy(c->args[0].lemme,classe.sujet);
    if (classe.type==MEMBRE) {
        c->n=2;
        c->args[1].role=OBJET;
        strcpy(c->args[1].forme,classe.predicat);
        strcpy(c->args[1].lemme,classe.predicat);
    }
    return true;
}

/* Deux suites inconnues peuvent désigner le même énoncé littéral. Ne
   permuter aucun de leurs termes et ne leur attribuer aucun sens externe. */
static void citer_mots(Clause *c, Proposition *p, const Mots *m)
{
    if (m->incomplet || !m->n) return;
    strcpy(p->predicat,"L");
    for (unsigned i=0;i<m->n;++i) {
        strcat(p->predicat," ");
        strcat(p->predicat,m->mot[i]);
    }
    p->litteral=true;
    p->negatif=c->negatif=false;
}

/* Le sujet de « якщо хтось ... » devient une variable. Une occurrence
   pronominale dans la même règle reprend cette variable. */
static void normaliser(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    p->question=c->question;
    p->emploi=c->emploi;
    if (nommer(m,c,p)) return;
    interpreter(c,m);
    if (c->incertain) {
        citer_mots(c,p,m);
        p->incertain=!p->litteral;
        return;
    }
    const char *sujet=c->args[0].forme;
    if (c->emploi==CONDITION && est(sujet,"хтось щось")) {
        p->variable=true;
        *variable=true;
    } else if (*variable && est(sujet,"він вона воно той та")) p->variable=true;
    else strcpy(p->sujet,sujet);
    char lemme[64];
    bool present=classe_present(c->forme,false,lemme) || classe_present(c->forme,true,lemme);
    snprintf(p->predicat,sizeof p->predicat,"%c %s",present?'V':'F',present?lemme:c->forme);
    p->negatif=c->negatif;
    for (unsigned i=1;i<c->n;++i) {
        const Argument *a=c->args+i;
        size_t k=strlen(p->predicat);
        const char *prep=est(a->preposition,"у в")?"у":a->preposition;
        int n=snprintf(p->predicat+k,sizeof p->predicat-k," %u %s %s",a->role,prep,a->forme);
        if (n<0 || (size_t)n>=sizeof p->predicat-k) { p->incertain=true; return; }
    }
}

typedef struct {
    Clause *clauses;
    Proposition *texte;
    unsigned n, phrase;
    bool partiel, variable;
} Lecture;

/* Un groupe nominal ou un complément coordonné ne suffit pas pour créer
   deux faits. Exiger une lecture verbale de chaque côté de la liaison. */
static bool predication(const Mots *m, unsigned a, unsigned b)
{
    for (unsigned i=a;i<b;++i)
        if (nom_vesum(m->mot[i],'v',NULL) || est(m->mot[i],"— – -")) return true;
    return false;
}

static void separer(Lecture *l, const Mots *m, unsigned debut, unsigned fin,
                    Emploi emploi, bool question)
{
    unsigned a=0;
    if (m->n && ((question && est(m->mot[0],"чи")) ||
        (emploi==CONDITION && est(m->mot[0],"якщо")) ||
        (emploi==CONSEQUENCE && est(m->mot[0],"то тоді")))) ++a;
    bool tronque=m->incomplet;
    for (unsigned b=a;b<=m->n;++b) {
        if (b!=m->n && (question || emploi==CONSEQUENCE || tronque ||
            !est(m->mot[b],"і й та") || !predication(m,a,b) ||
            !predication(m,b+1,m->n))) continue;
        if (l->n==CLAUSES) { l->partiel=true; return; }
        Clause *c=l->clauses+l->n;
        Proposition *p=l->texte+l->n++;
        c->debut=debut;
        c->fin=b==m->n?fin:m->debut[b];
        c->question=question;
        c->emploi=emploi;
        p->phrase=l->phrase;
        Mots extrait={.n=b-a,.incomplet=tronque};
        memcpy(extrait.mot,m->mot+a,(b-a)*sizeof *m->mot);
        normaliser(c,p,&extrait,&l->variable);
        if (b==m->n) break;
        a=b+1;
        debut=m->debut[a];
    }
}

/* Les positions sont en caractères Unicode. Le passage original reste
   disponible, même quand aucune analyse grammaticale n'est certaine. */
static int decouper(const char *s, size_t n, Lecture *l)
{
    mbstate_t entree={0}, sortie={0};
    Mots mots={0};
    size_t i=0,k=0;
    unsigned debut=0,position=0,debut_mot=0;
    bool suite=false;
    for (;;) {
        wchar_t c=L'.';
        bool fin=i==n;
        if (!fin) {
            size_t lu=mbrtowc(&c,s+i,n-i,&entree);
            if (lu>n-i) return 2;
            i+=lu?lu:1;
            c=(wchar_t)towlower((wint_t)c);
            ++position;
        }
        if (c==0x2019 || c==0x02bc) c=39;
        if (lettre(c) || (c>='0' && c<='9') || (c>='a' && c<='z')) {
            if (!k) debut_mot=position-1;
            char octets[16];
            size_t len=wcrtomb(octets,c,&sortie);
            if (len>4 || mots.n==MOTS_PHRASE || k+len>=64) mots.incomplet=true;
            else { memcpy(mots.mot[mots.n]+k,octets,len); k+=len; }
            continue;
        }
        bool si=!suite && mots.n && est(mots.mot[0],"якщо");
        bool alors=si && k && mots.n<MOTS_PHRASE && iswspace((wint_t)c) &&
                   est(mots.mot[mots.n],"то тоді");
        if (k && !alors) mots.debut[mots.n++]=debut_mot;
        k=0;
        bool condition=alors || (c==',' && !suite && mots.n && est(mots.mot[0],"якщо"));
        if (suite && !mots.n && c=='\n') continue;
        if (condition || (c && wcschr(L".?!;\n？",c))) {
            if (mots.n || mots.incomplet) {
                separer(l,&mots,debut,alors?debut_mot:position,
                        condition?CONDITION:suite?CONSEQUENCE:LIBRE,c=='?' || c==L'？');
                if (l->partiel) return 0;
                mots=(Mots){0};
            }
            if (!condition) { ++l->phrase; l->variable=false; }
            suite=condition;
            debut=alors ? debut_mot : position;
        } else if (c && wcschr(L"—–-",c) && mots.n<MOTS_PHRASE) {
            strcpy(mots.mot[mots.n],"—");
            mots.debut[mots.n++]=position-1;
        } else if (!iswspace((wint_t)c)) mots.incomplet=true;
        if (fin) return 0;
    }
}

static void ecrire_clause(FILE *f, const Clause *c)
{
    static const char *const roles[]={
        "sujet","objet","lieu","genitif","instrument","sujetOuObjet","inconnu"
    };
    static const char *const emplois[]={"libre","condition","consequence"};
    fprintf(f,"  ⟨%u, %u, .%s, %s, %s, %s, ⟨\"%s\", \"%s\", [",
            c->debut,c->fin,emplois[c->emploi],c->question?"true":"false",c->negatif?"true":"false",
            c->incertain?"false":"true",c->verbe,c->forme);
    for (unsigned j=0;j<c->n;++j) {
        const Argument *a=c->args+j;
        fprintf(f,"%s⟨.%s, \"%s\", \"%s\", \"%s\"⟩",
                j?", ":"",roles[a->role],a->lemme,a->forme,a->preposition);
    }
    fputs("]⟩⟩",f);
}

static bool contient(const Clause *c, const char *lemme, unsigned avant)
{
    for (unsigned j=0;j<avant;++j) if (!strcmp(c->args[j].lemme,lemme)) return true;
    return false;
}

/* Pour chaque entité, relier la dernière occurrence à la suivante.
   Un lien lexical ne permet jamais de déduire une autre proposition. */
static void liens(FILE *f, const Clause *cs, unsigned n)
{
    bool premier=true;
    for (unsigned i=1;i<n;++i) {
        const Clause *c=cs+i;
        for (unsigned j=0;j<c->n;++j) {
            const char *lemme=c->args[j].lemme;
            if (!*lemme || contient(c,lemme,j)) continue;
            for (unsigned k=i;k>0;--k) {
                if (!contient(cs+k-1,lemme,cs[k-1].n)) continue;
                fprintf(f,"%s  ⟨%u, %u, \"%s\"⟩",premier?"":",\n",k-1,i,lemme);
                premier=false;
                break;
            }
        }
    }
}

int discours(FILE *sortie, const char *texte, size_t n)
{
    if (!sortie || !texte || n>64000) return 2;
    Clause *cs=calloc(CLAUSES,sizeof *cs);
    if (!cs) return 5;
    Proposition *texte_logique=calloc(CLAUSES,sizeof *texte_logique);
    if (!texte_logique) { free(cs); return 5; }
    Lecture lecture={.clauses=cs,.texte=texte_logique};
    int code=decouper(texte,n,&lecture);
    if (code) { free(texte_logique); free(cs); return code; }
    unsigned nombre=lecture.n;
    bool partiel=lecture.partiel;
    fputs("\nnamespace Discours\n\n"
          "-- Les rôles sont des lectures grammaticales proposées par VESUM.\n"
          "inductive Role where\n"
          "  | sujet | objet | lieu | genitif | instrument | sujetOuObjet | inconnu\n"
          "  deriving DecidableEq, Repr\n\n"
          "structure Argument where\n"
          "  role : Role\n  lemme : String\n  forme : String\n  preposition : String\n"
          "  deriving DecidableEq, Repr\n\n"
          "structure Atome where\n"
          "  verbe : String\n  forme : String\n  arguments : List Argument\n"
          "  deriving DecidableEq, Repr\n\n"
          "inductive Emploi where\n  | libre | condition | consequence\n  deriving DecidableEq, Repr\n\n"
          "structure Clause where\n"
          "  debut : Nat\n  fin : Nat\n  emploi : Emploi\n  demande : Bool\n  negation : Bool\n"
          "  complete : Bool\n  relation : Atome\n  deriving Repr\n\n"
          "-- Chaque extrait conserve les mots inconnus et leur graphie initiale.\n"
          "def extrait (c : Clause) : String :=\n"
          "  String.ofList ((Texte.original.toList.drop c.debut).take (c.fin - c.debut))\n\n"
          "def clauses : List Clause := [\n",sortie);
    for (unsigned i=0;i<nombre;++i) {
        if (i) fputs(",\n",sortie);
        ecrire_clause(sortie,cs+i);
    }
    fprintf(sortie,"\n]\n\ndef partiel := %s\n\n",partiel?"true":"false");
    fputs("-- Les indices commencent à zéro. Un lien indique un lemme partagé.\n"
          "structure Lien where\n  origine : Nat\n  cible : Nat\n  lemme : String\n"
          "  deriving Repr\n\n"
          "def liens : List Lien := [\n",sortie);
    liens(sortie,cs,nombre);
    free(cs);
    fputs("\n]\n\n"
          "-- Un indice strictement croissant à chaque pas exclut tout cycle.\n"
          "theorem grapheOrdonne : liens.all (fun l =>\n"
          "    decide (l.origine < l.cible ∧ l.cible < clauses.length)) = true := by\n"
          "  decide +kernel\n\n",sortie);
    for (unsigned i=0;i<nombre;++i)
        if (texte_logique[i].litteral) fprintf(sortie,"-- Lecture littérale %u\n",i+1);
    code=inferer(sortie,texte_logique,nombre,partiel);
    free(texte_logique);
    fputs("\nend Discours\n",sortie);
    return code ? code : ferror(sortie) ? 5 : 0;
}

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

typedef enum { SUJET, OBJET, LIEU, GENITIF, INSTRUMENT, DATIF, CIRCONSTANCE, INFINITIF, ALTERNATIVE, INCONNU } Role;
typedef struct {
    char forme[64], lemme[64], preposition[16];
    Role role;
    bool sujet, objet, prenom;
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
    if (est(p,"із з зі до від для без біля після") &&
        (analyser(a->forme,'g',a->lemme) || analyser(a->forme,'m',a->lemme)))
        return GENITIF;
    if ((!*p || est(p,"із з зі над під перед між за")) && analyser(a->forme,'i',a->lemme))
        return INSTRUMENT;
    if (est(p,"у в на за під про через") && analyser(a->forme,'z',a->lemme))
        return LIEU;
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
    a->prenom=analyser(a->forme,'n',a->lemme);
    a->sujet=a->prenom || analyser(a->forme,'q',a->lemme);
    char objet[64];
    if (analyser(a->forme,'z',objet)) {
        /* Un prénom au nominatif peut coïncider avec la flexion d'un
           autre prénom. Conserver les deux lectures en cas de concurrence. */
        a->objet=true;
        if (!a->sujet) strcpy(a->lemme,objet);
    }
    if (!a->sujet && !a->objet) {
        if (analyser(a->forme,'d',a->lemme)) a->role=DATIF;
        else if (analyser(a->forme,'b',a->lemme)) a->role=CIRCONSTANCE;
        else if (analyser(a->forme,'g',a->lemme)) a->objet=true;
    }
    if (a->sujet || a->objet) a->role=ALTERNATIVE;
}

/* Essayer chaque sujet compatible avec les cas relevés. Un seul objet
   direct est admis. Une égalité entre deux lectures reste visible. */
static void attribuer(Clause *c)
{
    unsigned solutions=0, sujet=0, destinataire=c->n;
    unsigned places=0;
    for (unsigned i=0;i<c->n;++i)
        if (c->args[i].role==ALTERNATIVE) ++places;
    /* Un troisième argument nominal doit occuper le datif. Sans cette
       contrainte, « Олені » pourrait aussi désigner plusieurs cerfs. */
    if (places==3) {
        for (unsigned i=0;i<c->n;++i) {
            if (c->args[i].role!=ALTERNATIVE || !nom_vesum(c->args[i].forme,'d',NULL))
                continue;
            if (destinataire!=c->n) { c->incertain=true; return; }
            destinataire=i;
        }
        if (destinataire!=c->n) {
            Argument *a=c->args+destinataire;
            if (!analyser(a->forme,'d',a->lemme)) { c->incertain=true; return; }
            a->role=DATIF;
            a->sujet=a->objet=false;
        }
    }
    for (unsigned i=0;i<c->n;++i) {
        if (!c->args[i].sujet) continue;
        unsigned objets=0;
        bool possible=true;
        for (unsigned j=0;j<c->n;++j) {
            Argument *a=c->args+j;
            if (j==i || a->role!=ALTERNATIVE) continue;
            if (!a->objet || ++objets>1) possible=false;
        }
        if (possible) {
            /* Un prénom au nominatif lève la concurrence avec un nom
               commun inanimé. Ne jamais permuter deux candidats égaux. */
            if (solutions && c->args[sujet].prenom!=c->args[i].prenom) {
                if (!c->args[i].prenom) continue;
                solutions=0;
            }
            ++solutions;
            sujet=i;
        }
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

static bool preposition(const char *s)
{
    return est(s,"у в на при по із з зі до від для без біля після над під перед між за про через");
}

/* Parmi les homographes, préférer le verbe qui ne peut pas être un nom.
   Deux candidats de même rang ne donnent aucun verbe certain. */
static bool verbal(const char *s, char lemme[64])
{
    if (analyser(s,'v',lemme)) return true;
    /* VESUM donne les mêmes formes à мати et маяти. Conserver la forme
       commune sans choisir entre les deux sens. */
    if (!est(s,"має мають")) return false;
    strcpy(lemme,s);
    return true;
}

static unsigned choisir_verbe(const Mots *p)
{
    unsigned poids=0, meilleur=p->n;
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        char lemme[64];
        if ((i && preposition(p->mot[i-1])) || !verbal(s,lemme)) continue;
        unsigned rang=!strcmp(s,lemme) && !est(s,"має мають") ? 1 :
                      nom_vesum(s,'q',NULL) || nom_vesum(s,'z',NULL) ? 2 : 3;
        if (rang>poids) { meilleur=i; poids=rang; }
        else if (rang==poids) meilleur=p->n;
    }
    return meilleur;
}

static void interpreter(Clause *c, const Mots *p)
{
    const char *prep="";
    unsigned v=choisir_verbe(p);
    c->incertain=p->incomplet || (c->question && c->emploi!=LIBRE) || v==p->n;
    if (v<p->n) {
        strcpy(c->forme,p->mot[v]);
        verbal(c->forme,c->verbe);
        c->negatif=v && est(p->mot[v-1],"не");
    }
    unsigned infinitifs=0;
    for (unsigned i=0;i<p->n;++i) {
        const char *s=p->mot[i];
        if (i==v || (c->negatif && i+1==v)) continue;
        if (est(s,"якщо то тоді не")) c->incertain=true;
        if (!*prep && preposition(s)) { prep=s; continue; }
        Argument *a=c->args+c->n++;
        strcpy(a->forme,s);
        strcpy(a->preposition,prep);
        prep="";
        relever(a);
        if (c->negatif && a->role==DATIF && analyser(s,'g',a->lemme)) {
            a->role=ALTERNATIVE;
            a->objet=true;
        }
        if (a->role==INCONNU && !*a->preposition && analyser(s,'v',a->lemme) &&
            !strcmp(s,a->lemme) && !infinitifs++) a->role=INFINITIF;
        if (a->role==INCONNU) c->incertain=true;
    }
    if (*prep) c->incertain=true;
    attribuer(c);
    if (!c->incertain) qsort(c->args,c->n,sizeof *c->args,ordre);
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

/* L'attribut peut précéder ou suivre le groupe nominal. Les participes
   impersonnels régissent un accusatif. Les adjectifs ont un sujet. */
static bool qualifier(const Mots *m, Clause *c, Proposition *p)
{
    if (m->n<2 || m->n>4 || m->incomplet) return false;
    unsigned lectures=0;
    for (unsigned inverse=0;inverse<2;++inverse) {
        unsigned i=inverse?0:1, j=inverse?m->n-1:0;
        bool neg=est(m->mot[i],"не");
        if (neg) ++i;
        if (i<m->n && est(m->mot[i],"є")) ++i;
        if (i+1+inverse!=m->n) continue;
        const char *s=m->mot[j], *a=m->mot[i];
        char nom[64], qualite[64];
        bool imp=analyser(a,'t',qualite);
        if (!imp && !analyser(a,'j',qualite)) continue;
        if (!imp && est(s,"хтось щось він вона воно")) strcpy(nom,s);
        else if (!analyser(s,imp?'z':'q',nom) && (imp || !analyser(s,'n',nom))) continue;
        ++lectures;
        strcpy(c->verbe,imp?qualite:"бути");
        strcpy(c->forme,a);
        c->n=1;
        c->args[0].role=imp?OBJET:SUJET;
        strcpy(c->args[0].lemme,nom);
        strcpy(c->args[0].forme,s);
        strcpy(p->sujet,s);
        snprintf(p->predicat,sizeof p->predicat,"%c %s",imp?'T':'A',imp?a:qualite);
        p->negatif=c->negatif=neg;
    }
    if (lectures==1) return true;
    if (lectures) {
        *c=(Clause){.debut=c->debut,.fin=c->fin,.question=c->question,.emploi=c->emploi};
        *p=(Proposition){.phrase=p->phrase,.question=p->question,.emploi=p->emploi};
    }
    return false;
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
static void relation(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    p->question=c->question;
    p->emploi=c->emploi;
    bool simple=qualifier(m,c,p) || nommer(m,c,p);
    if (!simple) interpreter(c,m);
    if (c->incertain) {
        /* Quand les deux arguments sont ambigus, seul un déplacement du
           verbe est toléré. L'ordre des noms reste significatif. */
        const Argument *a=c->args;
        if (!m->incomplet && *c->forme && c->n==2 && m->n==3u+c->negatif &&
            a[0].sujet && a[0].objet && a[1].sujet && a[1].objet) {
            snprintf(p->predicat,sizeof p->predicat,"R %s %s %s",
                     c->forme,a[0].forme,a[1].forme);
            p->litteral=true;
            p->negatif=c->negatif;
            return;
        }
        citer_mots(c,p,m);
        p->incertain=!p->litteral;
        return;
    }
    if (p->variable) return;
    const char *sujet=c->args[0].forme;
    if (c->emploi==CONDITION && est(sujet,"хтось щось")) {
        p->variable=true;
        *variable=true;
    } else if (*variable && est(sujet,"він вона воно той та")) p->variable=true;
    if (p->variable) *p->sujet=0;
    else strcpy(p->sujet,sujet);
    if (simple) return;
    char lemme[64];
    bool present=classe_present(c->forme,false,lemme) || classe_present(c->forme,true,lemme);
    if (est(c->forme,"має мають") && c->n>1 && c->args[1].role==OBJET)
        strcpy(p->predicat,"P мати");
    else snprintf(p->predicat,sizeof p->predicat,"%c %s",present?'V':'F',present?lemme:c->forme);
    p->negatif=c->negatif;
    for (unsigned i=1;i<c->n;++i) {
        const Argument *a=c->args+i;
        size_t k=strlen(p->predicat);
        const char *prep=est(a->preposition,"у в")?"у":a->preposition;
        /* Après négation, un génitif singulier peut remplacer l'accusatif.
           Conserver la forme plurielle pour ne pas en faire un singulier. */
        const char *forme=a->forme;
        char objet[64];
        if (a->role==OBJET && !nom_vesum(forme,'f',NULL) &&
            (analyser(forme,'s',objet) || (p->negatif && analyser(forme,'g',objet))))
            forme=objet;
        int n=snprintf(p->predicat+k,sizeof p->predicat-k," %u %s %s",a->role,prep,forme);
        if (n<0 || (size_t)n>=sizeof p->predicat-k) { p->incertain=true; return; }
    }
}

static void normaliser(Clause *c, Proposition *p, const Mots *m, bool *variable)
{
    if (m->incomplet || m->n<3) { relation(c,p,m,variable); return; }
    bool tous=est(m->mot[0],"усі всі жодні");
    bool chaque=est(m->mot[0],"кожен кожний кожна кожне жоден жодна жодне жодний");
    bool aucun=est(m->mot[0],"жодні жоден жодна жодне жодний");
    bool regle=(tous || chaque) && c->emploi==LIBRE && !c->question;
    p->emploi=c->emploi;
    p->question=c->question;
    if (regle && nommer(m,c,p)) return;
    unsigned pos=est(m->mot[0],"є")?1:0;
    bool demonstratif=est(m->mot[pos],"цей ця ці це");
    char nom[64];
    if ((!regle && !demonstratif) || !analyser(m->mot[pos+1],'q',nom) ||
        (regle && !nom_vesum(m->mot[1],tous?'f':'s',NULL))) {
        relation(c,p,m,variable);
        return;
    }
    Mots reste={.n=m->n-1};
    for (unsigned i=0;i<reste.n;++i) strcpy(reste.mot[i],m->mot[i+(i>=pos)]);
    relation(c,p,&reste,variable);
    /* Le quantificateur porte sur le sujet, jamais sur un objet homonyme. */
    if (p->incertain || p->litteral || strcmp(p->sujet,m->mot[pos+1]) ||
        (regle && c->n>1 && !strcmp(c->args[1].forme,m->mot[2]) &&
         nom_vesum(m->mot[2],'g',NULL)) ||
        (aucun && !p->negatif) || c->args[0].role!=SUJET) {
        *p=(Proposition){.phrase=p->phrase,.question=c->question,.emploi=c->emploi};
        citer_mots(c,p,m);
        c->incertain=true;
    } else if (regle) {
        p->variable=true;
        *p->sujet=0;
        snprintf(p->classe,sizeof p->classe,"C %s",nom);
    } else {
        /* Le démonstratif fait partie de l'identité de son référent. */
        if (strlen(m->mot[pos])+strlen(m->mot[pos+1])+2>sizeof p->sujet) p->incertain=true;
        else { strcpy(p->sujet,m->mot[pos]); strcat(p->sujet," "); strcat(p->sujet,m->mot[pos+1]); }
    }
}

typedef struct {
    Clause *clauses;
    Proposition *texte;
    unsigned n, phrase;
    bool partiel, variable;
} Lecture;

/* Un groupe nominal ou un complément coordonné ne suffit pas pour créer
   deux faits. Exiger un prédicat de chaque côté de la liaison. */
static bool predication(const Mots *m, unsigned a, unsigned b)
{
    for (unsigned i=a;i<b;++i)
        if (nom_vesum(m->mot[i],'v',NULL) || nom_vesum(m->mot[i],'j',NULL) ||
            est(m->mot[i],"— – - має мають немає є")) return true;
    return false;
}

/* Une possession affirmative se distribue sur ses objets coordonnés.
   Une négation ou un verbe collectif imposerait une autre portée. */
static bool possession(Lecture *l, const Mots *m, unsigned a, unsigned debut,
                       unsigned fin, Emploi emploi)
{
    if (m->n<a+5 || (m->n-a)%2==0 || !est(m->mot[a+1],"має мають")) return false;
    for (unsigned i=a+2;i<m->n;++i) {
        if ((i-a)%2 ? !est(m->mot[i],"і й та") : !nom_vesum(m->mot[i],'z',NULL))
            return false;
    }
    for (unsigned i=a+2;i<m->n;i+=2) {
        if (l->n==CLAUSES) { l->partiel=true; return true; }
        Clause *c=l->clauses+l->n;
        Proposition *p=l->texte+l->n++;
        *c=(Clause){.debut=debut,.fin=fin,.emploi=emploi};
        p->phrase=l->phrase;
        Mots extrait={.n=3};
        strcpy(extrait.mot[0],m->mot[a]);
        strcpy(extrait.mot[1],m->mot[a+1]);
        strcpy(extrait.mot[2],m->mot[i]);
        normaliser(c,p,&extrait,&l->variable);
    }
    return true;
}

static void separer(Lecture *l, const Mots *m, unsigned debut, unsigned fin,
                    Emploi emploi, bool question)
{
    unsigned a=0;
    if (m->n && ((question && est(m->mot[0],"чи")) ||
        (emploi==CONDITION && est(m->mot[0],"якщо")) ||
        (emploi==CONSEQUENCE && est(m->mot[0],"то тоді")))) ++a;
    bool tronque=m->incomplet;
    if (!tronque && !question && emploi!=CONSEQUENCE &&
        possession(l,m,a,debut,fin,emploi)) return;
    const char *commun=NULL;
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
        /* Seul un prédicat isolé peut reprendre le sujet précédent.
           Un second nom explicite impose sa propre lecture. */
        if (commun && (extrait.n==1 || (extrait.n==2 && est(extrait.mot[0],"не")))) {
            const char *mot=extrait.mot[extrait.n-1];
            if (nom_vesum(mot,'j',NULL) || nom_vesum(mot,'v',NULL)) {
                memmove(extrait.mot+1,extrait.mot,extrait.n*sizeof *extrait.mot);
                strcpy(extrait.mot[0],commun);
                ++extrait.n;
            }
        }
        normaliser(c,p,&extrait,&l->variable);
        commun=!c->incertain && c->n && c->args[0].role==SUJET && !*p->classe ?
            c->args[0].forme:NULL;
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
        "sujet","objet","lieu","genitif","instrument","datif","circonstance","infinitif","sujetOuObjet","inconnu"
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
          "  | sujet | objet | lieu | genitif | instrument | datif | circonstance | infinitif | sujetOuObjet | inconnu\n"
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

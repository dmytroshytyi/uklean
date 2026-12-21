/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "scene.h"
#include "noms.h"
#include <limits.h>
#include <string.h>

/* Chaque quantité porte une unité lexicale. Un groupe peut lui-même
   contenir des groupes. Son multiplicateur inclut tous ses parents. */
typedef struct {
    unsigned debut, nom, nombre, multiplicateur;
    char unite[64];
    bool parent, retrait;
} Quantite;

static const char chacun[]="кожен кожна кожне кожний кожній кожному кожної кожного";

static bool unite(const char *mot, char lemme[64])
{
    return nom_vesum(mot,'m',lemme) || nom_vesum(mot,'f',lemme) ||
           nom_vesum(mot,'s',lemme) || nom_vesum(mot,'r',lemme) ||
           nom_vesum(mot,'i',lemme) || nom_vesum(mot,'g',lemme);
}

static bool designe(const char *mot, const char *nom)
{
    char lemme[64];
    for (const char *r="lgsfrimq";*r;++r)
        if (nom_vesum(mot,*r,lemme) && !strcmp(lemme,nom)) return true;
    return false;
}

static bool entre(const Scene *s, unsigned a, unsigned b, const char *liste)
{
    for (unsigned i=a;i<b;++i)
        if (parmi(s->m[i],liste)) return true;
    return false;
}

static unsigned relever(const Scene *s, Quantite *q)
{
    unsigned n=0;
    for (unsigned i=0;i<s->q;++i) {
        unsigned v;
        unsigned k=nombre_scene(s,i,&v);
        if (!k) continue;
        if (n==32 || i+k>=s->q || s->coupure[i+k]) return 0;
        Quantite *x=q+n++;
        x->debut=i;
        x->nombre=v;
        i+=k;
        if (parmi(s->m[i],"однакових однакові рівних рівні")) {
            ++i;
            if (i+1<s->q && !strcmp(s->m[i],"за") &&
                parmi(s->m[i+1],"чисельністю розміром кількістю")) i+=2;
        }
        if (i>=s->q || s->coupure[i] || !unite(s->m[i],x->unite)) return 0;
        x->nom=i;
        x->multiplicateur=1;
    }
    return n;
}

static void terme(Bilan *b, const Quantite *x)
{
    unsigned i=b->n++;
    b->termes[i]=x->nombre;
    b->facteur[i]=x->multiplicateur;
    b->retrait[i]=x->retrait;
    strcpy(b->libelles[i],x->unite);
}

/* Le numérateur est donné par l'objet demandé. Le groupe qui suit
   « chaque » doit désigner exactement l'autre unité du partage. */
static int partager(const Scene *s, const Quantite *q, unsigned n, Bilan *b)
{
    if (n!=2 || entre(s,0,s->q,"по") ||
        (!entre(s,0,s->q,"порівну нарівно") &&
         !(entre(s,0,s->q,"однакових однакові рівних рівні") &&
           entre(s,0,s->q,"чисельністю розміром кількістю")))) return 2;
    unsigned i=s->q+1;
    while (i<s->n && !parmi(s->m[i],chacun)) ++i;
    if (i+1>=s->n || !strcmp(q[0].unite,q[1].unite)) return 2;
    unsigned x=!meme_classe(q[0].unite,b->objet);
    const Quantite *g=q+(1-x);
    if (!meme_classe(q[x].unite,b->objet) || !designe(s->m[i+1],g->unite)) return 2;
    if (!g->nombre || q[x].nombre%g->nombre) return 3;
    b->parts=g->nombre;
    strcpy(b->support,g->unite);
    terme(b,q+x);
    return 0;
}

static bool retirer(const Scene *s, unsigned a, unsigned fin)
{
    for (unsigned i=a;i<fin;++i) {
        char verbe[64];
        if (nom_vesum(s->m[i],'v',verbe) &&
            parmi(verbe,"взяти забрати зняти зрізати прибрати віддати продати витратити "
                         "з'їсти винести злетіти полетіти відлетіти піти вийти")) return true;
    }
    return false;
}

/* Une portée explicite nomme un groupe antérieur. À défaut, « по »
   associe deux mesures voisines. Un complément coordonné conserve
   la portée tant qu'aucune nouvelle proposition ne commence. */
static int composer(const Scene *s, Quantite *q, unsigned n, const char *second, Bilan *b)
{
    bool lie=false, retrait=false;
    unsigned pos=q[0].debut;
    bool initial=pos>=2 && parmi(s->m[pos-2],chacun) && parmi(s->m[pos-1],"із зі з");
    unsigned parent=n;
    for (unsigned i=1;i<n;++i) {
        Quantite *x=q+i;
        unsigned debut=q[i-1].nom+1;
        unsigned fin=x->nom+1;
        while (fin<s->q && !s->coupure[fin] && (i+1==n || fin<q[i+1].debut)) ++fin;
        bool par=!strcmp(s->m[x->debut-1],"по");
        unsigned lien=debut;
        while (lien<x->debut && !s->coupure[lien] && nom_vesum(s->m[lien],'b',NULL)) ++lien;
        bool suite=lien+1==x->debut && parmi(s->m[lien],"і й та") &&
                   !s->coupure[lien] && !s->coupure[x->debut];
        if (!suite || !strcmp(mot_scene(s,x->nom+1),"по")) parent=n;
        if (i==1 && initial) parent=0;
        for (unsigned j=debut;j<x->debut;++j) {
            if (!parmi(s->m[j],chacun)) continue;
            parent=n;
            for (unsigned k=0;k<i;++k)
                if (designe(s->m[j+1],q[k].unite)) {
                    if (parent!=n) return 2;
                    parent=k;
                }
            if (parent==n) return 2;
        }
        if (parent==n && par) parent=i-1;
        x->retrait=retirer(s,debut,fin);
        retrait|=x->retrait;
        if (parent<n) {
            Quantite *g=q+parent;
            if (g->retrait || !strcmp(x->unite,g->unite)) return 2;
            if (!g->nombre || g->multiplicateur>UINT_MAX/g->nombre) return 3;
            x->multiplicateur=g->nombre*g->multiplicateur;
            g->parent=lie=true;
        } else if (i>1 && !x->retrait && !strcmp(x->unite,"раз") &&
                   entre(s,debut,x->debut,"ще додатково")) {
            /* « fois » reprend une action seulement si la racine est partagée. */
            bool reprise=false;
            for (unsigned j=debut;j<x->debut;++j)
                if (nom_vesum(s->m[j],'v',NULL) && !strncmp(s->m[j],q[i-1].unite,8)) reprise=true;
            if (!reprise) return 2;
            strcpy(x->unite,q[i-1].unite);
        }
        else if (!x->retrait && strcmp(mot_scene(s,x->nom+1),"по") &&
                 !entre(s,debut,x->debut,"ще додатково")) return 2;
    }
    if (!lie || !q[0].parent || (retrait && !entre(s,s->q,s->n,
        "залишилося залишилось залишиться лишилося лишилось тепер зараз"))) return 2;
    bool premier=false, autre=false, direct=false;
    for (unsigned i=0;i<n;++i)
        if (!q[i].parent && !strcmp(q[i].unite,b->objet)) direct=true;
    for (unsigned i=0;i<n;++i) {
        const Quantite *x=q+i;
        if (x->parent) continue;
        if (meme_classe(x->unite,b->objet)) premier=true;
        else if (*second && meme_classe(x->unite,second)) autre=true;
        else if (direct && !*second && !x->retrait) continue;
        else return 2;
        terme(b,x);
    }
    if (!premier || (*second && !autre)) return 2;
    strcpy(b->support,q[0].unite);
    return 0;
}

/* Un lieu de la question doit être cité dans le texte ou désigner un groupe.
   Une sélection ordinale ne vaut pas une demande de total. */
static bool portee(const Scene *s, unsigned i)
{
    while (i<s->n && parmi(s->m[i],"усіх всіх цих")) ++i;
    if (i>=s->n) return false;
    const char *m=s->m[i];
    for (unsigned j=0;j<s->q;++j)
        if (!strcmp(m,s->m[j])) return true;
    char lieu[64];
    if (!nom_vesum(m,'r',lieu) && !nom_vesum(m,'l',lieu)) return false;
    for (unsigned j=0;j<s->q;++j)
        if (designe(s->m[j],lieu)) return true;
    return false;
}

/* Un nombre de places ne détermine pas combien ont été vendues.
   Si la question demande une action, vérifier qu'elle a été décrite. */
static bool action_connue(const Scene *s, const char *m)
{
    char v[64];
    if (!nom_vesum(m,'v',v) && !nom_vesum(m,'t',v)) return true;
    if (parmi(v,"бути мати стояти лежати висіти містити залишитися лишитися")) return true;
    for (unsigned j=0;j<s->q;++j) {
        char action[64];
        if ((nom_vesum(s->m[j],'v',action) || nom_vesum(s->m[j],'t',action)) &&
            !strcmp(action,v)) return true;
        if (nom_vesum(s->m[j],'h',action) && strlen(action)>=8 &&
            !strncmp(v,action,strlen(action))) return true;
    }
    return false;
}

int distribution(const Scene *s, Bilan *b)
{
    if (s->q>=s->n || strcmp(s->m[s->q],"скільки") ||
        (!entre(s,0,s->n,chacun) && !entre(s,0,s->q,"по"))) return 2;
    if (entre(s,0,s->n,"л мл півлітра не або чи приблизно близько кілька різних менше "
                       "більше відсотків частина частину половина половину рази бракує "
                       "чверть третина третину щодня щороку щотижня щомісяця")) return 2;
    if (entre(s,s->q,s->n,"перший друга другий третій одна один кожних спочатку "
                         "вранці ввечері вчора завтра ще раніше до")) return 2;
    for (unsigned i=0;i<s->n;++i)
        if (strstr(s->m[i],"літр") || strchr(s->m[i],'.') ||
            (!strcmp(s->m[i],"на") && parmi(mot_scene(s,i+1),"день місяць рік тиждень годину"))) return 2;
    unsigned i=s->q+1;
    while (i<s->n && parmi(s->m[i],"всього усього загалом разом")) ++i;
    Bilan v={.nature=GROUPES_CITES,.diviseur=1};
    if (i>=s->n || !unite(s->m[i],v.objet) ||
        parmi(v.objet,"гривня долар євро цент копійка кілограм грам метр година хвилина")) return 2;
    char second[64]={0};
    if (parmi(mot_scene(s,i+1),"і й та") && !unite(mot_scene(s,i+2),second)) return 2;
    bool partage=entre(s,s->q,s->n,chacun);
    if (partage && *second) return 2;
    for (unsigned j=i+1;j<s->n;++j) {
        unsigned valeur;
        if (nombre_scene(s,j,&valeur) || !action_connue(s,s->m[j])) return 2;
        if (!partage && parmi(s->m[j],"у в на") && !portee(s,j+1)) return 2;
    }
    Quantite q[32]={0};
    unsigned n=relever(s,q);
    if (n<2) return 2;
    int code=partage?partager(s,q,n,&v):composer(s,q,n,second,&v);
    if (!code && entre(s,s->q,s->n,"залишилося залишилось залишиться лишилося лишилось") &&
        !v.retrait[v.n-1]) return 2;
    if (!code) *b=v;
    return code;
}

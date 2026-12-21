/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include <string.h>

/* Deux groupes sont annoncés dans le même ordre que les coefficients.
   Les deux bits indiquent les groupes cités dans un intervalle. */
typedef struct { unsigned debut, milieu, fin; } Paire;
enum { GAUCHE=1, DROITE=2, DEUX=3 };

static bool groupes(const Composition *c, unsigned fin, Paire *p)
{
    unsigned sep=0;
    for (unsigned j=0;j<fin;++j) {
        const char *s=mot_recit(c,j);
        if (!strcmp(s,".")) sep=0;
        if (ir_est(s,"і та до")) {
            if (sep) return false;
            sep=j;
        }
        if (sep && j>sep && ir_est(s,", становить знаходяться розділили поділили у в")) {
            fin=j;
            break;
        }
    }
    if (!sep || sep+1>=fin) return false;
    unsigned debut=sep;
    while (debut>0 && !ir_est(mot_recit(c,debut-1),". , співвідношення відношення")) --debut;
    *p=(Paire){debut,sep,fin};
    return debut<sep;
}

static unsigned mentions(const Composition *c, Paire p, unsigned debut, unsigned fin)
{
    unsigned masque=0;
    for (unsigned i=debut;i<fin;++i) {
        const char *s=mot_recit(c,i);
        if (strlen(s)<4 || ir_est(s,"які якщо вони мають")) continue;
        bool a=contient(c,p.debut,p.milieu,s), b=contient(c,p.milieu+1,p.fin,s);
        if (a!=b) masque|=a?GAUCHE:DROITE;
    }
    return masque;
}

/* Vérifier simultanément le rapport et la donnée initiale. Il faut
   connaître une partie ou la somme. La valeur demandée peut être un
   écart, une part ou son solde après un événement explicite. */
bool rapport_parts(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    const TermeRecit *x=c->termes;
    if (!objet_annonce(c)) return false;
    if (c->n<3 || c->n>4 || contient(c,0,t->n,"/ % щодня кожен кожна половина половину")) return false;
    unsigned separateurs=0;
    for (unsigned j=0;j<t->n;++j)
        if (!strcmp(mot_recit(c,j),":")) ++separateurs;
    if (separateurs!=1) return false;
    unsigned k=c->n;
    for (unsigned i=0;i<c->n;++i) {
        Rat q=g->noeuds[x[i].valeur].q.valeur;
        if (x[i].facteur || q.d!=1 || q.n<=0) return false;
        if (!strcmp(mot_recit(c,x[i].fin),":")) {
            if (i>1 || k!=c->n || x[i+1].debut!=x[i].fin+1) return false;
            k=i;
        }
    }
    if (k==c->n || x[2].fin>c->question) return false;
    Paire p;
    if (!groupes(c,x[k].debut,&p)) return false;
    unsigned fin=c->n==4 && x[3].debut<c->question?x[3].debut:c->question;
    unsigned connu=mentions(c,p,x[k+1].fin,fin);
    bool somme=contient(c,0,fin,"загалом всього усього загальна загальний загальну разом розділили поділили");
    if (k && !contient(c,0,x[0].debut,"розділили поділили")) return false;
    if (connu && connu!=DEUX && contient(c,x[k+1].fin,fin,"разом загалом усього всього")) return false;
    if (k || connu==DEUX || !connu) {
        if (!somme) return false;
        connu=DEUX;
    }
    g->ancre=(AncreIR){t->mots[x[k].debut].ancre.debut,t->mots[x[k+1].fin-1].ancre.fin};
    RefIR a=x[k].valeur,b=x[k+1].valeur,v=x[k?0:2].valeur;
    RefIR base=connu==DEUX?ir_calcul(g,a,'+',b):connu==GAUCHE?a:b;
    RefIR unite=ir_calcul(g,v,'/',base);
    RefIR gauche=ir_calcul(g,unite,'*',a), droite=ir_calcul(g,unite,'*',b);
    if (g->erreur || g->noeuds[gauche].q.valeur.d!=1 || g->noeuds[droite].q.valeur.d!=1) return false;
    RefIR controle=connu==DEUX?ir_calcul(g,gauche,'+',droite):connu==GAUCHE?gauche:droite;
    RefIR produit=ir_calcul(g,gauche,'*',b);
    RefIR autre=ir_calcul(g,droite,'*',a);
    if (!ir_controle(g,controle,'=',v) || !ir_controle(g,produit,'=',autre)) return false;

    unsigned cible=mentions(c,p,c->question,t->n);
    g->ancre=(AncreIR){t->mots[c->question].ancre.debut,t->mots[t->n-1].ancre.fin};
    RefIR zero=ir_constante(g,rat(0,1));
    if (cible==DEUX) {
        if (c->n!=3) return false;
        unsigned j=c->question;
        while (j<t->n && !ir_est(mot_recit(c,j),"більше менше")) ++j;
        if (j==t->n || !contient(c,j,t->n,"ніж")) return false;
        unsigned premier=mentions(c,p,c->question,j);
        if ((premier!=GAUCHE && premier!=DROITE) ||
            mentions(c,p,j+1,t->n)!=(DEUX^premier)) return false;
        bool ordre=(premier==GAUCHE)==!strcmp(mot_recit(c,j),"більше");
        t->cible=ordre?ir_calcul(g,gauche,'-',droite):ir_calcul(g,droite,'-',gauche);
    } else {
        char op=0;
        if (c->n==4) {
            unsigned j=x[3].debut;
            if (j>c->question && !strcmp(mot_recit(c,j-1),"через") &&
                ir_est(mot_recit(c,x[3].fin),"роки років рік") &&
                contient(c,c->question,j,"вік")) op='+';
            else if (j<c->question && contient(c,x[2].fin,c->question,
                     "виходять вийшли витратив витратила віддав віддала") &&
                     contient(c,c->question,t->n,"залишилося залишилось залишилися")) {
                unsigned proprietaire=mentions(c,p,x[2].fin,c->question);
                if (!proprietaire || proprietaire==DEUX || (cible && cible!=proprietaire)) return false;
                if (!cible && !contient(c,c->question,t->n,"нього неї")) return false;
                cible=proprietaire;
                op='-';
            } else return false;
        }
        if (!cible || cible==connu ||
            contient(c,c->question,t->n,"більше менше різниця подвоїти вдвічі вага вартість")) return false;
        t->cible=cible==GAUCHE?gauche:droite;
        if (op) t->cible=ir_calcul(g,t->cible,op,x[3].valeur);
    }
    return ir_controle(g,zero,'L',t->cible);
}

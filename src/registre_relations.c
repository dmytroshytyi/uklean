/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include <string.h>

/* Une ligne est une quantité absolue ou une transformation d'une ligne
   antérieure. Le total indiqué peut également fermer une partition. */
typedef struct {
    unsigned debut, fin, lien;
    RefIR valeur;
    char op;
} LienRecit;

static const char total[]="всього усього загалом разом загальна загальну загальний загальною";
static const char plus[]="більше більша більший довше довша товща важча старша старший";
static const char moins[]="менше менша менший коротше коротша тонша легша молодша молодший";

static unsigned borne(const Composition *c, unsigned i)
{
    return i+1<c->n ? c->termes[i+1].debut : c->question;
}

static bool decrire(const Composition *c, unsigned i, LienRecit *r)
{
    TermeRecit t=c->termes[i];
    unsigned fin=borne(c,i);
    r->debut=i?c->termes[i-1].fin:0;
    for (unsigned j=r->debut; j<t.debut; ++j)
        if (ir_est(mot_recit(c,j),". , і та а але")) r->debut=j+1;
    r->valeur=t.valeur;
    r->fin=fin;
    for (unsigned j=t.fin; j<fin; ++j) {
        const char *s=mot_recit(c,j);
        if (ir_est(s,"ніж за") && r->op) {
            r->lien=j+1;
            r->fin=j;
            break;
        }
        if (ir_est(s,". та і а але")) { r->fin=j; break; }
        if (ir_est(s,plus) || ir_est(s,moins)) {
            if (t.lot || r->op || j>t.fin+3) return false;
            bool ajout=ir_est(s,plus);
            if (t.facteur) r->op=ajout?'*':'/';
            else if (!strcmp(mot_recit(c,(int)t.debut-1),"на")) r->op=ajout?'+':'-';
            else return false;
        }
    }
    return r->op || !t.facteur;
}

static int ordinal(const char *s)
{
    if (ir_est(s,"перший першого першої першу першому перша")) return 1;
    if (ir_est(s,"другий другого другої другу другому друга")) return 2;
    if (ir_est(s,"третій третього третьої третю третьому третя")) return 3;
    if (ir_est(s,"четвертий четвертого четвертої четверту четвертому четверта")) return 4;
    return 0;
}

static bool etiquette(const char *s)
{
    return strlen(s)>=6 && !ir_est(s,plus) && !ir_est(s,moins) &&
           !ir_est(s,"ніж коли якщо або тоді для разів рази має мав маєте було були"
                     " кількість більше менше цього усіх всіх який якої які вона він вони його її");
}

/* Parmi les lignes précédentes, ne retenir que les mots qui distinguent
   une ligne. Une référence à deux objets différents reste indécidable. */
static int chercher(const Composition *c, const LienRecit *r, unsigned i,
                    unsigned a, unsigned b, bool reference)
{
    unsigned candidats=0;
    for (unsigned j=a;j<b;++j) {
        const char *s=mot_recit(c,j);
        if (ir_est(s,". , та і а")) break;
        int rang=ordinal(s);
        if (reference && rang) return rang<=(int)i ? rang-1 : -2;
        if (!etiquette(s)) continue;
        /* Un nom générique peut précéder le qualificatif distinctif.
           La répétition du nom avec une autre flexion ne crée pas de lien. */
        if (reference && j+1<b && etiquette(mot_recit(c,j+1)) &&
            !c->t.mots[j].majuscule && !ir_est(mot_recit(c,j+1),"і а та")) continue;
        unsigned masque=0;
        for (unsigned k=0;k<i;++k)
            if (contient(c,r[k].debut,r[k].fin,s)) masque|=1u<<k;
        if (!masque || (masque & (masque-1))) continue;
        candidats|=masque;
    }
    if (candidats && (candidats & (candidats-1))) return -2;
    for (unsigned k=0;k<i;++k) if (candidats==(1u<<k)) return (int)k;
    return -1;
}

static int antecedent(const Composition *c, const LienRecit *r, unsigned i)
{
    if (!i) return -1;
    unsigned a=r[i].lien;
    int objet=chercher(c,r,i,c->termes[i].fin,r[i].fin,false);
    if (a) {
        int lien=chercher(c,r,i,a,borne(c,i),true);
        /* Un propriétaire commun peut avoir plusieurs sortes de biens. */
        if (c->t.mots[a].majuscule && lien<0) return -1;
        if (objet>=0 && r[objet].op==0 && !ir_est(mot_recit(c,a),"перший другий третій") &&
            (ir_est(mot_recit(c,a),"на у в") || c->t.mots[a].majuscule)) {
            if (lien>=0 && (objet<lien || contient(c,r[lien].fin,r[objet].fin,"."))) return -1;
            return objet;
        }
        if (lien!=-1) return lien;
    }
    if (objet!=-1) return objet;
    return i==1 ? 0 : -1;
}

/* Dans « більше, ніж X, який має N », la valeur de X est donnée
   après la comparaison. Les intervalles disjoints restent acycliques. */
static bool relative(const Composition *c, const LienRecit *r, unsigned i, unsigned n)
{
    unsigned a=r[i].lien, b=borne(c,i);
    return i+1<n && a && a+3<b && !r[i+1].op && c->t.mots[a].majuscule &&
           !strcmp(mot_recit(c,a+1),",") && ir_est(mot_recit(c,a+2),"який яка які") &&
           !contient(c,a+3,b,". ніж і а та");
}

static bool compatible(const Composition *c)
{
    Grandeur unite={0};
    for (unsigned i=0;i<c->n;++i) {
        Grandeur q=ir_unite(mot_recit(c,c->termes[i].fin));
        if (!q.valeur.d) continue;
        if (unite.valeur.d && (!ir_meme_dim(q.dim,unite.dim) ||
            !rat_egal(q.valeur,unite.valeur))) return false;
        unite=q;
    }
    for (unsigned j=c->question+1;j<c->t.n;++j) {
        Grandeur q=ir_unite(mot_recit(c,j));
        if (unite.valeur.d && q.valeur.d && strlen(mot_recit(c,j))>2 &&
            (!ir_meme_dim(q.dim,unite.dim) || !rat_egal(q.valeur,unite.valeur))) return false;
    }
    return true;
}

/* Deux déclarations sur le même propriétaire peuvent former une équation
   ou une contradiction. Elles relèvent du lecteur de systèmes linéaires. */
static bool proprietaires_distincts(const Composition *c, const LienRecit *r, unsigned n)
{
    for (unsigned i=0;i<n;++i) {
        for (unsigned j=r[i].debut;j<c->termes[i].debut;++j) {
            if (!c->t.mots[j].majuscule || !ir_est(mot_recit(c,(int)j-1),"у в")) continue;
            for (unsigned k=0;k<i;++k)
                if (contient(c,r[k].debut,c->termes[k].debut,mot_recit(c,j))) return false;
        }
    }
    return true;
}

bool relations_composees(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    if (contient(c,0,t->n,"% / щодня щотижня кожного кожної кожну по кожна кожне кожен"
                 " половина половину чверть третину третина відсотків відсотки"
                 " залишилося залишилось залишилися залишився витратив продав продала віддав віддала"
                 " різниця різницю решту решта середньому подвоїв подвоїла подвоює відсоток половиною щоденно") || !compatible(c)) return false;
    if (contient(c,c->question,t->n,"наскільки порівняно менше більше різних через вага вагу маса масу ціна ціною вартість") ||
        contient(c,c->termes[0].fin,c->question,"загальна загальний загальну") ||
        contient(c,c->termes[0].fin,c->question,"стільки однаково разом")) return false;
    bool somme=contient(c,c->question,t->n,total) ||
               contient(c,c->question,t->n,"всі усі обидва обидві");
    unsigned n=c->n;
    RefIR tout=0;
    if (!somme) {
        if (n<3) return false;
        if (!c->termes[n-1].facteur &&
            contient(c,c->termes[n-2].fin,c->termes[n-1].debut,total)) {
            tout=c->termes[--n].valeur;
        } else if (c->termes[0].lot && contient(c,0,c->termes[0].debut,"сховав сховала заховали") &&
                   contient(c,c->question,t->n,"заховано залишилося")) {
            tout=c->termes[0].valeur;
            --n;
            memmove(c->termes,c->termes+1,n*sizeof *c->termes);
            c->n=n;
        } else if (!c->termes[0].facteur && !c->termes[1].facteur &&
                   contient(c,0,c->termes[0].debut,"міститься містяться містить всього усього") &&
                   contient(c,c->termes[0].fin,c->termes[1].debut,"з із них якщо")) {
            tout=c->termes[0].valeur;
            --n;
            memmove(c->termes,c->termes+1,n*sizeof *c->termes);
            c->n=n;
        } else return false;
    }
    LienRecit r[TERMES_MAX]={0};
    for (unsigned i=0;i<n;++i)
        if (!decrire(c,i,&r[i]) || (r[i].lien && r[i].lien>=borne(c,i))) return false;
    if (tout && contient(c,c->termes[0].fin,c->question,"продали втратили загубили")) return false;
    if (!proprietaires_distincts(c,r,n)) return false;
    bool comparaison=false;
    RefIR zero=ir_constante(g,rat(0,1)), cumul=zero;
    for (unsigned i=0;i<n;++i) {
        TermeRecit x=c->termes[i];
        /* Une question portant sur une seule personne ne demande pas le
           total du groupe. Le nom doit être commun à toutes les lignes. */
        for (unsigned j=c->question+1;j<t->n;++j)
            if (t->mots[j].majuscule && contient(c,c->termes[0].fin,c->question,mot_recit(c,j))
                && !contient(c,r[i].debut,r[i].fin,mot_recit(c,j))) return false;
        g->ancre=(AncreIR){t->mots[x.debut].ancre.debut,t->mots[r[i].fin-1].ancre.fin};
        if (r[i].op) {
            if (x.facteur && g->noeuds[x.valeur].q.valeur.n<=g->noeuds[x.valeur].q.valeur.d) return false;
            int k=relative(c,r,i,n)?(int)i+1:antecedent(c,r,i);
            if (k<0) return false;
            comparaison=true;
            r[i].valeur=ir_calcul(g,r[k].valeur,r[i].op,x.valeur);
            if (!ir_controle(g,zero,'L',r[i].valeur)) return false;
        }
        if (g->noeuds[r[i].valeur].q.valeur.d!=1) return false;
        cumul=ir_calcul(g,cumul,'+',r[i].valeur);
    }
    if (!comparaison) return false;
    g->ancre=(AncreIR){t->mots[c->question].ancre.debut,t->mots[t->n-1].ancre.fin};
    if (somme) t->cible=cumul;
    else {
        t->cible=ir_calcul(g,tout,'-',cumul);
        if (!ir_controle(g,zero,'L',t->cible) ||
            !ir_controle(g,ir_calcul(g,cumul,'+',t->cible),'=',tout)) return false;
    }
    return !g->erreur;
}

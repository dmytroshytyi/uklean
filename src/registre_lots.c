/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include <string.h>

/* Les unités de compte restent distinctes des devises. Un billet sans
   valeur faciale et une simple mention de monnaie ne fixent aucun prix. */
static unsigned taille(const char *s, bool monnaie)
{
    if (!monnaie) {
        if (ir_est(s,"дюжину дюжини дюжин дюжина")) return 12;
        if (ir_est(s,"півдюжини півдюжину")) return 6;
        return 0;
    }
    if (ir_est(s,"чверть чверті чвертей четвертак четвертаки четвертаків")) return 25;
    if (ir_est(s,"дайм дайми даймів десятицентових десятицентові")) return 10;
    if (ir_est(s,"нікель нікелі нікелів п'ятак п'ятаки п'ятаків п'ятицентових п'ятицентові")) return 5;
    if (ir_est(s,"цент центи центів")) return 1;
    if (ir_est(s,"долар долари доларів")) return 100;
    return 0;
}

static RefIR entier(RecitIR *t, unsigned i, unsigned n)
{
    t->graphe.ancre=t->mots[i].ancre;
    return ir_constante(&t->graphe,rat(n,1));
}

/* Conserver la décomposition du nombre mixte et de la conversion
   pour que les deux opérations apparaissent séparément dans Lean. */
static RefIR quantite(RecitIR *t, bool monnaie, unsigned *multiple)
{
    unsigned i=t->i;
    const char *s=ir_mot(t);
    RefIR x;
    if (ir_est(s,monnaie?"чверть четвертак дайм нікель п'ятак":"дюжина дюжину півдюжини півдюжину"))
        x=entier(t,i,1);
    else x=ir_lire_nombre(t);
    if (!x) return 0;
    RegistreIR *g=&t->graphe;
    if (t->i+2<t->fin && !strcmp(t->mots[t->i+1].texte,"/")) {
        RefIR fraction=ir_lire_nombre(t);
        if (!fraction || !ir_controle(g,fraction,'<',entier(t,i,1))) return 0;
        x=ir_calcul(g,x,'+',fraction);
    }
    *multiple=taille(ir_mot(t),monnaie);
    if (*multiple) {
        RefIR unite=entier(t,t->i,*multiple);
        g->ancre.debut=t->mots[i].ancre.debut;
        x=ir_calcul(g,x,'*',unite);
        ++t->i;
    }
    if (!x || (*multiple && g->noeuds[x].q.valeur.d!=1)) return 0;
    return x;
}

static bool rendre_monnaie(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    RefIR solde=0, zero=entier(t,0,0), prix=0;
    unsigned pieces=0;
    if (contient(c,0,t->n,"євро гривень гривні гривня ₴ € купюр банкнот")) return false;
    bool depense=false;
    for (unsigned i=0;i<c->n;++i) {
        TermeRecit x=c->termes[i];
        if (!x.lot || x.facteur) return false;
        if (i && depense && contient(c,c->termes[i-1].fin,x.debut,
                                   "отримав отримала знайшов знайшла")) return false;
        if (i && contient(c,c->termes[i-1].fin,x.debut,"купує купила купив витратила витратив заплатила заплатив"))
            depense=true;
        if (!depense) ++pieces;
        g->ancre=t->mots[x.debut].ancre;
        solde=ir_calcul(g,solde?solde:zero,depense?'-':'+',x.valeur);
        if (!ir_controle(g,zero,'L',solde)) return false;
    }
    if (!pieces || contient(c,c->termes[c->n-1].fin,c->question,
                          "подарувала віддала витратила витратив втратив загубив загубила")) return false;
    for (unsigned i=1;i<c->termes[0].debut;++i) {
        if (strcmp(mot_recit(c,i-1),"по")) continue;
        const char *s=mot_recit(c,i);
        unsigned cout=ir_est(s,"п'ятаку нікелю")?5:ir_est(s,"дайму")?10:
                      ir_est(s,"четвертаку")?25:ir_est(s,"центу")?1:0;
        if (!cout || prix) return false;
        prix=entier(t,i,cout);
    }
    bool reste=contient(c,c->question,t->n,"залишиться залишилося залишилось");
    if (depense!=reste) return false;
    if (prix) {
        if (depense || !objet_annonce(c) || !contient(c,c->question,t->n,"купити придбати")) return false;
        /* Les bornes prouvent que le quotient est maximal. */
        Rat q=rat_div(g->noeuds[solde].q.valeur,g->noeuds[prix].q.valeur);
        if (!q.d) return false;
        RefIR n=ir_constante(g,rat(q.n/q.d,1));
        RefIR suivant=ir_calcul(g,n,'+',entier(t,c->question,1));
        RefIR cout=ir_calcul(g,n,'*',prix), trop=ir_calcul(g,suivant,'*',prix);
        if (!ir_controle(g,cout,'L',solde) || !ir_controle(g,solde,'<',trop)) return false;
        t->cible=n;
        return true;
    }
    bool dollars=contient(c,c->question,t->n,"доларів доларах долари");
    bool cents=contient(c,c->question,t->n,"центів центах центи");
    /* Une lettre en trop peut transformer « en cents » en « dans les
       centres ». La réparation exige des pièces de valeur explicite, un
       titulaire déjà nommé et une question sans complément de lieu. */
    unsigned q=c->question;
    if (contient(c,q,t->n,"центрах")) {
        if (dollars || cents || depense || q+7!=t->n ||
            strcmp(mot_recit(c,q+1),"грошей") || !ir_est(mot_recit(c,q+2),"у в") ||
            strcmp(mot_recit(c,q+3),"центрах") || strcmp(mot_recit(c,q+4),"має") ||
            !t->mots[q+5].majuscule || !contient(c,0,q,mot_recit(c,q+5)) ||
            contient(c,0,q,"центрах центр центри центрі центру") ||
            !contient(c,0,q,"монети монет") ||
            !contient(c,0,q,"п'ятицентові п'ятицентових десятицентові десятицентових")) return false;
        cents=true;
        c->precision=CENTS_RECTIFIES;
    }
    if (dollars==cents || contient(c,c->question,t->n,"монет купити придбати більше менше")) return false;
    t->cible=dollars?ir_calcul(g,solde,'/',entier(t,c->question,100)):solde;
    return !g->erreur;
}

static unsigned objet_lot(RecitIR *t, unsigned i)
{
    t->i=i;
    t->fin=t->n;
    unsigned objet=ir_objet(t);
    if (objet) return objet;
    if (i>=t->n || strlen(t->mots[i].texte)<6 || ir_unite(t->mots[i].texte).valeur.d) return 0;
    return ir_nom(t,t->mots[i].texte);
}

/* Pour une recette, la quantité demandée est proportionnelle à la
   production totale. Le rendement doit concerner le produit annoncé. */
static bool recette(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    const TermeRecit *x=c->termes;
    if (c->n<3 || x[1].lot || !contient(c,0,x[0].debut,"приготувати приготування") ||
        !contient(c,x[0].fin,x[1].debut,"потрібно необхідно") ||
        contient(c,x[1].fin,c->question,"більше менше решта залишилося по")) return false;
    unsigned produit=objet_lot(t,x[0].fin);
    unsigned unite=objet_lot(t,x[1].fin);
    if (!produit || !unite || unite==produit || unite!=objet_lot(t,c->question+1)) return false;
    RefIR quantite_totale=0;
    for (unsigned i=2;i<c->n;++i) {
        if (!x[i].lot && objet_lot(t,x[i].fin)!=produit) return false;
        RefIR nombre=x[i].valeur;
        if (x[i].lot && ir_est(mot_recit(c,x[i].fin),"на")) {
            if (i+1!=c->n || strcmp(mot_recit(c,x[i].fin+1),"день") ||
                strcmp(mot_recit(c,x[i].fin+2),"протягом") ||
                strcmp(mot_recit(c,x[i].fin+3),"тижня")) return false;
            nombre=ir_calcul(g,nombre,'*',entier(t,x[i].fin+3,7));
        } else if (x[i].lot && objet_lot(t,x[i].fin)!=produit) return false;
        quantite_totale=quantite_totale?ir_calcul(g,quantite_totale,'+',nombre):nombre;
    }
    RefIR besoin=ir_calcul(g,quantite_totale,'*',x[1].valeur);
    t->cible=ir_calcul(g,besoin,'/',x[0].valeur);
    RefIR controle=ir_calcul(g,t->cible,'*',x[0].valeur);
    return ir_controle(g,controle,'=',besoin);
}

static bool douzaines(Composition *c)
{
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    const TermeRecit *x=c->termes;
    unsigned n=c->n;
    if (!x[0].lot || contient(c,c->question,t->n,"дюжин дюжини дюжину")) return false;
    if (contient(c,0,c->question,"більше менше")) return relations_composees(c);
    for (unsigned i=0;i<n;++i) if (x[i].facteur) return false;
    if (contient(c,0,x[0].debut,"приготувати приготування")) return recette(c);
    for (unsigned i=0;i<n;++i) if (g->noeuds[x[i].valeur].q.valeur.d!=1) return false;
    RefIR zero=entier(t,0,0);
    if (n==2 && !x[1].lot && contient(c,x[1].fin,c->question,"однакову порівну однаково") &&
        contient(c,c->question,t->n,"кожна кожен кожному кожній")) {
        unsigned article=objet_lot(t,x[0].fin);
        if (!article || article!=objet_lot(t,c->question+1)) return false;
        t->cible=ir_calcul(g,x[0].valeur,'/',x[1].valeur);
        if (!t->cible || g->noeuds[t->cible].q.valeur.d!=1) return false;
        RefIR somme=ir_calcul(g,t->cible,'*',x[1].valeur);
        return ir_controle(g,somme,'=',x[0].valeur);
    }
    if (n==3 && !x[1].lot && !x[2].lot &&
        contient(c,0,x[0].debut,"отримає отримала отримав") &&
        contient(c,x[0].fin,x[1].debut,"буде стало") &&
        contient(c,x[1].fin,x[2].debut,"втратить віддасть загубить") &&
        contient(c,c->question,t->n,"залишиться залишилося")) {
        unsigned article=objet_lot(t,x[0].fin);
        if (!article || article!=objet_lot(t,x[1].fin) ||
            !contient(c,x[2].fin,c->question,mot_recit(c,x[0].fin)) ||
            article!=objet_lot(t,c->question+1)) return false;
        RefIR avant=ir_calcul(g,x[1].valeur,'-',x[0].valeur);
        t->cible=ir_calcul(g,avant,'-',x[2].valeur);
        return ir_controle(g,zero,'L',avant) && ir_controle(g,zero,'L',t->cible);
    }
    if (!contient(c,c->question,t->n,"залишилося залишилось залишилися тепер зараз")) return false;
    bool perte=false;
    unsigned articles[TERMES_MAX], nb=0;
    for (unsigned i=0;i<n;++i) {
        unsigned debut=i?x[i-1].fin:0;
        unsigned fin=i+1<n?x[i+1].debut:c->question;
        if (contient(c,debut,x[i].debut,"з'їли з'їв з'їла витратив віддала віддав загубив продали використала") ||
            contient(c,x[i].fin,fin,"розбито втрачено зіпсовано")) perte=true;
        else if (perte && !contient(c,debut,x[i].debut,"та і також")) return false;
        else if (!perte && !x[i].lot) return false;
        g->ancre=t->mots[x[i].debut].ancre;
        unsigned article=objet_lot(t,x[i].fin);
        bool connu=ir_solde(g,1,article)!=0;
        if (!article || (perte && !connu)) return false;
        if (!connu) articles[nb++]=article;
        if (!ir_mouvement(g,1,article,perte?'-':connu?'+':'=',x[i].valeur)) return false;
    }
    t->cible=zero;
    for (unsigned i=0;i<nb;++i) {
        if (!contient(c,c->question,t->n,t->noms[articles[i]])) {
            bool demande=false;
            for (unsigned j=c->question+1;j<t->n;++j)
                if (objet_lot(t,j)==articles[i]) demande=true;
            if (!demande) return false;
        }
        t->cible=ir_calcul(g,t->cible,'+',ir_solde(g,1,articles[i]));
    }
    return perte && ir_controle(g,zero,'L',t->cible);
}

bool lots_nommes(Composition *c, bool monnaie)
{
    RecitIR *t=&c->t;
    if (strcmp(mot_recit(c,t->n-1),"?") ||
        contient(c,0,t->n-1,"? % не ні або приблизно щодня щотижня майже − +")) return false;
    c->question=t->n;
    for (unsigned i=0;i<t->n;++i)
        if (ir_est(mot_recit(c,i),"скільки") ||
            (!strcmp(mot_recit(c,i),"яка") && !strcmp(mot_recit(c,i+1),"загальна"))) {
            if (c->question<t->n) return false;
            c->question=i;
        }
    if (c->question==t->n || contient(c,c->question,t->n,"якщо через")) return false;
    for (unsigned i=c->question;i<t->n;++i)
        if (strpbrk(mot_recit(c,i),"0123456789")) return false;
    t->fin=c->question;
    for (unsigned i=0;i<c->question;) {
        const char *s=mot_recit(c,i);
        unsigned facteur=0, lot=0;
        t->i=i;
        if (i && !strcmp(mot_recit(c,i-1),"-") &&
            t->mots[i-1].ancre.fin==t->mots[i].ancre.debut && strpbrk(s,"0123456789")) return false;
        if (monnaie && coefficient_recit(s)) return false;
        if (!monnaie) facteur=coefficient_recit(s);
        RefIR valeur=0;
        if (facteur) { valeur=entier(t,i,facteur); ++t->i; }
        else if (!monnaie && ir_est(s,"двох трьох чотирьох п'ятьох шістьох")) {
            static const char *const cardinaux[]={"двох","трьох","чотирьох","п'ятьох","шістьох"};
            for (unsigned j=0;j<sizeof cardinaux/sizeof *cardinaux;++j)
                if (!strcmp(s,cardinaux[j])) valeur=entier(t,i,j+2);
            ++t->i;
        } else valeur=quantite(t,monnaie,&lot);
        if (!valeur) {
            if (t->i!=i || t->graphe.erreur || strpbrk(s,"0123456789") || taille(s,monnaie)) return false;
            ++i;
            continue;
        }
        if (c->n==TERMES_MAX || i==t->i) return false;
        c->termes[c->n++]=(TermeRecit){i,t->i,valeur,facteur!=0,lot};
        i=t->i;
    }
    return c->n>=2 && (monnaie?rendre_monnaie(c):douzaines(c));
}

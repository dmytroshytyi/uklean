/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"

/* La somme et le rapport imposent les deux parts. La question peut
   ensuite modifier un compte ou porter sur la différence entre les deux. */
bool ir_repartir(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    e->agent=ir_agent(t,'n');
    if (!e->agent || !ir_prendre(t,"та і й")) return false;
    e->autre=ir_agent(t,'n');
    if (!e->autre || e->agent==e->autre ||
        !ir_prendre(t,"поділили розділили розподілили ділять поділять розділять")) return false;
    if (ir_prendre(t,"між") && !ir_prendre(t,"собою")) return false;
    e->valeur=ir_mesure(t,true);
    if (!e->valeur) return false;
    Grandeur total=r->noeuds[e->valeur].q;
    if (total.valeur.n<0) return false;
    if (total.dim.devise) e->objet=TRESORERIE_IR;
    else if (total.dim.objet) e->objet=total.dim.objet;
    else return false;
    RefIR a,b;
    if (ir_prendre(t,"порівну")) a=b=ir_constante(r,rat(1,1));
    else {
        if (!ir_prendre(t,"у в") || !ir_prendre(t,"співвідношенні відношенні пропорції")) return false;
        a=ir_lire_nombre(t);
        if (!ir_prendre(t,": до")) return false;
        b=ir_lire_nombre(t);
        if (!a || !b || r->noeuds[a].q.valeur.n<=0 || r->noeuds[b].q.valeur.n<=0) return false;
    }
    Grandeur nul=total;
    nul.valeur=rat(0,1);
    RefIR somme=ir_calcul(r,a,'+',b);
    RefIR vide=ir_nombre(r,nul);
    RefIR zero=ir_constante(r,rat(0,1));
    RefIR part=ir_resoudre(r,somme,vide,zero,e->valeur);
    RefIR x=ir_calcul(r,a,'*',part);
    RefIR y=ir_calcul(r,b,'*',part);
    RefIR bilan=ir_calcul(r,x,'+',y);
    if (!ir_controle(r,bilan,'=',e->valeur)) return false;
    if (total.dim.objet && (r->noeuds[x].q.valeur.d!=1 || r->noeuds[y].q.valeur.d!=1)) return false;
    if (!ir_mouvement(r,e->agent,e->objet,'=',x) || !ir_mouvement(r,e->autre,e->objet,'=',y)) return false;
    e->action="repartir";
    e->facteur=part;
    e->resultat=x;
    t->mentions[0]=(MentionIR){e->agent,ir_genre(t->noms[e->agent]),false,SUJET_IR};
    t->mentions[1]=(MentionIR){e->autre,ir_genre(t->noms[e->autre]),false,SUJET_IR};
    t->nb_mentions=2;
    return true;
}

/* Deux sujets coordonnés gardent le même rang. L’écart
   se calcule sur les versions actuelles des comptes correspondants. */
bool ir_ecart(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    if (!ir_prendre(t,"на") || !ir_prendre(t,"скільки")) return false;
    if (ir_prendre(t,"грошей коштів")) e->objet=TRESORERIE_IR;
    else e->objet=ir_objet(t);
    bool plus=ir_prendre(t,"більше");
    if (!plus && !ir_prendre(t,"менше")) return false;
    if (!ir_prendre(t,"має у в")) return false;
    e->agent=ir_agent(t,'n');
    if (!e->agent) e->agent=ir_agent(t,'p');
    ir_prendre(t,",");
    if (!e->agent || !ir_prendre(t,"ніж аніж")) return false;
    e->autre=ir_agent(t,ir_prendre(t,"у в")?'p':'n');
    if (!e->autre || e->autre==e->agent || !e->objet) return false;
    e->action=plus?"excedent":"deficit";
    e->valeur=ir_solde(r,e->agent,e->objet);
    e->facteur=ir_solde(r,e->autre,e->objet);
    RefIR petit=plus?e->facteur:e->valeur, grand=plus?e->valeur:e->facteur;
    if (!ir_controle(r,petit,'L',grand)) return false;
    e->resultat=ir_calcul(r,grand,'-',petit);
    return e->resultat!=0;
}

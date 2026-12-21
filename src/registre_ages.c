/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include <string.h>

/* Les années d'âge sont des unités de calendrier. Une année civile
   ne correspond pas à un nombre constant de secondes. */
static RefIR annees(RecitIR *t)
{
    RefIR n=ir_lire_nombre(t);
    if (!n || !ir_prendre(t,"рік роки років літ")) return 0;
    Rat x=t->graphe.noeuds[n].q.valeur;
    return x.n>=0 && x.d==1?n:0;
}

static RefIR multiple(RecitIR *t)
{
    if (ir_prendre(t,"вдвічі удвічі")) return ir_constante(&t->graphe,rat(2,1));
    if (ir_prendre(t,"втричі утричі")) return ir_constante(&t->graphe,rat(3,1));
    if (!ir_prendre(t,"у в")) return 0;
    RefIR k=ir_lire_nombre(t);
    Rat x=t->graphe.noeuds[k].q.valeur;
    return k && x.n>x.d && ir_prendre(t,"рази разів")?k:0;
}

static unsigned personne(RecitIR *t)
{
    unsigned id=ir_agent(t,'d');
    return id?id:ir_agent(t,'n');
}

static bool sujet(RecitIR *t, unsigned id, char genre)
{
    char connu=ir_genre(t->noms[id]);
    if (connu=='b' && genre) connu=genre;
    if (connu && genre && genre!=connu) return false;
    t->mentions[0]=(MentionIR){id,connu?connu:genre,false,SUJET_IR};
    t->nb_mentions=1;
    return true;
}

/* Si deux âges sont liés par un facteur k, choisir l'âge le plus
   ancien comme inconnue x. L'âge le plus récent est x + durée = k*x. */
static RefIR histoire(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    RefIR un=ir_constante(r,rat(1,1)), zero=ir_constante(r,rat(0,1));
    bool futur=ir_prendre(t,"через");
    if (futur) {
        e->facteur=annees(t);
        e->agent=personne(t);
        if (!e->facteur || !e->agent || !ir_prendre(t,"буде виповниться")) return 0;
        e->valeur=annees(t);
        if (!e->valeur || !sujet(t,e->agent,0)) return 0;
        e->action="ageDate";
        return ir_resoudre(r,un,e->facteur,zero,e->valeur);
    }
    e->agent=personne(t);
    if (!e->agent) return 0;
    ir_prendre(t,"зараз сьогодні тепер нині");
    if (!ir_est(ir_mot(t),"вдвічі удвічі втричі утричі в у")) {
        bool apres=ir_prendre(t,"буде виповниться");
        e->valeur=annees(t);
        if (!e->valeur || !sujet(t,e->agent,0)) return 0;
        e->action="ageDate";
        if (!apres && t->i==t->fin) return e->valeur;
        if (apres!=ir_prendre(t,"через")) return 0;
        e->facteur=annees(t);
        if (!e->facteur || (!apres && !ir_prendre(t,"тому"))) return 0;
        return apres?ir_resoudre(r,un,e->facteur,zero,e->valeur):
                     ir_calcul(r,e->valeur,'+',e->facteur);
    }
    e->facteur=multiple(t);
    char genre=ir_prendre(t,"старший")?'m':ir_prendre(t,"старша")?'f':0;
    if (!e->facteur || !genre || !sujet(t,e->agent,genre)) return 0;
    ir_prendre(t,",");
    if (!ir_prendre(t,"ніж аніж як")) return 0;
    if (!ir_est(ir_mot(t),"був була") && ir_agent(t,'n')!=e->agent) return 0;
    if (!ir_prendre(t,genre=='m'?"був":"була")) return 0;
    e->valeur=annees(t);
    if (!e->valeur || r->noeuds[e->valeur].q.valeur.n<=0 || !ir_prendre(t,"тому")) return 0;
    e->action="ageRelatif";
    RefIR avant=ir_resoudre(r,un,e->valeur,e->facteur,zero);
    return ir_calcul(r,avant,'+',e->valeur);
}

static RefIR demande(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    const EtapeIR *fait=t->etapes;
    e->agent=fait->agent;
    e->valeur=fait->resultat;
    bool delai=ir_prendre(t,"через");
    if (!ir_prendre(t,"скільки") || !ir_prendre(t,"років літ")) return 0;
    if (delai) {
        if (ir_agent(t,'p')!=e->agent || !ir_prendre(t,"вік") || !ir_prendre(t,"буде стане")) return 0;
        e->facteur=multiple(t);
        if (!e->facteur || !ir_prendre(t,"більшим більший") || !ir_prendre(t,"за ніж")) return 0;
        if (ir_est(ir_mot(t),"його її") && ir_agent(t,'p')!=e->agent) return 0;
        if (!ir_prendre(t,"теперішній нинішній сьогоднішній")) return 0;
        ir_prendre(t,"вік");
        e->action="delai";
        RefIR cible=ir_calcul(r,e->valeur,'*',e->facteur);
        RefIR un=ir_constante(r,rat(1,1)), zero=ir_constante(r,rat(0,1));
        if (!ir_controle(r,e->valeur,'<',cible)) return 0;
        return ir_resoudre(r,un,e->valeur,zero,cible);
    }
    e->action="ageDemande";
    bool futur=ir_prendre(t,"буде виповниться");
    bool passe=!futur && ir_prendre(t,"було");
    if (!futur && !passe) ir_prendre(t,"зараз сьогодні нині");
    if (personne(t)!=e->agent) return 0;
    if (!futur && !passe) {
        futur=ir_prendre(t,"буде виповниться");
        passe=!futur && ir_prendre(t,"було");
        if (!futur && !passe) {
            ir_prendre(t,"зараз сьогодні нині");
            return e->valeur;
        }
    }
    if (futur && !ir_prendre(t,"через")) return 0;
    e->facteur=annees(t);
    if (!e->facteur || (passe && !ir_prendre(t,"тому"))) return 0;
    return ir_calcul(r,e->valeur,passe?'-':'+',e->facteur);
}

bool ir_age(RecitIR *t, EtapeIR *e, bool dernier)
{
    if (t->nb_etapes!=(unsigned)dernier) return false;
    e->objet=ir_nom(t,"рік");
    e->resultat=dernier?demande(t,e):histoire(t,e);
    if (!e->resultat) return false;
    Rat age=t->graphe.noeuds[e->resultat].q.valeur;
    return age.d==1 && age.n>=0;
}

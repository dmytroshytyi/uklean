/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include <string.h>

/* Regrouper les aspects du même verbe. Une question portant sur une
   autre activité ne peut pas reprendre la cadence du premier verbe. */
static const char *activite(const char *mot)
{
    char v[64];
    if (!nom_vesum(mot,'v',v)) return NULL;
    if (ir_est(v,"заробляти заробити")) return "salaire";
    if (ir_est(v,"виготовляти виготовити")) return "fabrication";
    if (ir_est(v,"виробляти виробити")) return "production";
    if (ir_est(v,"збирати зібрати")) return "collecte";
    if (ir_est(v,"проїжджати проїхати")) return "trajet";
    return NULL;
}

bool ir_travail(const RecitIR *t)
{
    if (t->i+2>=t->fin || !activite(t->mots[t->i+1].texte)) return false;
    for (unsigned j=t->i+2;j<t->fin;++j)
        if (ir_unite(t->mots[j].texte).dim.exposant[TEMPS_IR]) return true;
    return false;
}

static RefIR duree(RecitIR *t)
{
    bool unite=ir_unite(ir_mot(t)).valeur.d!=0;
    RefIR x=ir_mesure(t,!unite);
    Grandeur q=t->graphe.noeuds[x].q;
    return x && ir_meme_dim(q.dim,ir_dimension(TEMPS_IR,0,0)) && q.valeur.n>0?x:0;
}

static RefIR periode(RecitIR *t)
{
    if (!ir_est(ir_mot(t),"щодня щоденно щогодини щохвилини щотижня") &&
        !ir_prendre(t,"на за кожні кожну кожен /")) return 0;
    return duree(t);
}

static bool verbe(RecitIR *t)
{
    const char *a=activite(ir_mot(t));
    if (!a || strcmp(a,t->etapes[0].action)) return false;
    ++t->i;
    return true;
}

static bool declaration(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    e->agent=ir_agent(t,'n');
    if (!e->agent) return false;
    if (!t->nb_etapes) {
        e->action=activite(ir_mot(t));
        if (!e->action) return false;
    }
    if (!verbe(t)) return false;
    if (t->nb_etapes && ir_est(ir_mot(t),"удвічі вдвічі утричі втричі у в")) {
        e->objet=t->etapes[0].objet;
        if (!ir_comparaison(t,e)) return false;
        e->resultat=ir_solde(r,e->agent,e->objet);
    } else {
        const char *action=t->etapes[0].action;
        e->valeur=ir_mesure(t,true);
        e->facteur=periode(t);
        if (!e->valeur || !e->facteur) return false;
        Grandeur q=r->noeuds[e->valeur].q;
        if (q.valeur.n<=0 || q.dim.exposant[TEMPS_IR] ||
            (!strcmp(action,"salaire") && !q.dim.devise) ||
            (!strcmp(action,"trajet") && !q.dim.exposant[LONGUEUR_IR])) return false;
        e->action=action;
        e->objet=q.dim.objet?q.dim.objet:q.dim.devise?TRESORERIE_IR:ir_nom(t,action);
        e->resultat=ir_calcul(r,e->valeur,'/',e->facteur);
        if (!ir_mouvement(r,e->agent,e->objet,'=',e->resultat)) return false;
    }
    t->mentions[0]=(MentionIR){e->agent,ir_genre(t->noms[e->agent]),false,SUJET_IR};
    t->nb_mentions=1;
    return e->resultat!=0;
}

bool ir_cadence_agent(RecitIR *t, EtapeIR *e, bool dernier)
{
    if (!dernier) return declaration(t,e);
    RegistreIR *r=&t->graphe;
    if (!ir_prendre(t,"скільки")) return false;
    RefIR cible=activite(ir_mot(t))?0:ir_mesure(t,false);
    if (!verbe(t)) return false;
    e->agent=ir_agent(t,'n');
    e->objet=t->etapes[0].objet;
    if (!e->agent || !ir_prendre(t,"за протягом")) return false;
    e->valeur=ir_solde(r,e->agent,e->objet);
    e->facteur=duree(t);
    if (!e->valeur || !e->facteur) return false;
    if (ir_prendre(t,",")) {
        t->mentions[0]=(MentionIR){e->agent,ir_genre(t->noms[e->agent]),false,SUJET_IR};
        if (!ir_prendre(t,"якщо") || ir_agent(t,'n')!=e->agent ||
            !ir_prendre(t,"працює працюватиме працювала працював")) return false;
        RefIR actif=duree(t), intervalle=periode(t);
        if (!actif || !intervalle || !ir_controle(r,actif,'L',intervalle)) return false;
        RefIR repetitions=ir_calcul(r,e->facteur,'/',intervalle);
        if (!repetitions || r->noeuds[repetitions].q.valeur.d!=1) return false;
        e->facteur=ir_calcul(r,actif,'*',repetitions);
    }
    if (!cible) {
        if (strcmp(t->etapes[0].action,"salaire")) return false;
        Grandeur u=r->noeuds[t->etapes[0].valeur].q;
        u.valeur=rat(1,1);
        cible=ir_nombre(r,u);
    }
    if (ir_lier(r->noeuds[e->valeur].q,r->noeuds[e->facteur].q,r->noeuds[cible].q.dim)!='*') return false;
    e->action="cumul";
    RefIR produit=ir_calcul(r,e->valeur,'*',e->facteur);
    if (!produit || (r->noeuds[produit].q.dim.objet && r->noeuds[produit].q.valeur.d!=1)) return false;
    e->resultat=ir_convertir(r,produit,cible);
    return e->resultat!=0;
}

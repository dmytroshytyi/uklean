/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"

/* Chaque relation explicite « a pour b » peut être lue dans les deux sens.
   Une dimension comprend aussi le bien ou la devise. Le calcul conserve
   toutes les contraintes, même celles qui ne sont pas sur le chemin le plus court. */
static bool tarif(const char *s)
{
    return ir_est(s,"коштує коштують коштувало коштували");
}

bool ir_proportions(const RecitIR *t)
{
    if (ir_est(ir_mot(t),"за на для з із")) return true;
    for (unsigned i=t->i+1;i<t->fin;++i)
        if (tarif(t->mots[i].texte)) return true;
    return false;
}

static bool rapport(RecitIR *t, EtapeIR *e)
{
    bool prefixe=ir_prendre(t,"за на для з із");
    e->valeur=ir_mesure(t,true);
    if (!e->valeur) return false;
    bool argent=tarif(ir_mot(t)) || ir_est(ir_mot(t),"платять");
    if (argent) {
        if (!prefixe && !tarif(ir_mot(t))) return false;
        ++t->i;
    }
    else if (!prefixe || !ir_prendre(t,"потрібно треба необхідно виходить отримують виготовляють виробляють")) return false;
    e->facteur=ir_mesure(t,true);
    if (!e->facteur) return false;
    Grandeur a=t->graphe.noeuds[e->valeur].q, b=t->graphe.noeuds[e->facteur].q;
    if (a.valeur.n<=0 || b.valeur.n<=0 || ir_meme_dim(a.dim,b.dim) ||
        (argent && !b.dim.devise) || (a.dim.objet && a.valeur.d!=1) ||
        (b.dim.objet && b.valeur.d!=1)) return false;
    e->action="proportion";
    e->objet=a.dim.objet;
    return t->i==t->fin;
}

RefIR ir_atteindre(const RegistreIR *r, const ReseauIR *reseau, Dim cible)
{
    for (unsigned i=0;i<reseau->n;++i)
        if (ir_meme_dim(r->noeuds[reseau->mesures[i]].q.dim,cible)) return reseau->mesures[i];
    return 0;
}

/* Parcours en largeur depuis la donnée de la question. Pour un lien
   a vers b et une quantité x connue, calculer y = (x/a)*b. Si y existe
   déjà, prouver son accord. Un cycle incohérent provoque un refus. */
bool ir_deployer(RecitIR *t, RefIR source, ReseauIR *reseau)
{
    RegistreIR *r=&t->graphe;
    if (!source || source>r->n || t->nb_etapes>IR_PHRASES) return false;
    /* Multiplier tous les rapports par zéro cacherait un cycle contradictoire.
       Dans ce cas, vérifier le réseau sur une unité, puis appliquer le zéro. */
    Grandeur depart=r->noeuds[source].q;
    RefIR base=depart.valeur.n?source:ir_nombre(r,(Grandeur){rat(1,1),depart.dim});
    if (!base) return false;
    *reseau=(ReseauIR){.mesures={base},.n=1};
    bool utilises[IR_PHRASES]={0};
    AncreIR question=r->ancre;
    for (unsigned i=0;i<reseau->n;++i) {
        RefIR x=reseau->mesures[i];
        Dim d=r->noeuds[x].q.dim;
        for (unsigned j=0;j<t->nb_etapes;++j) {
            if (utilises[j]) continue;
            EtapeIR *e=t->etapes+j;
            RefIR a=e->valeur,b=e->facteur;
            if (ir_meme_dim(d,r->noeuds[b].q.dim)) {
                a=e->facteur;
                b=e->valeur;
            }
            if (!ir_meme_dim(d,r->noeuds[a].q.dim)) continue;
            utilises[j]=true;
            r->ancre=e->ancre;
            RefIR facteur=ir_calcul(r,x,'/',a);
            RefIR y=ir_calcul(r,facteur,'*',b);
            if (!y) return 0;
            RefIR precedent=ir_atteindre(r,reseau,r->noeuds[b].q.dim);
            if (!precedent) reseau->mesures[reseau->n++]=y;
            else if (!ir_controle(r,y,'=',precedent)) return 0;
            RefIR retour=ir_calcul(r,y,'/',b);
            if (!ir_controle(r,facteur,'=',retour)) return 0;
            e->resultat=y;
        }
    }
    r->ancre=question;
    for (unsigned j=0;j<t->nb_etapes;++j) if (!utilises[j]) return 0;
    if (source!=base) {
        RefIR facteur=ir_calcul(r,source,'/',base);
        for (unsigned j=1;j<reseau->n;++j)
            reseau->mesures[j]=ir_calcul(r,reseau->mesures[j],'*',facteur);
        reseau->mesures[0]=source;
    }
    return !r->erreur;
}

bool ir_proportion(RecitIR *t, EtapeIR *e, bool dernier)
{
    if (!dernier) return rapport(t,e);
    if (!ir_prendre(t,"скільки")) return false;
    RegistreIR *r=&t->graphe;
    if (tarif(ir_mot(t))) {
        ++t->i;
        enum Monnaie devise=SANS_DEVISE;
        for (unsigned i=0;i<t->nb_etapes;++i) {
            const EtapeIR *lien=t->etapes+i;
            enum Monnaie a=r->noeuds[lien->valeur].q.dim.devise;
            enum Monnaie b=r->noeuds[lien->facteur].q.dim.devise;
            if (a && b) return false;
            if (!a && !b) continue;
            if (devise && devise!=(a?a:b)) return false;
            devise=a?a:b;
        }
        if (!devise) return false;
        e->facteur=ir_nombre(r,(Grandeur){rat(1,1),ir_dimension(ARGENT_IR,0,devise)});
    } else {
        e->facteur=ir_mesure(t,false);
        ir_prendre(t,"потрібно треба");
        if (!ir_prendre(t,"за на для з із")) return false;
    }
    e->valeur=ir_mesure(t,true);
    if (!e->valeur || !e->facteur || t->i!=t->fin) return false;
    Grandeur donnee=r->noeuds[e->valeur].q;
    Dim cible=r->noeuds[e->facteur].q.dim;
    if (donnee.valeur.n<=0 || (donnee.dim.objet && donnee.valeur.d!=1) ||
        ir_meme_dim(donnee.dim,cible)) return false;
    ReseauIR reseau;
    if (!ir_deployer(t,e->valeur,&reseau)) return false;
    RefIR y=ir_atteindre(r,&reseau,cible);
    if (!y || (cible.objet && r->noeuds[y].q.valeur.d!=1)) return false;
    e->action="proportionFinale";
    e->resultat=ir_convertir(r,y,e->facteur);
    return e->resultat!=0;
}

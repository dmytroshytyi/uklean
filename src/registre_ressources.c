/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "registre_texte.h"

/* Ce module ne lit aucun mot. Une demande associe une grandeur cible à
   des bornes indépendantes. Les dimensions identifient les ressources. */
static bool valide(const RegistreIR *r, RefIR x)
{
    if (!x || x>r->n) return false;
    Grandeur q=r->noeuds[x].q;
    return q.valeur.n>=0 && (!q.dim.objet || q.valeur.d==1);
}

static bool liee(const RegistreIR *r, const DemandeIR *d, Dim dim)
{
    for (unsigned i=0;i<d->n;++i)
        if (ir_meme_dim(dim,r->noeuds[d->bornes[i]].q.dim)) return true;
    return false;
}

/* Une dimension terminale a un seul voisin. Les mesures
   intermédiaires d'une chaîne ne sont pas des stocks supplémentaires. */
static bool terminale(const RecitIR *t, Dim dim)
{
    const RegistreIR *r=&t->graphe;
    RefIR voisin=0;
    for (unsigned i=0;i<t->nb_etapes;++i) {
        const EtapeIR *e=t->etapes+i;
        RefIR x=e->valeur, y=e->facteur;
        if (ir_meme_dim(dim,r->noeuds[y].q.dim)) y=x;
        else if (!ir_meme_dim(dim,r->noeuds[x].q.dim)) continue;
        if (voisin && !ir_meme_dim(r->noeuds[y].q.dim,r->noeuds[voisin].q.dim)) return false;
        voisin=y;
    }
    return voisin!=0;
}

/* Un reste sans cible explicite nécessite un unique produit comptable.
   Une pièce qui sert à un assemblage est un intermédiaire. */
static RefIR produit(RecitIR *t, const DemandeIR *d)
{
    RegistreIR *r=&t->graphe;
    unsigned objet=0;
    for (unsigned i=1;i<=t->nb_noms;++i) {
        Dim dim=ir_dimension(COMPTE_IR,i,0);
        if (liee(r,d,dim)) continue;
        bool entree=false, sortie=false;
        for (unsigned j=0;j<t->nb_etapes;++j) {
            const EtapeIR *e=t->etapes+j;
            if (ir_meme_dim(dim,r->noeuds[e->valeur].q.dim)) sortie=true;
            if (ir_meme_dim(dim,r->noeuds[e->facteur].q.dim)) entree=true;
        }
        if ((!sortie || entree) && !(t->nb_etapes==1 && entree)) continue;
        if (objet) return 0;
        objet=i;
    }
    return objet?ir_nombre(r,(Grandeur){rat(1,1),ir_dimension(COMPTE_IR,objet,0)}):0;
}

static bool preparer(RecitIR *t, const DemandeIR *d, RefIR source)
{
    RegistreIR *r=&t->graphe;
    ReseauIR reseau;
    if (!valide(r,source) || !ir_deployer(t,source,&reseau)) return false;
    for (unsigned i=1;i<reseau.n;++i) {
        Dim dim=r->noeuds[reseau.mesures[i]].q.dim;
        if (d->but!=MINIMUM_IR && terminale(t,dim) && !liee(r,d,dim)) return false;
    }
    for (unsigned i=0;i<d->n;++i) {
        Dim dim=r->noeuds[d->bornes[i]].q.dim;
        if (ir_meme_dim(dim,r->noeuds[source].q.dim)) return false;
        RefIR cout=ir_atteindre(r,&reseau,dim);
        if (!cout) return false;
        r->limites[i]=(LimiteIR){cout,d->bornes[i]};
    }
    r->nb_limites=d->n;
    return true;
}

/* Les quotients sont comparés avant tout arrondi. Pour une capacité,
   choisir le plus petit. Pour des besoins à couvrir, le plus grand.
   La borne active exclut l'entier voisin et toutes vérifient le résultat. */
static RefIR optimiser(RegistreIR *r, bool minimum, bool entier)
{
    unsigned actif=0;
    Rat meilleur={0};
    for (unsigned i=0;i<r->nb_limites;++i) {
        LimiteIR l=r->limites[i];
        Rat cout=r->noeuds[l.cout].q.valeur;
        if (cout.n<=0) return 0;
        Rat q=rat_div(r->noeuds[l.borne].q.valeur,cout);
        if (!q.d) return 0;
        Rat ecart=i?rat_sub(q,meilleur):q;
        if (!ecart.d) return 0;
        if (!i || (minimum?ecart.n>0:ecart.n<0)) { actif=i; meilleur=q; }
    }
    LimiteIR a=r->limites[actif];
    RefIR n;
    if (entier) {
        RefIR zero=ir_nombre(r,(Grandeur){rat(0,1),r->noeuds[a.borne].q.dim});
        RefIR un=ir_constante(r,rat(1,1));
        n=ir_lots(r,a.borne,a.cout,zero,un,minimum);
        r->optimum=n;
        r->plafond=minimum;
    } else n=ir_calcul(r,a.borne,'/',a.cout);
    if (!n) return 0;
    for (unsigned i=0;i<r->nb_limites;++i) {
        if (i==actif && entier) continue;
        LimiteIR l=r->limites[i];
        RefIR y=ir_calcul(r,n,'*',l.cout);
        if (!ir_controle(r,minimum?l.borne:y,i==actif?'=':'L',minimum?y:l.borne)) return 0;
    }
    return n;
}

static RefIR bilan(RegistreIR *r, const DemandeIR *d, RefIR nombre)
{
    bool possible=true;
    RefIR solde=0;
    for (unsigned i=0;i<r->nb_limites;++i) {
        LimiteIR l=r->limites[i];
        RefIR requis=nombre?ir_calcul(r,nombre,'*',l.cout):l.cout;
        RefIR delta=ir_calcul(r,l.borne,'-',requis);
        if (!delta) return 0;
        bool assez=r->noeuds[delta].q.valeur.n>=0;
        if (!(assez?ir_controle(r,requis,'L',l.borne):ir_controle(r,l.borne,'<',requis))) return 0;
        possible=possible && assez;
        if (d->but==SUFFISANT_IR || !ir_meme_dim(r->noeuds[delta].q.dim,r->noeuds[d->unite].q.dim)) continue;
        if (d->but!=MANQUE_IR) solde=delta;
        else solde=assez?ir_calcul(r,requis,'-',requis):ir_calcul(r,requis,'-',l.borne);
    }
    if (d->but==SUFFISANT_IR) {
        r->decision=true;
        return ir_constante(r,rat(possible,1));
    }
    if (!possible && d->but!=MANQUE_IR) return 0;
    return ir_convertir(r,solde,d->unite);
}

static RefIR resoudre(RecitIR *t, const DemandeIR *d)
{
    RegistreIR *r=&t->graphe;
    if (d->but==EXACT_IR) {
        ReseauIR reseau;
        Dim cible=r->noeuds[d->unite].q.dim;
        if (d->n!=1 || liee(r,d,cible) || !ir_deployer(t,d->bornes[0],&reseau)) return 0;
        RefIR y=ir_atteindre(r,&reseau,cible);
        if (!y || (cible.objet && r->noeuds[y].q.valeur.d!=1)) return 0;
        return ir_convertir(r,y,d->unite);
    }
    bool fixe=d->but==SUFFISANT_IR || d->but==SOLDE_IR || d->but==MANQUE_IR;
    RefIR x=fixe?d->objectif:d->but==RESTE_IR?produit(t,d):d->unite;
    if (!preparer(t,d,x)) return 0;
    if (fixe) return bilan(r,d,0);
    RefIR n=optimiser(r,d->but==MINIMUM_IR,r->noeuds[x].q.dim.objet!=0);
    if (!n) return 0;
    return d->but==RESTE_IR?bilan(r,d,n):n;
}

bool ir_ressources(RecitIR *t, const DemandeIR *d)
{
    static const char *const noms[]={
        "proportionFinale","capacite","minimum","reste","suffisant","solde","manque"
    };
    RegistreIR *r=&t->graphe;
    if (!d->n || d->n>IR_PHRASES || d->n>IR_CONTROLES || !t->nb_etapes ||
        t->nb_etapes>=IR_PHRASES || (unsigned)d->but>MANQUE_IR ||
        (d->but!=SUFFISANT_IR && !valide(r,d->unite))) return false;
    for (unsigned i=0;i<d->n;++i) {
        if (!valide(r,d->bornes[i])) return false;
        Dim dim=r->noeuds[d->bornes[i]].q.dim;
        for (unsigned j=0;j<i;++j)
            if (ir_meme_dim(dim,r->noeuds[d->bornes[j]].q.dim)) return false;
    }
    RefIR resultat=resoudre(t,d);
    if (!resultat || r->erreur) return false;
    EtapeIR *e=&t->etapes[t->nb_etapes++];
    e->ancre=r->ancre;
    e->action=noms[d->but];
    e->valeur=d->bornes[0];
    e->facteur=d->objectif?d->objectif:d->unite;
    e->objet=r->noeuds[e->facteur].q.dim.objet;
    t->cible=e->resultat=resultat;
    return true;
}

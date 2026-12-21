/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include <string.h>

/* Une durée civile se compare à une autre durée civile. Une année vaut
   douze mois. Aucune conversion implicite des mois en jours. */
static RefIR intervalle(RecitIR *t)
{
    RegistreIR *r=&t->graphe;
    RefIR n=ir_lire_nombre(t);
    if (!n || r->noeuds[n].q.valeur.n<=0) return 0;
    Grandeur unite=ir_unite(ir_mot(t));
    if (unite.dim.exposant[TEMPS_IR]) ++t->i;
    else {
        bool an=ir_prendre(t,"рік роки років");
        if (!an && !ir_prendre(t,"місяць місяці місяців")) return 0;
        unite=(Grandeur){rat(an?12:1,1),ir_dimension(COMPTE_IR,ir_nom(t,"місяць"),0)};
    }
    RefIR base=ir_nombre(r,unite);
    return ir_calcul(r,n,'*',base);
}

/* Le produit peut avoir un complément. Les mots doivent être repris
   à l'identique si la question désigne à nouveau le produit. */
static unsigned produit(RecitIR *t)
{
    if (!nom_vesum(ir_mot(t),'q',NULL)) return 0;
    char nom[64];
    strcpy(nom,ir_mot(t));
    ++t->i;
    const char *s=ir_mot(t);
    if (nom_vesum(s,'g',NULL) || nom_vesum(s,'m',NULL)) {
        size_t k=strlen(nom);
        if (k+1+strlen(s)>=sizeof nom) return 0;
        nom[k]=' ';
        strcpy(nom+k+1,s);
        ++t->i;
    }
    return ir_nom(t,nom);
}

bool ir_est_prix(const RecitIR *t)
{
    if (t->prix || ir_est(ir_mot(t),"ціна вартість")) return true;
    if (ir_mot(t)[0]>='0' && ir_mot(t)[0]<='9') return false;
    unsigned i=t->i+ir_est(ir_mot(t),"якщо");
    for (unsigned j=i+1;j<=i+2 && j<t->fin;++j)
        if (ir_est(t->mots[j].texte,"коштує коштував коштувала коштувало")) return true;
    return false;
}

bool ir_prix(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    if (t->intervalle) return false;
    if (!t->prix) {
        ir_prendre(t,"якщо");
        if (ir_prendre(t,"ціна вартість")) {
            if (!ir_unite(ir_mot(t)).valeur.d && nom_vesum(ir_mot(t),'g',NULL)) ++t->i;
            ir_prendre(t,"становить становила була дорівнює");
        } else {
            e->objet=produit(t);
            if (!e->objet || !ir_prendre(t,"коштує коштував коштувала коштувало")) return false;
        }
        e->action="prix";
        e->resultat=e->valeur=t->prix_initial=t->prix=ir_mesure(t,true);
        return t->prix && r->noeuds[t->prix].q.dim.devise;
    }
    e->objet=t->etapes[0].objet;
    ir_prendre(t,"ціна ціну вартість її");
    int signe=ir_prendre(t,"знижка знизили знизилася знижується зменшили зменшилася зменшується дешевше впала")?-1:
              ir_prendre(t,"націнка надбавка податок підвищили підвищилася підвищується збільшили збільшилася зросла зростає дорожче")?1:0;
    if (!signe) return false;
    ir_prendre(t,"на");
    RefIR pourcent=ir_lire_nombre(t);
    if (!pourcent || !ir_prendre(t,"% відсотків відсотки відсоток")) return false;
    bool initial=ir_prendre(t,"від");
    if (initial && (!ir_prendre(t,"початкової") || !ir_prendre(t,"ціни вартості"))) return false;
    RefIR cent=ir_constante(r,rat(100,1));
    e->facteur=ir_calcul(r,pourcent,'/',cent);
    e->action=signe>0?"hausse":"baisse";
    e->valeur=initial?t->prix_initial:t->prix;
    t->variation=(VariationIR){signe,e->facteur,initial};
    if (ir_prendre(t,"кожні кожен кожну")) {
        e->action=signe>0?"haussePeriodique":"baissePeriodique";
        e->resultat=t->intervalle=intervalle(t);
        return e->resultat!=0;
    }
    e->resultat=t->prix=ir_varier(r,t->prix_initial,t->prix,t->variation);
    return e->resultat!=0;
}

bool ir_prix_final(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    e->objet=t->etapes[0].objet;
    if (ir_prendre(t,"яка яку")) {
        ir_prendre(t,"кінцева нова остаточна тепер");
        ir_prendre(t,"буде");
        if (!ir_prendre(t,"ціна вартість")) return false;
        ir_prendre(t,"тепер зараз");
    } else {
        if (!ir_prendre(t,"скільки") || !ir_prendre(t,"коштує коштуватиме") ||
            !e->objet || produit(t)!=e->objet) return false;
    }
    e->action="prixFinal";
    if (t->intervalle) {
        if (!ir_prendre(t,"через за")) return false;
        e->valeur=intervalle(t);
        if (!e->valeur || !ir_meme_dim(r->noeuds[e->valeur].q.dim,r->noeuds[t->intervalle].q.dim))
            return false;
        e->facteur=ir_calcul(r,e->valeur,'/',t->intervalle);
        Rat n=r->noeuds[e->facteur].q.valeur;
        if (n.d!=1 || n.n<1) return false;
        VariationIR v=t->variation;
        if (v.sur_initial) {
            /* Chaque variation possède la même base. */
            v.taux=ir_calcul(r,v.taux,'*',e->facteur);
            t->prix=ir_varier(r,t->prix_initial,t->prix,v);
        } else {
            if (n.n>IR_MAX) return false;
            for (int64_t i=0;i<n.n && t->prix;++i)
                t->prix=ir_varier(r,t->prix_initial,t->prix,v);
        }
    }
    e->resultat=t->prix;
    return e->resultat!=0;
}

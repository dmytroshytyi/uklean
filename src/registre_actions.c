/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include <string.h>

static void memoriser(RecitIR *t, unsigned agent, unsigned autre, RangIR rang)
{
    t->nb_mentions=0;
    if (agent) t->mentions[t->nb_mentions++]=(MentionIR){agent,ir_genre(t->noms[agent]),false,SUJET_IR};
    if (autre) t->mentions[t->nb_mentions++]=(MentionIR){autre,ir_genre(t->noms[autre]),false,rang};
}

static unsigned bien_unique(const RecitIR *t, unsigned agent)
{
    unsigned bien=0;
    for (unsigned i=1;i<=t->graphe.nb_etats;++i) {
        const EtatIR *e=t->graphe.etats+i;
        if (e->agent!=agent || e->objet==TRESORERIE_IR) continue;
        if (bien && bien!=e->objet) return 0;
        bien=e->objet;
    }
    return bien;
}

static RefIR pieces(RecitIR *t, RefIR nombre, unsigned objet)
{
    if (!nombre || !objet || t->graphe.noeuds[nombre].q.valeur.d!=1) return 0;
    Grandeur unite={rat(1,1),ir_dimension(COMPTE_IR,objet,0)};
    RefIR u=ir_nombre(&t->graphe,unite);
    return ir_calcul(&t->graphe,nombre,'*',u);
}

static CommerceIR *compte(RecitIR *t, unsigned agent, unsigned objet, bool creer)
{
    CommerceIR *choix=NULL;
    for (unsigned i=0;i<t->nb_comptes;++i) {
        CommerceIR *c=t->comptes+i;
        if (c->agent!=agent || (objet && c->objet!=objet)) continue;
        if (choix) return NULL;
        choix=c;
    }
    if (choix || !creer || t->nb_comptes==IR_PRODUITS) return choix;
    choix=t->comptes+t->nb_comptes++;
    *choix=(CommerceIR){.agent=agent,.objet=objet};
    return choix;
}

static bool commerce(RecitIR *t, EtapeIR *e, bool vente)
{
    bool unitaire=ir_prendre(t,"по");
    if (!unitaire && !ir_prendre(t,"за")) return false;
    RegistreIR *r=&t->graphe;
    RefIR montant=ir_mesure(t,true);
    if (!montant || !r->noeuds[montant].q.dim.devise) return false;
    if (ir_prendre(t,"кожен кожне кожну кожна")) unitaire=true;
    Grandeur unite={rat(1,1),ir_dimension(COMPTE_IR,e->objet,0)};
    RefIR base=unitaire?ir_nombre(r,unite):e->valeur;
    e->facteur=ir_calcul(r,montant,'/',base);
    CommerceIR *c=compte(t,e->agent,e->objet,!vente);
    if (!c || !ir_transaction(r,c,vente,e->valeur,e->facteur)) return false;
    e->action=vente?"vendre":"acheter";
    return true;
}

static bool partage(RecitIR *t, EtapeIR *e, RefIR fraction)
{
    RegistreIR *r=&t->graphe;
    bool lie=ir_prendre(t,"від з із");
    bool reste=ir_prendre(t,"решти залишку решту");
    bool total=ir_prendre(t,"усього всього");
    if (ir_prendre(t,"початкової")) {
        if (!ir_prendre(t,"кількості")) return false;
        total=true;
    }
    if (lie && !reste && !total && t->i==t->fin) return false;
    if (reste && total) return false;
    if (t->i<t->fin) e->objet=ir_objet(t);
    else e->objet=bien_unique(t,e->agent);
    RefIR avant=ir_solde(r,e->agent,e->objet);
    if (!avant) return false;
    unsigned i=0;
    while (i<t->nb_partages && (t->proprietaires[i]!=e->agent || t->biens[i]!=e->objet)) ++i;
    if (i==IR_PRODUITS) return false;
    PartageIR *p=t->partages+i;
    if (i==t->nb_partages) {
        ++t->nb_partages;
        t->proprietaires[i]=e->agent;
        t->biens[i]=e->objet;
        p->initial=avant;
    } else if (p->reste!=avant) return false;
    if (!ir_partager(r,p,fraction,reste)) return false;
    e->action=reste?"partReste":"partInitiale";
    e->valeur=p->dernier;
    e->facteur=fraction;
    if (!ir_mouvement(r,e->agent,e->objet,'-',e->valeur)) return false;
    p->reste=ir_solde(r,e->agent,e->objet);
    return true;
}

static bool comparaison(RecitIR *t, EtapeIR *e)
{
    bool addition=ir_prendre(t,"на");
    RefIR k=0;
    if (ir_prendre(t,"удвічі вдвічі")) k=ir_constante(&t->graphe,rat(2,1));
    else if (ir_prendre(t,"утричі втричі")) k=ir_constante(&t->graphe,rat(3,1));
    else {
        if (!addition && !ir_prendre(t,"у в")) return false;
        k=ir_lire_nombre(t);
        if (!k || (!addition && !ir_prendre(t,"разів рази раз"))) return false;
    }
    if (!ir_est(ir_mot(t),"більше менше")) e->objet=ir_objet(t);
    bool plus=ir_prendre(t,"більше");
    if (!plus && !ir_prendre(t,"менше")) return false;
    if (!e->objet && !ir_est(ir_mot(t),", ніж за від")) e->objet=ir_objet(t);
    ir_prendre(t,",");
    char cas=ir_prendre(t,"ніж")?'n':'p';
    if (ir_prendre(t,"у в за від")) cas='p';
    e->autre=ir_agent(t,cas);
    if (!e->autre) return false;
    if (!e->objet) e->objet=bien_unique(t,e->autre);
    char op=addition?(plus?'+':'-'):(plus?'*':'/');
    e->valeur=addition?pieces(t,k,e->objet):k;
    e->action=addition?(plus?"plus":"moins"):(plus?"multiple":"quotient");
    return ir_comparer(&t->graphe,(ComparaisonIR){e->autre,e->agent,e->objet,op,e->valeur});
}

static bool action(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    bool possession=ir_prendre(t,"у в");
    e->agent=ir_agent(t,possession?'p':'n');
    if (!e->agent) return false;
    char v[64]="мати";
    if (possession) ir_prendre(t,"є було був були була");
    else {
        if (!ir_est(ir_mot(t),"має мають") && !nom_vesum(ir_mot(t),'v',v)) return false;
        ++t->i;
    }
    if (ir_est(v,"мати") && ir_est(ir_mot(t),"на у в вдвічі удвічі втричі утричі"))
        return comparaison(t,e);
    bool don=ir_est(v,"дати давати віддати передати подарувати надіслати переказати");
    bool achat=ir_est(v,"купити придбати купувати"), vente=ir_est(v,"продати продавати перепродати");
    char op=ir_est(v,"мати")?'=':
            achat || ir_est(v,"отримати одержати додати знайти зібрати заробити")?'+':
            vente || don || ir_est(v,"витратити використати забрати з'їсти втратити загубити")?'-':0;
    if (!op) return false;
    if (don) e->autre=ir_agent(t,'d');
    ir_prendre(t,"ще");
    unsigned debut=t->i;
    RefIR n=ir_lire_nombre(t);
    if (!n) return false;
    if (op=='-' && !don && !vente && (r->noeuds[n].q.valeur.d!=1 ||
        ir_est(ir_mot(t),"від решти залишку"))) return partage(t,e,n);
    Grandeur monnaie=ir_unite(ir_mot(t));
    if (monnaie.dim.devise) {
        if (achat || vente) return false;
        t->i=debut;
        e->valeur=ir_mesure(t,true);
        e->objet=TRESORERIE_IR;
    } else {
        if (ir_prendre(t,"з із")) {
            if (!ir_prendre(t,"них")) return false;
            e->objet=bien_unique(t,e->agent);
        } else e->objet=ir_objet(t);
        if (!e->objet) return false;
        e->valeur=pieces(t,n,e->objet);
    }
    if (!e->valeur) return false;
    if (don && !e->autre) e->autre=ir_agent(t,'d');
    if (don && e->autre) {
        e->action="transferer";
        return ir_transferer(r,e->agent,e->autre,e->objet,e->valeur);
    }
    if ((achat || vente) && t->i<t->fin) return commerce(t,e,vente);
    if (compte(t,e->agent,e->objet,false)) return false;
    e->action=op=='='?"observer":op=='+'?"ajouter":"retirer";
    return ir_mouvement(r,e->agent,e->objet,op,e->valeur);
}

static bool prix(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    if (!t->prix) {
        if (!ir_prendre(t,"ціна вартість")) return false;
        if (!ir_unite(ir_mot(t)).valeur.d && nom_vesum(ir_mot(t),'g',NULL)) ++t->i;
        ir_prendre(t,"становить становила була дорівнює");
        e->action="prix";
        e->resultat=e->valeur=t->prix_initial=t->prix=ir_mesure(t,true);
        return t->prix && r->noeuds[t->prix].q.dim.devise;
    }
    ir_prendre(t,"ціна ціну вартість її");
    int signe=ir_prendre(t,"знижка знизили знизилася зменшили зменшилася дешевше впала")?-1:
              ir_prendre(t,"націнка надбавка податок підвищили підвищилася збільшили збільшилася зросла дорожче")?1:0;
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
    t->prix=ir_varier(r,t->prix_initial,t->prix,(VariationIR){signe,e->facteur,initial});
    e->resultat=t->prix;
    return t->prix!=0;
}

bool ir_etape(RecitIR *t, EtapeIR *e)
{
    if (ir_est(ir_mot(t),"ціна вартість") || t->prix) return prix(t,e);
    if (!action(t,e)) return false;
    e->resultat=ir_solde(&t->graphe,e->agent,e->objet);
    memoriser(t,e->agent,e->autre,INDIRECT_IR);
    return e->resultat!=0;
}

bool ir_question(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    if (t->prix) {
        if (!ir_prendre(t,"яка яку")) return false;
        ir_prendre(t,"кінцева нова остаточна тепер");
        if (!ir_prendre(t,"ціна вартість")) return false;
        ir_prendre(t,"тепер зараз");
        e->action="prixFinal";
        e->resultat=t->prix;
        return true;
    }
    if (!ir_prendre(t,"скільки який яка")) return false;
    ir_prendre(t,"чистий загальний");
    bool profit=ir_prendre(t,"прибуток прибутку");
    bool argent=!profit && ir_prendre(t,"грошей коштів");
    if (!profit && !argent && !ir_est(ir_mot(t),"має залишилось залишилося у в")) e->objet=ir_objet(t);
    ir_prendre(t,"має залишилось залишилося заробив заробила отримав отримала");
    bool possession=ir_prendre(t,"у в");
    e->agent=ir_agent(t,possession || profit?'p':'n');
    if (!e->agent && profit) e->agent=ir_agent(t,'n');
    if (!e->agent) return false;
    ir_prendre(t,"тепер зараз залишилось залишилося");
    if (profit) {
        CommerceIR *c=compte(t,e->agent,0,false);
        if (!c) return false;
        e->action="benefice";
        e->objet=c->objet;
        e->resultat=ir_benefice(r,c);
    } else {
        if (argent) e->objet=TRESORERIE_IR;
        if (!e->objet) e->objet=ir_objet(t);
        if (!e->objet) return false;
        e->action="solde";
        e->resultat=ir_solde(r,e->agent,e->objet);
    }
    return e->resultat!=0;
}

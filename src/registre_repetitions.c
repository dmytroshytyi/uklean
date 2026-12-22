/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>

/* Une proposition donne deux mesures liées. La question fournit une
   mesure et désigne l'autre. Leur ordre dans le texte est indifférent. */
static bool segment(RecitIR *t, unsigned debut, unsigned fin)
{
    if (debut>=fin || fin>t->n) return false;
    t->i=debut;
    t->fin=fin;
    t->graphe.ancre=(AncreIR){t->mots[debut].ancre.debut,t->mots[fin-1].ancre.fin};
    return true;
}

/* Sans nombre, seul le singulier vaut une unité. Ne pas transformer
   « за хвилини » ou « за кілька хвилин » en une minute. */
static RefIR mesure(RecitIR *t)
{
    unsigned debut=t->i;
    bool genitif=debut && ir_est(t->mots[debut-1].texte,"для з із зі протягом вистачить достатньо після");
    if (genitif) {
        for (unsigned j=debut;j<t->fin && j<debut+5;++j) {
            char *forme=t->mots[j].texte;
            const char *cardinal=cardinal_normalise(forme);
            if (cardinal==forme) break;
            strcpy(forme,cardinal);
        }
    }
    RefIR x=ir_mesure(t,true);
    if (x || t->i!=debut || t->graphe.erreur) return x;
    const char *s=ir_mot(t);
    if (!ir_est(s,"мс с сек хв год кг км см мм грн л мл") && !nom_vesum(s,genitif?'g':'s',NULL)) return 0;
    return ir_mesure(t,false);
}

static const char *const durees="триває тривають триватиме триватимуть займає займають займе займуть";
static const char *const besoins="треба потрібно необхідно";
static const char *const execution="зробити виконати здійснити завершити повторити провести";

static bool possibilite(RecitIR *t)
{
    static const struct { const char *sujets, *verbes; } formes[]={
        {"я","можу зможу встигну"}, {"ти","можеш зможеш встигнеш"},
        {"він вона","може зможе встигне"}, {"ми","можемо зможемо встигнемо"},
        {"ви","можете зможете встигнете"}, {"вони","можуть зможуть встигнуть"}
    };
    if (ir_prendre(t,"можна можливо")) return true;
    for (unsigned j=0;j<sizeof formes/sizeof *formes;++j) {
        bool sujet=ir_prendre(t,formes[j].sujets);
        if (ir_prendre(t,formes[j].verbes)) return true;
        if (sujet) { --t->i; return false; }
    }
    return false;
}

/* Dans « щоб V, потрібно ... », V lui-même identifie l'action.
   Aucune liste de verbes par domaine n'est nécessaire dans cette forme. */
static RefIR occurrence(RecitIR *t, unsigned objet)
{
    if (!objet) return 0;
    return ir_nombre(&t->graphe,(Grandeur){rat(1,1),ir_dimension(COMPTE_IR,objet,0)});
}

static bool fait(RecitIR *t)
{
    if (t->nb_etapes>=IR_PHRASES-1) return false;
    EtapeIR *e=&t->etapes[t->nb_etapes];
    e->ancre=t->graphe.ancre;
    e->action="proportion";
    bool verbe=ir_prendre(t,"щоб аби");
    bool prefixe=!verbe && ir_prendre(t,"на для з із за");
    if (verbe) {
        char v[64];
        if (!nom_vesum(ir_mot(t),'v',v)) return false;
        ++t->i;
        ir_prendre(t,",");
        e->valeur=occurrence(t,ir_nom(t,v));
    } else if (ir_prendre(t,"кожен кожна кожне кожну кожний")) {
        if (ir_prendre(t,"із з")) {
            /* « Скільки N ... якщо кожен із них ... » a un seul antécédent
               nominal au génitif pluriel, dans la question précédente. */
            char nom[64];
            if (t->nb_etapes || t->fin+1<t->n || !ir_prendre(t,"них") || !ir_est(t->mots[0].texte,"скільки") ||
                !nom_vesum(t->mots[1].texte,'m',nom)) return false;
            e->valeur=occurrence(t,ir_nom(t,nom));
        } else e->valeur=ir_mesure(t,false);
    }
    else e->valeur=mesure(t);
    if (!e->valeur) return false;
    bool temps=ir_prendre(t,durees);
    bool prix=!temps && ir_prendre(t,"коштує коштують");
    bool masse=!temps && !prix && ir_prendre(t,"важить важать");
    if (verbe && (temps || prix || masse || !ir_prendre(t,besoins))) return false;
    if (!verbe && !temps && !prix && !masse && !ir_prendre(t,"вміщує вміщують містить містять потребує потребують") &&
        !(prefixe && ir_prendre(t,"потрібно треба необхідно йде іде витрачають витрачається витрачаються виходить отримують виготовляють виробляють"))) return false;
    e->facteur=mesure(t);
    if (!e->facteur || t->i!=t->fin) return false;
    Grandeur a=t->graphe.noeuds[e->valeur].q, b=t->graphe.noeuds[e->facteur].q;
    if (a.valeur.n<=0 || b.valeur.n<=0 || ir_meme_dim(a.dim,b.dim) ||
        (a.dim.objet && a.valeur.d!=1) || (b.dim.objet && b.valeur.d!=1) ||
        (masse && !b.dim.exposant[MASSE_IR]) || (prix && !b.dim.devise) ||
        (temps && (!a.dim.objet || !b.dim.exposant[TEMPS_IR]))) return false;
    e->objet=a.dim.objet;
    ++t->nb_etapes;
    return true;
}

/* VESUM donne les lemmes, pas les liens entre noms et verbes.
   Pour une formulation nominale, l'identité des deux lemmes suffit. */
static bool meme_action(const char *v, const char *nom)
{
    static const struct { const char *verbes, *noms; } familles[]={
        {"стрибати стрибнути підстрибнути підстрибувати","стрибок підстрибування"},
        {"присідати присісти","присідання присід"},
        {"відтиснутися відтискатися віджиматися","відтискання віджимання"},
        {"підтягнутися підтягуватися","підтягування"},
        {"обернутися обертатися","оберт обертання"},
        {"плеснути плескати","оплески плеск плескання"},
        {"натиснути натискати","натискання натиск"},
        {"крокувати ступити","крок"}
    };
    for (unsigned j=0;j<sizeof familles/sizeof *familles;++j)
        if (ir_est(v,familles[j].verbes) && ir_est(nom,familles[j].noms)) return true;
    return false;
}

static RefIR action(RecitIR *t)
{
    if (ir_prendre(t,execution)) return ir_mesure(t,false);
    char v[64];
    if (!nom_vesum(ir_mot(t),'v',v)) return 0;
    ++t->i;
    unsigned objet=0;
    for (unsigned i=1;i<=t->nb_noms;++i) {
        if (strcmp(v,t->noms[i]) && !meme_action(v,t->noms[i])) continue;
        if (objet) return 0;
        objet=i;
    }
    return occurrence(t,objet);
}

/* Le graphe exprime le coût d'une unité dans la dimension disponible.
   Les deux inégalités bornent le résultat, même s'il vaut zéro. */
static RefIR lots(RecitIR *t, RefIR disponible, RefIR unite, bool plafond, bool reliquat)
{
    RegistreIR *g=&t->graphe;
    Dim d=g->noeuds[disponible].q.dim;
    RefIR cout=ir_propager(t,unite,d);
    if (!cout) return 0;
    RefIR zero=ir_nombre(g,(Grandeur){rat(0,1),d});
    RefIR un=ir_constante(g,rat(1,1));
    RefIR n=ir_lots(g,disponible,cout,zero,un,plafond);
    return reliquat?ir_calcul(g,disponible,'-',ir_calcul(g,n,'*',cout)):n;
}

static RefIR reste(RecitIR *t, RefIR total, RefIR unite)
{
    if (t->nb_etapes!=1) return 0;
    RegistreIR *g=&t->graphe;
    const EtapeIR *e=t->etapes;
    RefIR objet=e->valeur, cout=e->facteur;
    if (!ir_meme_dim(g->noeuds[total].q.dim,g->noeuds[cout].q.dim)) {
        objet=e->facteur;
        cout=e->valeur;
    }
    Grandeur piece=g->noeuds[objet].q;
    if (!piece.dim.objet || !ir_meme_dim(g->noeuds[total].q.dim,g->noeuds[cout].q.dim)) return 0;
    RefIR une=occurrence(t,piece.dim.objet);
    if (!une) return 0;
    RefIR solde=lots(t,total,une,false,true);
    return ir_convertir(g,solde,unite);
}

/* Un budget et un objectif explicites permettent aussi de décider
   la faisabilité et de mesurer le manque ou le solde de l'opération. */
static RefIR bilan(RecitIR *t, EtapeIR *e, bool decision, bool manque)
{
    RegistreIR *g=&t->graphe;
    RefIR budget=0, objectif=0;
    if (decision) {
        if (!ir_prendre(t,"вистачить достатньо")) return 0;
        budget=mesure(t);
        if (!ir_prendre(t,"для на")) return 0;
        objectif=mesure(t);
    } else {
        objectif=mesure(t);
        if (!ir_prendre(t,"за з із на")) return 0;
        budget=mesure(t);
    }
    if (!budget || !objectif || t->i!=t->fin) return 0;
    Grandeur a=g->noeuds[budget].q, b=g->noeuds[objectif].q;
    if (ir_meme_dim(a.dim,b.dim) || a.valeur.n<0 || b.valeur.n<0 ||
        (a.dim.objet && a.valeur.d!=1) || (b.dim.objet && b.valeur.d!=1)) return 0;
    RefIR requis=ir_propager(t,objectif,a.dim);
    if (!requis) return 0;
    RefIR difference=ir_calcul(g,budget,'-',requis);
    if (!difference) return 0;
    bool assez=g->noeuds[difference].q.valeur.n>=0;
    if (!(assez?ir_controle(g,requis,'L',budget):ir_controle(g,budget,'<',requis))) return 0;
    e->valeur=budget;
    if (decision) {
        e->action="suffisant";
        e->facteur=requis;
        g->disponible=budget;
        g->requis=requis;
        return ir_constante(g,rat(assez,1));
    }
    e->action=manque?"manque":"solde";
    if (manque) {
        if (assez) return ir_meme_dim(a.dim,g->noeuds[e->facteur].q.dim)?ir_constante(g,rat(0,1)):0;
        difference=ir_calcul(g,requis,'-',budget);
    } else if (!assez) return 0;
    return ir_convertir(g,difference,e->facteur);
}

static bool question(RecitIR *t)
{
    RegistreIR *g=&t->graphe;
    EtapeIR *e=&t->etapes[t->nb_etapes];
    e->ancre=g->ancre;
    if (ir_prendre(t,"чи")) {
        e->resultat=t->cible=bilan(t,e,true,false);
        ++t->nb_etapes;
        return t->cible && !g->erreur;
    }
    if (ir_prendre(t,"за протягом")) {
        e->valeur=mesure(t);
        if (!e->valeur) return false;
    }
    if (!ir_prendre(t,"скільки")) return false;
    bool maximum=possibilite(t);
    bool minimum=!maximum && ir_prendre(t,"щонайменше мінімум");
    /* « можна стрибнути разів » et « можна разів стрибнути ». */
    if (maximum && t->i+1<t->fin && ir_est(t->mots[t->i+1].texte,"разів раз")) {
        e->facteur=action(t);
        if (!e->facteur) return false;
    }
    bool fois=ir_prendre(t,"разів раз");
    if (fois && minimum) return false;
    if (fois && !e->valeur && ir_prendre(t,"за протягом")) {
        e->valeur=mesure(t);
        if (!e->valeur) return false;
    }
    if (fois && !maximum) maximum=possibilite(t);
    bool avant=!fois && maximum && ir_prendre(t,execution);
    if (!fois && ir_prendre(t,"часу")) {
        /* Sans unité demandée, garder celle de la durée déclarée. */
        if (t->nb_etapes!=1) return false;
        const CalculIR *d=&g->noeuds[t->etapes[0].facteur];
        if (!d->q.dim.exposant[TEMPS_IR]) return false;
        e->facteur=d->op=='*'?d->b:t->etapes[0].facteur;
    } else if (!e->facteur) e->facteur=fois?action(t):ir_mesure(t,false);
    if (!e->facteur) return false;
    if (!maximum && !minimum) maximum=possibilite(t);
    bool solde=!maximum && !minimum && ir_prendre(t,"залишиться лишиться");
    bool manque=!maximum && !minimum && !solde && ir_prendre(t,"бракує забракне");
    if (e->valeur && (solde || manque)) return false;
    if ((solde && ir_prendre(t,"після")) || (manque && ir_prendre(t,"на для"))) {
        e->resultat=t->cible=bilan(t,e,false,manque);
        ++t->nb_etapes;
        return t->cible && !g->erreur;
    }
    if (manque) return false;
    bool exact=!maximum && !minimum && !solde && ir_prendre(t,durees);
    bool requis=!maximum && !solde && !exact && ir_prendre(t,besoins);
    if (!avant && !fois && !solde && !exact && !ir_prendre(t,execution))
        ir_prendre(t,"купити придбати виготовити отримати нарізати вирізати наповнити зібрати прочитати спекти приготувати");
    if (!e->valeur) {
        if (!exact && !ir_prendre(t,"за на для з із зі протягом")) return false;
        e->valeur=mesure(t);
    }
    if (!e->valeur || t->i!=t->fin) return false;
    Grandeur donnee=g->noeuds[e->valeur].q, cible=g->noeuds[e->facteur].q;
    if (donnee.valeur.n<0 || (donnee.dim.objet && donnee.valeur.d!=1)) return false;
    if (fois && (!cible.dim.objet || !donnee.dim.exposant[TEMPS_IR])) return false;
    if (cible.dim.objet && donnee.dim.exposant[TEMPS_IR] && !minimum && !requis)
        maximum=true;
    if (solde) {
        e->action="reste";
        e->resultat=reste(t,e->valeur,e->facteur);
    } else {
        if (ir_meme_dim(donnee.dim,cible.dim) || (exact && !cible.dim.exposant[TEMPS_IR])) return false;
        e->objet=cible.dim.objet;
        if (cible.dim.objet && (maximum || minimum || requis)) {
            e->action=maximum?"capacite":"minimum";
            e->resultat=lots(t,e->valeur,e->facteur,!maximum,false);
        } else {
            if (minimum) return false;
            e->action="proportionFinale";
            RefIR y=ir_propager(t,e->valeur,cible.dim);
            if (!y || (cible.dim.objet && g->noeuds[y].q.valeur.d!=1)) return false;
            e->resultat=ir_convertir(g,y,e->facteur);
        }
    }
    t->cible=e->resultat;
    ++t->nb_etapes;
    return t->cible && !g->erreur;
}

/* Séparer la question et ses prémisses sans supprimer de qualificatif.
   Une proposition non consommée ou un lien déconnecté interdit le calcul. */
bool ir_repetitions(RecitIR *t)
{
    unsigned fin=t->n;
    if (fin && ir_est(t->mots[fin-1].texte,"? . !")) --fin;
    if (fin<4) return false;
    unsigned debut=0, q=0, limite=fin, fin_question=fin;
    bool avant=ir_est(t->mots[0].texte,"скільки чи");
    if (ir_est(t->mots[0].texte,"за протягом")) {
        for (unsigned i=1;i<fin && !ir_est(t->mots[i].texte,". , ; ?");++i)
            if (ir_est(t->mots[i].texte,"скільки")) { avant=true; break; }
    }
    if (avant) {
        while (debut<fin && !ir_est(t->mots[debut].texte,"якщо ?")) ++debut;
        if (debut==fin) return false;
        fin_question=debut++;
        if (fin_question && ir_est(t->mots[fin_question-1].texte,",")) --fin_question;
    } else {
        if (ir_est(t->mots[0].texte,"якщо")) ++debut;
        while (q<fin && !ir_est(t->mots[q].texte,"скільки чи")) ++q;
        if (q==fin || !q) return false;
        limite=q;
        if (debut && ir_est(t->mots[limite-1].texte,"то")) --limite;
        if (limite && ir_est(t->mots[limite-1].texte,". , ;")) --limite;
    }
    while (debut<limite) {
        unsigned i=debut;
        if (ir_est(t->mots[debut].texte,"щоб аби") && i+2<limite && ir_est(t->mots[i+2].texte,","))
            i+=3;
        while (i<limite && !ir_est(t->mots[i].texte,". ; ,")) ++i;
        if (!segment(t,debut,i) || !fait(t)) return false;
        debut=i+1;
    }
    return t->nb_etapes && segment(t,q,fin_question) && question(t);
}

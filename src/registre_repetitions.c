/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include "numeraux.h"
#include <string.h>
#include <wchar.h>
#include <wctype.h>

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

/* L'action nommée dans « щоб V un objet » est une liaison locale.
   Son identité est vérifiée à la question, quel que soit le domaine. */
typedef struct {
    DemandeIR demande;
    char verbe[64];
    unsigned produit;
    const char *terme;
    bool confirmer;
} Lecture;

/* Pour une graphie absente, ne retenir la variante après voyelle que
   si VESUM lui attribue effectivement le rôle verbal demandé. */
static bool predicat(const char *mot, char role, char lemme[64])
{
    if (nom_vesum(mot,role,lemme)) return true;
    const char *oe=strstr(mot,"ое");
    if (!oe || strstr(oe+strlen("ое"),"ое") || nom_vesum(mot,'h',NULL)) return false;
    char variante[64];
    if (strlen(mot)>=sizeof variante) return false;
    strcpy(variante,mot);
    memcpy(variante+(oe-mot),"оє",strlen("оє"));
    return nom_vesum(variante,role,lemme);
}

static bool lier(Lecture *l, unsigned produit, const char *verbe)
{
    if (!produit || (l->produit && (produit!=l->produit || strcmp(verbe,l->verbe)))) return false;
    strcpy(l->verbe,verbe);
    l->produit=produit;
    return true;
}

static bool bornes(RecitIR *t, DemandeIR *d)
{
    if (d->n) return false;
    do {
        if (d->n>=IR_PHRASES) return false;
        RefIR x=mesure(t);
        if (!x) return false;
        d->bornes[d->n++]=x;
    } while (ir_prendre(t,"і та й ,"));
    return true;
}

/* Dans « За T V-pluriel N X. Скільки X можна V за T ? », la réponse
   ne dépend pas du choix d'un lemme pour X. Le symbole reste local à
   cet unique rapport. La même forme et le même prédicat sont exigés. */
static RefIR production(RecitIR *t, Lecture *l)
{
    const char *mot=t->mots[t->fin-1].texte;
    LectureMot lectures[MAX_LECTURES];
    if (t->nb_etapes || t->i+1>=t->fin || ir_unite(mot).valeur.d ||
        (!nom_vesum(mot,'c',NULL) && lectures_vesum(mot,lectures))) return mesure(t);
    mbstate_t etat={0};
    wchar_t lettre;
    size_t taille=mbrtowc(&lettre,mot,strlen(mot),&etat);
    if (!taille || taille>strlen(mot) || !iswalpha((wint_t)lettre)) return 0;
    RefIR n=ir_lire_nombre(t);
    if (!n || t->i+1!=t->fin) return 0;
    Rat x=t->graphe.noeuds[n].q.valeur;
    if (x.n<=0 || x.d!=1 || accord_nombre((uint64_t)x.n)!='m') return 0;
    l->terme=mot;
    AncreIR avant=t->graphe.ancre;
    t->graphe.ancre=t->mots[t->i++].ancre;
    RefIR unite=occurrence(t,ir_nom(t,mot));
    t->graphe.ancre=avant;
    return ir_calcul(&t->graphe,n,'*',unite);
}

static bool fait(RecitIR *t, Lecture *l)
{
    bool personnel=ir_prendre(t,"у в");
    if (personnel && !ir_prendre(t,"нас мене")) return false;
    if (personnel?ir_prendre(t,"є"):ir_prendre(t,"є маю маємо доступно залишилося"))
        return bornes(t,&l->demande) && t->i==t->fin;
    if (personnel) return false;
    RefIR source=0;
    bool verbe=ir_prendre(t,"щоб аби");
    bool intervalle=!verbe && ir_prendre(t,"за");
    bool prefixe=intervalle || (!verbe && ir_prendre(t,"на для з із"));
    if (verbe) {
        char v[64];
        if (!predicat(ir_mot(t),'v',v)) return false;
        ++t->i;
        if (ir_est(ir_mot(t),",") || ir_est(ir_mot(t),besoins))
            source=occurrence(t,ir_nom(t,v));
        else {
            source=mesure(t);
            if (!lier(l,t->graphe.noeuds[source].q.dim.objet,v)) return false;
        }
        ir_prendre(t,",");
    } else if (ir_prendre(t,"кожен кожна кожне кожну кожний")) {
        if (ir_prendre(t,"із з")) {
            char nom[64];
            if (t->nb_etapes || t->fin+1<t->n || !ir_prendre(t,"них") || !ir_est(t->mots[0].texte,"скільки") ||
                !nom_vesum(t->mots[1].texte,'m',nom)) return false;
            source=occurrence(t,ir_nom(t,nom));
        } else source=ir_mesure(t,false);
    } else source=mesure(t);
    if (!source) return false;
    bool temps=ir_prendre(t,durees);
    bool prix=!temps && ir_prendre(t,"коштує коштують");
    bool masse=!temps && !prix && ir_prendre(t,"важить важать");
    Grandeur a=t->graphe.noeuds[source].q;
    char cadence[64]={0};
    if (verbe && (temps || prix || masse || !ir_prendre(t,besoins))) return false;
    if (!verbe && !temps && !prix && !masse && !ir_prendre(t,"вміщує вміщують містить містять потребує потребують =") &&
        !(prefixe && ir_prendre(t,"потрібно треба необхідно йде іде витрачають витрачається витрачаються виходить отримують виготовляють виробляють"))) {
        /* Pour un prédicat libre, exiger la même action dans la question. */
        if (!intervalle || !a.dim.exposant[TEMPS_IR] || !predicat(ir_mot(t),'y',cadence)) return false;
        ++t->i;
    }
    if (a.valeur.n<=0 || (a.dim.objet && a.valeur.d!=1)) return false;
    unsigned premier=t->nb_etapes;
    do {
        if (t->nb_etapes>=IR_PHRASES-1) return false;
        RefIR facteur=*cadence?production(t,l):mesure(t);
        if (!facteur) return false;
        Grandeur b=t->graphe.noeuds[facteur].q;
        if (*cadence) {
            if (!lier(l,b.dim.objet,cadence)) return false;
            l->confirmer=true;
        }
        for (unsigned i=premier;i<t->nb_etapes;++i)
            if (ir_meme_dim(b.dim,t->graphe.noeuds[t->etapes[i].facteur].q.dim)) return false;
        if (b.valeur.n<=0 || ir_meme_dim(a.dim,b.dim) || (b.dim.objet && b.valeur.d!=1) ||
            (masse && !b.dim.exposant[MASSE_IR]) || (prix && !b.dim.devise) ||
            (temps && (!a.dim.objet || !b.dim.exposant[TEMPS_IR]))) return false;
        t->etapes[t->nb_etapes++]=(EtapeIR){.ancre=t->graphe.ancre,.action=l->terme?"cadenceLocale":"proportion",
            .valeur=source,.facteur=facteur,.objet=a.dim.objet};
    } while (ir_prendre(t,"і та й ,"));
    return t->i==t->fin;
}

/* VESUM donne les lemmes, pas les liens entre noms et verbes.
   Pour une formulation nominale, l'identité des deux lemmes suffit. */
static bool meme_action(const char *v, const char *nom)
{
    /* Dérivation régulière entre deux lemmes déjà attestés par VESUM.
       Un radical commun seul ne suffit pas. */
    size_t n=strlen(v), fin=strlen("ати");
    if (n>fin && ir_est(v+n-fin,"ати яти")) {
        size_t radical=n-strlen("ти");
        if (!strncmp(v,nom,radical) && !strcmp(nom+radical,"ння")) return true;
    }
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
    if (!predicat(ir_mot(t),'v',v)) return 0;
    ++t->i;
    unsigned objet=0;
    for (unsigned i=1;i<=t->nb_noms;++i) {
        if (strcmp(v,t->noms[i]) && !meme_action(v,t->noms[i])) continue;
        if (objet) return 0;
        objet=i;
    }
    return occurrence(t,objet);
}

static bool operation(RecitIR *t, Lecture *l, unsigned objet)
{
    if (l->produit && objet==l->produit) {
        char v[64];
        if (!predicat(ir_mot(t),'v',v)) return true;
        if (strcmp(v,l->verbe)) return false;
        ++t->i;
        l->confirmer=false;
    } else if (!ir_prendre(t,execution)) {
        ir_prendre(t,"купити придбати виготовити отримати нарізати вирізати наповнити зібрати прочитати спекти приготувати");
    }
    return true;
}

static bool objectif(RecitIR *t, Lecture *l)
{
    DemandeIR *d=&l->demande;
    d->objectif=mesure(t);
    if (!d->objectif || l->confirmer || l->terme) return false;
    if (!d->n && !(ir_prendre(t,"за з із на") && bornes(t,d))) return false;
    return t->i==t->fin && ir_ressources(t,d);
}

static bool decision(RecitIR *t, Lecture *l)
{
    DemandeIR *d=&l->demande;
    d->but=SUFFISANT_IR;
    if (ir_prendre(t,"вистачить достатньо")) {
        if (!d->n && !bornes(t,d)) return false;
        if (!ir_prendre(t,"для на")) return false;
    } else if (!possibilite(t) || !operation(t,l,l->produit)) return false;
    return objectif(t,l);
}

static bool question(RecitIR *t, Lecture *l)
{
    RegistreIR *g=&t->graphe;
    DemandeIR *d=&l->demande;
    if (ir_prendre(t,"чи")) return decision(t,l);
    if (ir_prendre(t,"за протягом") && !bornes(t,d)) return false;
    if (!ir_prendre(t,"скільки")) return false;
    bool maximum=possibilite(t);
    bool minimum=!maximum && ir_prendre(t,"щонайменше мінімум");
    if (maximum && t->i+1<t->fin && ir_est(t->mots[t->i+1].texte,"разів раз")) {
        d->unite=action(t);
        if (!d->unite) return false;
    }
    bool fois=ir_prendre(t,"разів раз");
    if (fois && minimum) return false;
    if (fois && ir_prendre(t,"за протягом") && !bornes(t,d)) return false;
    if (fois && !maximum) maximum=possibilite(t);
    bool avant=!fois && maximum && !l->produit && ir_prendre(t,execution);
    if (l->terme) {
        if (fois || t->nb_etapes!=1 || strcmp(ir_mot(t),l->terme)) return false;
        ++t->i;
        d->unite=occurrence(t,l->produit);
    } else if (!fois && ir_prendre(t,"часу")) {
        /* Sans unité demandée, garder celle de l'unique durée déclarée. */
        for (unsigned i=0;i<t->nb_etapes;++i) {
            RefIR x=t->etapes[i].facteur;
            const CalculIR *val=&g->noeuds[x];
            if (!val->q.dim.exposant[TEMPS_IR]) continue;
            if (d->unite) return false;
            d->unite=val->op=='*'?val->b:x;
        }
    } else if (!d->unite) d->unite=fois?action(t):ir_mesure(t,false);
    if (!d->unite) return false;
    Dim cible=g->noeuds[d->unite].q.dim;
    if (!maximum && !minimum) maximum=possibilite(t);
    bool solde=!maximum && !minimum && ir_prendre(t,"залишиться лишиться");
    bool manque=!maximum && !minimum && !solde && ir_prendre(t,"бракує забракне");
    if ((solde && ir_prendre(t,"після")) || (manque && ir_prendre(t,"на для"))) {
        d->but=manque?MANQUE_IR:SOLDE_IR;
        return objectif(t,l);
    }
    if (manque) return false;
    bool exact=!maximum && !minimum && !solde && ir_prendre(t,durees);
    bool requis=!maximum && !solde && !exact && ir_prendre(t,besoins);
    if (!avant && !fois && !solde && !exact && !operation(t,l,cible.objet)) return false;
    if (!d->n) {
        if (!exact && !ir_prendre(t,"за на для з із зі протягом")) return false;
        if (!bornes(t,d)) return false;
    }
    if (t->i!=t->fin || l->confirmer || (exact && !cible.exposant[TEMPS_IR])) return false;
    if (fois && !cible.objet) return false;
    if (solde) d->but=RESTE_IR;
    else if (minimum || (requis && (cible.objet || d->n>1))) d->but=MINIMUM_IR;
    else if (maximum || fois || (cible.objet && (d->n>1 || g->noeuds[d->bornes[0]].q.dim.exposant[TEMPS_IR]))) d->but=MAXIMUM_IR;
    else d->but=EXACT_IR;
    return ir_ressources(t,d);
}

static bool faits(RecitIR *t, Lecture *l, unsigned debut, unsigned limite)
{
    if (debut>=limite) return false;
    while (debut<limite) {
        unsigned i=debut;
        while (i<limite && !ir_est(t->mots[i].texte,". ;")) {
            if (ir_est(t->mots[i].texte,",")) {
                if (i+1>=limite) return false;
                const char *mot=t->mots[i+1].texte;
                if (ir_est(mot,besoins) && ir_est(t->mots[debut].texte,"щоб аби")) { ++i; continue; }
                if (*mot<'0' || *mot>'9') break;
            }
            ++i;
        }
        if (!segment(t,debut,i) || !fait(t,l)) return false;
        debut=i+1;
    }
    return true;
}

/* La question peut séparer des prémisses. Consommer chaque segment
   exactement une fois avant de choisir le calcul. */
bool ir_repetitions(RecitIR *t)
{
    unsigned fin=t->n;
    if (fin && ir_est(t->mots[fin-1].texte,"? . !")) --fin;
    if (fin<4) return false;
    Lecture l={0};
    unsigned q=0, fin_question=fin;
    bool avant=ir_est(t->mots[0].texte,"скільки чи");
    if (ir_est(t->mots[0].texte,"за протягом")) {
        for (unsigned i=1;i<fin && !ir_est(t->mots[i].texte,". , ; ?");++i)
            if (ir_est(t->mots[i].texte,"скільки")) { avant=true; break; }
    }
    if (!avant) {
        unsigned debut=ir_est(t->mots[0].texte,"якщо")?1:0;
        while (q<fin && !ir_est(t->mots[q].texte,"скільки чи")) ++q;
        if (q==fin || !q) return false;
        unsigned limite=q;
        if (debut && ir_est(t->mots[limite-1].texte,"то")) --limite;
        if (limite && ir_est(t->mots[limite-1].texte,". , ;")) --limite;
        if (!faits(t,&l,debut,limite)) return false;
    }
    for (unsigned i=q;i<fin;++i) {
        if (!ir_est(t->mots[i].texte,"якщо ?")) continue;
        fin_question=i;
        if (i>q && ir_est(t->mots[i-1].texte,",")) --fin_question;
        if (!faits(t,&l,i+1,fin)) return false;
        break;
    }
    return t->nb_etapes && segment(t,q,fin_question) && question(t,&l);
}

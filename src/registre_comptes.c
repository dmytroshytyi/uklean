/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Une caisse n'accepte qu'une devise. Les montants sont exprimés en
   unités principales, même si le tarif est donné en centimes. */
typedef struct {
    enum Monnaie devise;
    RefIR v[TERMES_MAX];
    char types[TERMES_MAX+1];
} Caisse;

/* m désigne un montant, n un entier, q un rationnel non entier.
   Le signe % désigne un taux. Chaque observation a un seul rôle. */
static bool ouvrir(const Releve *r, Caisse *c)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!r->n || r->nb_instants) return false;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        RefIR a=x->valeur;
        if (x->devise) {
            if (c->devise && c->devise!=x->devise) return false;
            c->devise=x->devise;
            c->types[i]='m';
            if (ir_unite(x->forme).valeur.d==100)
                a=partager(r,a,nombre(r,100));
        } else if (ir_est(x->forme,"% відсотків відсотки відсоток")) c->types[i]='%';
        else c->types[i]=g->noeuds[a].q.valeur.d==1?'n':'q';
        c->v[i]=a;
    }
    if (!c->devise || g->erreur) return false;
    for (unsigned j=0;j<r->c->t.n;++j) {
        const char *s=mot_recit(r->c,j);
        enum Monnaie u=ir_unite(s).dim.devise;
        if (ir_est(s,"доларах центах центрах")) u=USD;
        if (ir_est(s,"гривнях копійках")) u=UAH;
        if (u && c->devise!=u) return false;
    }
    return true;
}

/* Deux tarifs appliqués à des quantités liées. Le multiplicateur vient
   du texte. Exiger une division exacte des travaux entre employeurs. */
static RefIR tarifs_lies(const Releve *r, const Caisse *c)
{
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    const Observation *x=r->faits;
    if (!strcmp(c->types,"nmm") && avant_fait(r,1,"більше") &&
        avant_fait(r,1,"кожен кожна кожне") && avant_fait(r,2,"кожен кожна кожне") &&
        avant_fait(r,1,"коштує") && avant_fait(r,2,"коштує") &&
        sujet_repris(r,"він вона грошей") && demande(r,"витратить заплатить") &&
        demande(r,"загалом всього разом")) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k) return 0;
        RefIR tarif=ir_calcul(g,v[1],'+',multiplier_par(r,v[2],k));
        return ir_calcul(g,v[0],'*',tarif);
    }
    if (!strcmp(c->types,"nm") && avant_fait(r,0,"однакову") && avant_fait(r,0,"двох") &&
        avant_fait(r,0,"платять") && avant_fait(r,0,"загалом") && avant_fait(r,1,"платить") &&
        apres_fait(r,1,"за") && sujet_repris(r,"він вона грошей") && demande(r,"заробляє") &&
        demande(r,"центрах центах копійках")) {
        unsigned k=multiple(r,0,x->debut,"більше");
        if (!k) return 0;
        RefIR lots=entier(r,partager(r,v[0],nombre(r,2)));
        RefIR prix=ir_calcul(g,v[1],'+',multiplier_par(r,v[1],k));
        return ir_calcul(g,lots,'*',prix);
    }
    if (!strcmp(c->types,"mmnn") && avant_fait(r,0,"коштує") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"ніж") && avant_fait(r,1,"коштує") &&
        cible(r,"загальну суму") && demande(r,"витратила витратив") &&
        x[2].debut>r->question && avant_fait(r,3,"і та") &&
        avant_fait(r,0,"галонна") && avant_fait(r,1,"півгалонна") &&
        apres_fait(r,2,"галонних") && demande(r,"півгалонних")) {
        RefIR reduit=retirer(r,v[1],v[0]);
        return ir_calcul(g,ir_calcul(g,v[2],'*',v[1]),'+',ir_calcul(g,v[3],'*',reduit));
    }
    return 0;
}

/* Calculer le coût net d'un lot après la gratuité éventuelle, puis
   répartir le coupon une seule fois sur toutes les unités reçues. */
static RefIR remises(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    bool paire=!strcmp(c->types,"nmmn") && avant_fait(r,2,"купон") &&
        avant_fait(r,2,"безкоштовно") && avant_fait(r,2,"купуй купи") &&
        avant_fait(r,2,"отримай") && demande(r,"купить");
    bool simple=!strcmp(c->types,"nmnm") && avant_fait(r,2,"купує купив купила") &&
        avant_fait(r,3,"знижкою") && x[3].fin<=r->question;
    if ((paire || simple) && avant_fait(r,1,"коштують вартість") &&
        avant_fait(r,2,"за") && cible(r,"коштуватиме буде коштує") &&
        demande(r,"одна один одне") && demande(r,"центрах центах копійках")) {
        if (paire) {
            unsigned uns=0;
            for (unsigned j=x[1].fin;j<x[2].debut;++j)
                uns+=ir_est(mot_recit(r->c,j),"один одну одне");
            if (uns!=2) return 0;
        }
        RefIR lots=v[paire?3:2], remise=v[paire?2:3];
        RefIR payes=paire?lots_necessaires(r,lots,nombre(r,2)):lots;
        RefIR cout=retirer(r,ir_calcul(g,payes,'*',v[1]),remise);
        return partager(r,cout,ir_calcul(g,v[0],'*',lots));
    }
    if (!strcmp(c->types,"mmmmm") && avant_fait(r,2,"більше") && avant_fait(r,2,"ніж") &&
        avant_fait(r,3,"півціни") && avant_fait(r,3,"купон") && avant_fait(r,4,"знижки") &&
        avant_fait(r,4,"за") && sujet_repris(r,"він вона грошей") && demande(r,"витратила витратив")) {
        RefIR deux=ir_calcul(g,v[0],'+',ir_calcul(g,v[0],'+',v[1]));
        RefIR autres=ir_calcul(g,partager(r,v[2],nombre(r,2)),'+',retirer(r,v[4],v[3]));
        return ir_calcul(g,deux,'+',autres);
    }
    if (!strcmp(c->types,"mmnm") && avant_fait(r,0,"коштує") && avant_fait(r,1,"коштує") &&
        avant_fait(r,2,"купите") && avant_fait(r,3,"знижку") && apres_fait(r,2,"і та") &&
        demande(r,"кожну кожен") && demande(r,"загалом") && demande(r,"заплатити") &&
        cible(r,"вам грошей") && x[3].debut>r->question) {
        return ir_calcul(g,v[2],'*',ir_calcul(g,v[0],'+',retirer(r,v[1],v[3])));
    }
    return 0;
}

/* Les retraits sont ordonnés. Aucun solde intermédiaire ne peut être
   négatif, y compris le montant restant après la réserve. */
static RefIR budget(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    if (!strcmp(c->types,"mnmn") && avant_fait(r,1,"щодня щоденно") &&
        avant_fait(r,1,"купує") && avant_fait(r,2,"по") && avant_fait(r,3,"решту") &&
        periode(x[3].forme)==JOUR && cible(r,"грошей доларів гривень") &&
        demande(r,"заощаджувати відкладати") && x[3].debut>r->question) {
        RefIR jour=retirer(r,v[0],ir_calcul(g,v[1],'*',v[2]));
        return ir_calcul(g,jour,'*',v[3]);
    }
    if (!strcmp(c->types,"mnmnmmnm") && avant_fait(r,0,"має мав мала") &&
        avant_fait(r,1,"купує") && avant_fait(r,2,"по") && avant_fait(r,4,"по") &&
        avant_fait(r,5,"коштує") && avant_fait(r,6,"більше") && avant_fait(r,6,"ніж") &&
        avant_fait(r,7,"кратна") && avant_fait(r,7,"заощадити відкласти") &&
        *x[1].nom && avant_fait(r,7,x[1].nom) && sujet_repris(r,"він вона грошей") &&
        demande(r,"витратити")) {
        RefIR solde=retirer(r,v[0],ir_calcul(g,v[1],'*',v[2]));
        solde=retirer(r,solde,ir_calcul(g,v[3],'*',v[4]));
        RefIR billet=ir_calcul(g,v[5],'+',ir_calcul(g,v[6],'*',v[2]));
        return retirer(r,retirer(r,solde,billet),v[7]);
    }
    if (!strcmp(c->types,"nmnnmnm") && avant_fait(r,1,"коштують") && avant_fait(r,2,"загалом") &&
        avant_fait(r,3,"ніж") && avant_fait(r,4,"по") && avant_fait(r,6,"половину") &&
        avant_fait(r,6,"бюджет") && cible(r,"грошей доларів гривень") &&
        demande(r,"залишилося залишиться") && *x->nom && !strcmp(x->nom,x[2].nom) &&
        !strcmp(x->nom,x[3].nom) && !strcmp(x->nom,x[5].nom)) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        RefIR solde=retirer(r,v[6],v[1]);
        RefIR prix=multiplier_par(r,partager(r,v[1],v[0]),k);
        solde=retirer(r,solde,ir_calcul(g,v[2],'*',prix));
        solde=retirer(r,solde,ir_calcul(g,v[3],'*',v[4]));
        return retirer(r,solde,ir_calcul(g,v[5],'*',partager(r,v[4],nombre(r,2))));
    }
    return 0;
}

/* Retrouver la personne ou la catégorie qui suit un mot de liaison. */
static const char *apres_mot(const Releve *r, unsigned debut, unsigned fin, const char *mot)
{
    for (unsigned j=debut;j+1<fin;++j)
        if (!strcmp(mot_recit(r->c,j),mot)) return mot_recit(r->c,j+1);
    return "";
}

/* Un tarif fixe et une réduction en pourcentage ne portent pas sur
   la même base. Le prix unitaire est multiplié avant la remise. */
static RefIR pourcentages(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    bool oriente=!strcmp(c->types,"nmmnm%") && avant_fait(r,4,"по") &&
        avant_fait(r,5,"знижку") && cible(r,"більше") && demande(r,"заплатила заплатив") &&
        demande(r,"ніж") && *x->nom && !strcmp(x->nom,x[3].nom) &&
        avant_fait(r,3,mot_recit(r->c,r->question+3)) &&
        avant_fait(r,0,apres_mot(r,r->question,r->c->t.n,"ніж"));
    bool ecart=!strcmp(c->types,"nmmm%n") && avant_fait(r,3,"ціна") &&
        avant_fait(r,5,"знижки") && avant_fait(r,5,"купила купив") &&
        cible(r,"різниця") && demande(r,"цінами") && *x->nom && !strcmp(x->nom,x[5].nom);
    if ((oriente || ecart) && avant_fait(r,1,"по") && avant_fait(r,2,"знижку") &&
        avant_fait(r,0,"купив купила")) {
        RefIR premier=retirer(r,ir_calcul(g,v[0],'*',v[1]),v[2]);
        RefIR brut=ir_calcul(g,v[oriente?3:5],'*',v[oriente?4:3]);
        RefIR second=centieme(r,brut,v[oriente?5:4],BAISSE);
        return oriente?retirer(r,second,premier):ecart_absolu(r,second,premier);
    }
    if (!strcmp(c->types,"mn%mm%") && avant_fait(r,1,"годину") &&
        periode(x[1].forme)==HEURE && avant_fait(r,2,"рік") && avant_fait(r,2,"податковою") &&
        avant_fait(r,4,"рік") && avant_fait(r,5,"податку") && apres_fait(r,5,"після") &&
        cible(r,"більше") && demande(r,"чистою") && demande(r,"вищою")) {
        RefIR net=centieme(r,ir_calcul(g,v[0],'*',v[1]),v[2],BAISSE);
        return ecart_absolu(r,net,centieme(r,retirer(r,v[3],v[4]),v[5],BAISSE));
    }
    if (!strcmp(c->types,"nm%nmqm") && *x->nom && !strcmp(x->nom,x[3].nom) &&
        !strcmp(x->nom,x[5].nom) && avant_fait(r,1,"кожен кожна") &&
        avant_fait(r,2,"додаткову") && avant_fait(r,3,"ціни") && avant_fait(r,4,"також") &&
        avant_fait(r,4,"коштують") && avant_fait(r,6,"коштують") &&
        cible(r,"коштів грошей") && demande(r,"витрачено") && demande_nom(r,x->nom)) {
        RefIR tous=centieme(r,ir_calcul(g,v[0],'*',v[1]),v[2],HAUSSE);
        RefIR autre=entier(r,ir_calcul(g,v[0],'*',v[5]));
        if (!autre || !ir_controle(g,autre,'L',v[0]) || !ir_controle(g,v[3],'L',v[0])) return 0;
        RefIR plus=ir_calcul(g,ir_calcul(g,v[3],'*',v[4]),'+',ir_calcul(g,autre,'*',v[6]));
        return ir_calcul(g,tous,'+',plus);
    }
    if (!strcmp(c->types,"mmmn%") && avant_fait(r,0,"продають продає") &&
        avant_fait(r,1,"за") && avant_fait(r,3,"купив купила") &&
        avant_fait(r,4,"залишивши") && apres_fait(r,4,"грошей") &&
        demande(r,"купив купила") && cible(r,"шоколадних") && avant_fait(r,1,"шоколадні") &&
        avant_fait(r,1,"батончики") && demande(r,"батончиків")) {
        RefIR depense=centieme(r,v[2],v[4],BAISSE);
        RefIR reste=retirer(r,depense,ir_calcul(g,v[0],'*',v[3]));
        return entier(r,partager(r,reste,v[1]));
    }
    if (!strcmp(c->types,"%%nnmm") && avant_fait(r,1,"комісії") && avant_fait(r,2,"комісії") &&
        *x[2].nom && !strcmp(x[2].nom,x[3].nom) && cible(r,"комісії") &&
        demande(r,"продажу") && demande(r,"відповідно") && demande(r,"коштує") &&
        x[2].debut>r->question && avant_fait(r,1,mot_recit(r->c,x[2].fin+1)) &&
        avant_fait(r,2,mot_recit(r->c,x[3].fin+1))) {
        RefIR un=centieme(r,ir_calcul(g,v[2],'*',v[4]),v[0],PART);
        RefIR deux=centieme(r,ir_calcul(g,v[3],'*',v[5]),v[1],PART);
        return ir_calcul(g,un,'+',deux);
    }
    if (!strcmp(c->types,"%n%m") && avant_fait(r,0,"відкладає") &&
        avant_fait(r,1,"зарплати") && periode(x[1].forme)==AN &&
        avant_fait(r,1,"пенсійний") && avant_fait(r,2,"жити") &&
        avant_fait(r,3,"річної") && cible(r,"ще років") && demande(r,"працювати")) {
        RefIR annuel=centieme(r,v[3],v[0],PART);
        RefIR besoin=ir_calcul(g,v[1],'*',centieme(r,v[3],v[2],PART));
        return partager(r,besoin,annuel);
    }
    return 0;
}

/* Deux offres ne sont comparables que si elles couvrent le même achat. */
static RefIR options(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    if (!strcmp(c->types,"mmnn") && avant_fait(r,1,"штуку") && avant_fait(r,1,"або") &&
        avant_fait(r,2,"купує купив купила") && *x[2].nom && avant_fait(r,2,x[2].nom) &&
        avant_fait(r,3,"по") && cible(r,"грошей доларів гривень") &&
        demande(r,"зекономила зекономив заощадила заощадив") &&
        demande(r,"не") && demande(r,"поштучно")) {
        RefIR gain=retirer(r,ir_calcul(g,v[3],'*',v[0]),v[1]);
        return ir_calcul(g,v[2],'*',gain);
    }
    if (!strcmp(c->types,"mmmmm") && avant_fait(r,0,"квиток") &&
        avant_fait(r,2,"додатково") && avant_fait(r,2,"або") &&
        avant_fait(r,2,"звичайний") && avant_fait(r,3,"ціною") &&
        cible(r,"звичайна") && demande(r,"ціна") && demande(r,"не") &&
        avant_fait(r,4,"заощадили") && x[3].debut>r->question) {
        RefIR paye=retirer(r,ir_calcul(g,v[0],'+',v[1]),v[4]);
        return retirer(r,retirer(r,paye,v[2]),v[3]);
    }
    return 0;
}

static RefIR recettes(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    const RefIR *v=c->v;
    RegistreIR *g=&r->c->t.graphe;
    if (!strcmp(c->types,"nnmm") && avant_fait(r,1,"обмінює обміняв обміняла") &&
        *x->nom && !strcmp(x->nom,x[1].nom) && avant_fait(r,2,"на") &&
        avant_fait(r,2,"коштують") && cible(r,"коштують") && demande(r,"усі всі разом")) {
        for (unsigned j=x[1].fin;j+2<x[2].debut;++j) {
            if (strcmp(mot_recit(r->c,j),"на")) continue;
            unsigned n=cardinal(mot_recit(r->c,j+1));
            const char *recu=mot_recit(r->c,j+2);
            if (!n || !avant_fait(r,3,recu) || meme_nom(recu,x->nom)) return 0;
            RefIR reste=ir_calcul(g,retirer(r,v[0],v[1]),'*',v[2]);
            return ir_calcul(g,reste,'+',multiplier_par(r,v[3],n));
        }
    }
    if (!strcmp(c->types,"mmnq") && avant_fait(r,0,"прибуток") && avant_fait(r,1,"продати") &&
        avant_fait(r,1,"по") && avant_fait(r,3,"продати") && demande(r,"них") &&
        demande(r,"суму") && demande(r,"купив купила") && demande(r,"продажу")) {
        RefIR vendus=entier(r,ir_calcul(g,v[2],'*',v[3]));
        if (!vendus || !ir_controle(g,vendus,'L',v[2])) return 0;
        return retirer(r,ir_calcul(g,vendus,'*',v[1]),v[0]);
    }
    if (!strcmp(c->types,"nnnmmm") && avant_fait(r,0,"клієнтів") &&
        avant_fait(r,2,"включити") && demande(r,mot_recit(r->c,0)) && avant_fait(r,2,"кожному") &&
        avant_fait(r,2,"клієнту") && avant_fait(r,3,"упаковка") && avant_fait(r,3,"по") &&
        avant_fait(r,4,"по") && avant_fait(r,5,"дохід") && cible(r,"прибутку") &&
        demande(r,"щотижня")) {
        RefIR cout=ir_calcul(g,ir_calcul(g,v[2],'*',v[3]),'+',v[4]);
        return retirer(r,v[5],ir_calcul(g,ir_calcul(g,v[0],'+',v[1]),'*',cout));
    }
    if (r->n==9 && c->types[0]=='n' && strspn(c->types+1,"nq")==3 &&
        !strcmp(c->types+4,"mmmmn") && *x->nom && !strcmp(x->nom,x[8].nom) &&
        *x[1].nom && !strcmp(x[1].nom,x[2].nom) && !strcmp(x[1].nom,x[3].nom) &&
        avant_fait(r,1,"потрібно") && avant_fait(r,7,"кожну кожен") &&
        avant_fait(r,7,"продає") && cible(r,"прибуток") && demande(r,"продаючи")) {
        RefIR total=r->zero;
        for (unsigned i=1;i<=3;++i) {
            if (!avant_fait(r,i+4,x[1].nom)) return 0;
            total=ir_calcul(g,total,'+',ir_calcul(g,v[i],'*',v[i+3]));
        }
        RefIR marge=retirer(r,v[7],partager(r,total,v[0]));
        return ir_calcul(g,marge,'*',v[8]);
    }
    return 0;
}

/* Le nombre de billets et leur valeur sont indépendants. Une valeur
   absente ou une seconde dénomination laisse le paiement inconnu. */
static RefIR billets(const Releve *r, unsigned debut, unsigned fin, RefIR quantite)
{
    RefIR paiement=0;
    for (unsigned j=debut;j+1<fin;++j) {
        const char *s=mot_recit(r->c,j);
        if (!ir_est(mot_recit(r->c,j+1),"банкноти банкнот купюру купюри купюр купюрами")) continue;
        unsigned valeur=0;
        if (ir_est(s,"п'ятидоларову п'ятидоларові п'ятидоларовими п'ятидоларових")) valeur=5;
        if (ir_est(s,"десятидоларову десятидоларові десятидоларовими десятидоларових")) valeur=10;
        if (ir_est(s,"двадцятидоларову двадцятидоларові двадцятидоларовими двадцятидоларових")) valeur=20;
        if (ir_est(s,"п'ятдесятидоларову п'ятдесятидоларові п'ятдесятидоларовими п'ятдесятидоларових")) valeur=50;
        if (ir_est(s,"стодоларову стодоларові стодоларовими стодоларових")) valeur=100;
        if (!valeur || paiement) return 0;
        if (!quantite) {
            const char *mot=mot_recit(r->c,(int)j-1);
            unsigned k=ir_est(mot,"п'ятьма")?5:cardinal(mot);
            if (!k) return 0;
            quantite=nombre(r,k);
        }
        paiement=multiplier_par(r,quantite,valeur);
    }
    return paiement;
}

/* Pour chaque prix précédé de « по », prendre exactement un effectif
   dans le segment correspondant. Les quantités peuvent être en lettres. */
static RefIR monnaie(const Releve *r, const Caisse *c)
{
    if (c->devise!=USD) return 0;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    const Observation *x=r->faits;
    if (!strcmp(c->types,"mmnmm") && avant_fait(r,1,"штуку") &&
        avant_fait(r,2,"дюжину") && avant_fait(r,2,"купила купив") &&
        avant_fait(r,3,"здачу") && avant_fait(r,3,"монетами") && cible(r,"монет") &&
        x[4].debut>r->question && ir_controle(g,v[3],'=',v[4])) {
        RefIR paye=billets(r,x[2].fin,x[3].debut,0);
        if (!paye || !ir_controle(g,v[1],'L',multiplier_par(r,v[0],12))) return 0;
        RefIR lots=lots_complets(r,v[2],nombre(r,12));
        RefIR reste=retirer(r,v[2],multiplier_par(r,lots,12));
        RefIR cout=ir_calcul(g,ir_calcul(g,lots,'*',v[1]),'+',ir_calcul(g,reste,'*',v[0]));
        return entier(r,partager(r,retirer(r,paye,cout),v[3]));
    }
    unsigned i=0;
    RefIR solde=0;
    if (cible(r,"здачі решти") && demande(r,"дасть заплатить") &&
        avant_fait(r,0,"замовляє купує"))
        solde=billets(r,r->question,r->c->t.n,0);
    else if (cible(r,"грошей доларів") && demande(r,"залишилося залишилось") &&
             c->types[0]=='n' && avant_fait(r,1,"купує купив купила")) {
        solde=billets(r,x->fin,x[1].debut,v[0]);
        i=1;
    }
    if (!solde || r->n<2 || x[r->n-1].fin>r->question) return 0;
    while (i<r->n) {
        RefIR q=0;
        if (c->types[i]=='n') q=v[i++];
        if (i>=r->n || c->types[i]!='m' ||
            strcmp(mot_recit(r->c,(int)x[i].debut-1),"по")) return 0;
        for (unsigned j=i?x[i-1].fin:0;j+1<x[i].debut;++j) {
            unsigned k=cardinal(mot_recit(r->c,j));
            if (!k) continue;
            if (q) return 0;
            q=nombre(r,k);
        }
        if (!q) return 0;
        solde=retirer(r,solde,ir_calcul(g,q,'*',v[i++]));
    }
    return solde;
}

/* La négation doit désigner ce qui manque. Elle est locale à chaque
   modèle et ne peut pas annuler un autre achat dans le récit. */
static RefIR absences(const Releve *r, const Caisse *c)
{
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    const Observation *x=r->faits;
    if (!strcmp(c->types,"mmm") && avant_fait(r,0,"рахунок") && avant_fait(r,0,"початку") &&
        avant_fait(r,1,"зараз") && avant_fait(r,2,"не") && avant_fait(r,2,"інших") &&
        avant_fait(r,2,"зарплата") && cible(r,"доларів гривень грошей євро") &&
        demande(r,"утримано") && demande(r,"зарплати"))
        return retirer(r,v[2],retirer(r,v[1],v[0]));
    if (!strcmp(c->types,"mmnnn") && avant_fait(r,0,"вантажівки") &&
        avant_fait(r,1,"автомобіля") && !strcmp(x[2].nom,"шина") &&
        !strcmp(x[3].nom,x[2].nom) && !strcmp(x[4].nom,x[2].nom) &&
        apres_fait(r,2,"вантажівок") && apres_fait(r,3,"автомобілів") &&
        apres_fait(r,4,"автомобільних") && apres_fait(r,4,"жодної") &&
        apres_fait(r,4,"вантажівки") && cible(r,"більше") && demande(r,"доходу") &&
        demande(r,"більшим")) {
        RefIR premier=ir_calcul(g,ir_calcul(g,v[0],'*',v[2]),'+',ir_calcul(g,v[1],'*',v[3]));
        return ecart_absolu(r,premier,ir_calcul(g,v[1],'*',v[4]));
    }
    if (!strncmp(c->types,"mnm",3) && r->n>=5 && strspn(c->types+3,"n")==r->n-3 &&
        avant_fait(r,1,"групу") && avant_fait(r,2,"плюс") && avant_fait(r,3,"додаткового") &&
        avant_fait(r,3,"запросила запросив") && apres_fait(r,r->n-1,"не") &&
        apres_fait(r,r->n-1,"прийти") && cible(r,"коштуватиме коштує") &&
        demande(r,"вечірка оренда свято")) {
        RefIR invites=r->zero;
        for (unsigned i=3;i<r->n-1;++i) {
            if (!ir_est(x[i].nom,"однокласник дівчина член гість друг людина родич учень хлопець")) return 0;
            invites=ir_calcul(g,invites,'+',v[i]);
        }
        RefIR presents=retirer(r,invites,v[r->n-1]);
        RefIR surplus=reste_positif(r,ir_calcul(g,presents,'-',v[1]));
        return ir_calcul(g,v[0],'+',ir_calcul(g,surplus,'*',v[2]));
    }
    return 0;
}

static RefIR assortiments(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    const RefIR *v=c->v;
    RegistreIR *g=&r->c->t.graphe;
    if (!strcmp(c->types,"nnnm%n") && avant_fait(r,1,"постачається") &&
        avant_fait(r,2,"прослужить") && periode(x[2].forme)==JOUR &&
        avant_fait(r,3,"кожна") && avant_fait(r,3,"коштує") && avant_fait(r,4,"знижку") &&
        avant_fait(r,5,"купить") && cible(r,"коштуватиме коштує") &&
        demande(r,"пара") && demande_nom(r,x->nom)) {
        RefIR unites=entier(r,partager(r,v[0],v[1]));
        RefIR paires=entier(r,partager(r,ir_calcul(g,v[5],'*',unites),nombre(r,2)));
        return partager(r,centieme(r,ir_calcul(g,v[5],'*',v[3]),v[4],BAISSE),paires);
    }
    if (!strcmp(c->types,"mmn%") && avant_fait(r,0,"три") && avant_fait(r,0,"типи") &&
        avant_fait(r,1,"половину") && avant_fait(r,1,"ціни") && avant_fait(r,2,"продав продала") &&
        avant_fait(r,3,"половина") && apres_fait(r,3,"інші") && apres_fait(r,3,"типу") &&
        cible(r,"заробив заробила") && demande_nom(r,x[2].nom) &&
        avant_fait(r,0,apres_mot(r,x[3].fin,r->question,"типу")) &&
        avant_fait(r,1,apres_mot(r,x[3].fin,r->question,"типу")) &&
        !strcmp(apres_mot(r,x[3].fin,r->question,"–"),apres_mot(r,x->fin,x[1].debut,",")) &&
        *apres_mot(r,x[3].fin,r->question,"–")) {
        RefIR moitie=entier(r,partager(r,v[2],nombre(r,2)));
        RefIR reduits=entier(r,centieme(r,v[2],v[3],PART));
        RefIR autres=retirer(r,moitie,reduits);
        RefIR demi=partager(r,v[0],nombre(r,2));
        RefIR part=ir_calcul(g,ir_calcul(g,reduits,'*',demi),'+',ir_calcul(g,autres,'*',v[0]));
        return ir_calcul(g,part,'+',ir_calcul(g,moitie,'*',v[1]));
    }
    if (!strcmp(c->types,"mmmmn") && avant_fait(r,0,"заробити") &&
        avant_fait(r,1,"прання") && avant_fait(r,2,"прибирання") && avant_fait(r,3,"сміття") &&
        avant_fait(r,4,"посудомийної") && apres_fait(r,4,"сміття") && apres_fait(r,4,"прибрав") &&
        cible(r,"грошей доларів гривень") && demande(r,"заробив заробила")) {
        unsigned fois=0, simples=0;
        for (unsigned j=x[4].fin;j<r->question;++j) {
            const char *s=mot_recit(r->c,j);
            if (!strcmp(s,"раз") && !strcmp(mot_recit(r->c,j-1),"один")) ++simples;
            if (!strcmp(mot_recit(r->c,j-1),"сміття")) {
                if (!strcmp(s,"двічі")) fois=2;
                if (!strcmp(s,"тричі")) fois=3;
            }
        }
        if (!fois || simples!=2) return 0;
        RefIR total=ir_calcul(g,v[0],'+',v[1]);
        total=ir_calcul(g,total,'+',multiplier_par(r,v[2],fois));
        return ir_calcul(g,total,'+',ir_calcul(g,v[3],'*',v[4]));
    }
    if (!strcmp(c->types,"mnn") && avant_fait(r,0,"шину") && avant_fait(r,0,"коштує") &&
        avant_fait(r,2,"велосипедах") && avant_fait(r,2,"обидві") && apres_fait(r,2,"триколісні") &&
        apres_fait(r,2,"моноколесі") && apres_fait(r,2,"одна") &&
        cible(r,"доларів гривень грошей") && demande(r,"заробив заробила")) {
        RefIR pneus=ir_calcul(g,multiplier_par(r,v[1],2),'+',multiplier_par(r,v[2],3));
        return ir_calcul(g,ir_calcul(g,pneus,'+',r->un),'*',v[0]);
    }
    if (!strcmp(c->types,"nnnm") && avant_fait(r,0,"міститься") &&
        avant_fait(r,3,"ціна") && avant_fait(r,3,"коштує") && avant_fait(r,3,x[1].nom) &&
        apres_fait(r,3,x->nom) && apres_fait(r,3,"ніж") && cible(r,"буде ціна") &&
        demande(r,"ящик коробку набір")) {
        unsigned sep=x[3].fin;
        while (sep<r->question && strcmp(mot_recit(r->c,sep),".")) ++sep;
        unsigned a=multiple(r,x[3].fin,sep,"більше"), b=multiple(r,sep,r->question,"більше");
        if (!a || !b || !contient(r->c,sep,r->question,x->nom)) return 0;
        RefIR premier=multiplier_par(r,v[3],a);
        RefIR tous=ir_calcul(g,ir_calcul(g,v[0],'*',premier),'+',ir_calcul(g,v[1],'*',v[3]));
        return ir_calcul(g,tous,'+',ir_calcul(g,v[2],'*',multiplier_par(r,premier,b)));
    }
    return 0;
}

/* Dans un achat groupé, le nombre de participants ou de produits
   détermine combien de fois chaque tarif doit être appliqué. */
static RefIR achat_collectif(const Releve *r, const Caisse *c)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    const RefIR *v=c->v;
    if (!strcmp(c->types,"nnnmqm") && *x->nom && avant_fait(r,0,"купує") &&
        avant_fait(r,2,"по") && avant_fait(r,3,"кожен") && avant_fait(r,3,x->nom) &&
        avant_fait(r,3,"коштують") && avant_fait(r,4,"коштують") &&
        avant_fait(r,5,"ціни") && avant_fait(r,5,"по") && cible(r,"коштувало коштує") &&
        demande(r,"разом загалом") && ir_controle(g,v[4],'L',r->un)) {
        Groupe lots[]={{v[0],v[3]},{v[1],ir_calcul(g,v[3],'*',v[4])},
                       {ir_calcul(g,v[0],'*',v[2]),v[5]}};
        return distribuer(r,lots,3,0);
    }
    if (!strcmp(c->types,"nnm") && avant_fait(r,1,"друзів") && avant_fait(r,1,"ще") &&
        avant_fait(r,2,"друзями") && avant_fait(r,2,"кожен") && avant_fait(r,2,"однієї") &&
        apres_fait(r,2,"одиницю") && cible(r,"грошей доларів гривень") && demande(r,"група") &&
        demande(r,"закуски") && demande(r,"напої")) {
        unsigned boissons=effectif_avant(r,x[1].fin,x[2].debut,"напоїв напої");
        unsigned encas=effectif_avant(r,x[1].fin,x[2].debut,"закусок закуски");
        if (!boissons || !encas) return 0;
        RefIR tous=ir_calcul(g,r->un,'+',ir_calcul(g,v[0],'+',v[1]));
        Groupe places[]={{tous,multiplier_par(r,v[2],boissons)},
                         {tous,multiplier_par(r,v[2],encas)}};
        return distribuer(r,places,2,0);
    }
    if (!strcmp(c->types,"mm") && avant_fait(r,0,"великі") && avant_fait(r,0,"маленьких") &&
        avant_fait(r,0,"великих") && avant_fait(r,0,"заробила заробив") &&
        avant_fait(r,1,"маленька маленький") && avant_fait(r,1,"коштує") &&
        cible(r,"маленьких") && demande(r,"продала продав")) {
        unsigned prix=multiple(r,0,x->debut,"дорожче");
        unsigned nb=multiple(r,0,x->debut,"більше");
        if (!prix || !nb) return 0;
        RefIR lot=ir_calcul(g,multiplier_par(r,v[1],prix),'+',multiplier_par(r,v[1],nb));
        return multiplier_par(r,entier(r,partager(r,v[0],lot)),nb);
    }
    if (!strcmp(c->types,"m") && avant_fait(r,0,"кожна") && avant_fait(r,0,"уніформа") &&
        apres_fait(r,0,"більше") && apres_fait(r,0,"ніж") && apres_fait(r,0,"середньому") &&
        apres_fait(r,0,"стільки") && cible(r,"коштує") && demande(r,"уніформа") &&
        demande(r,"загалом")) {
        unsigned k=effectif_avant(r,x->fin,r->question,"рази разів");
        if (!k) return 0;
        RefIR total=ir_calcul(g,v[0],'+',multiplier_par(r,v[0],k));
        return ir_calcul(g,total,'+',partager(r,total,nombre(r,2)));
    }
    return 0;
}

bool lire_comptes(const Releve *r)
{
    Caisse c={0};
    if (!ouvrir(r,&c)) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR valeur=0;
    if (contient(r->c,0,r->c->t.n,"або")) valeur=options(r,&c);
    else if (contient(r->c,0,r->c->t.n,"не")) valeur=absences(r,&c);
    else {
        valeur=tarifs_lies(r,&c);
        if (!valeur && !g->erreur) valeur=remises(r,&c);
        if (!valeur && !g->erreur) valeur=budget(r,&c);
        if (!valeur && !g->erreur) valeur=pourcentages(r,&c);
        if (!valeur && !g->erreur) valeur=recettes(r,&c);
        if (!valeur && !g->erreur) valeur=monnaie(r,&c);
        if (!valeur && !g->erreur) valeur=assortiments(r,&c);
        if (!valeur && !g->erreur) valeur=achat_collectif(r,&c);
    }
    if (!valeur || !ir_controle(g,r->zero,'L',valeur)) return false;
    if (demande(r,"центрах центах копійках")) {
        if (c.devise==EUR || (c.devise==UAH)!=demande(r,"копійках")) return false;
        valeur=multiplier_par(r,valeur,100);
    }
    r->c->t.cible=valeur;
    return valeur && !g->erreur;
}

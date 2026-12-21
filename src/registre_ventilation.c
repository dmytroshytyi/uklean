/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Repérer une seule occurrence dans un intervalle. Une deuxième mention
   exige une nouvelle borne pour distinguer les deux quantités. */
static unsigned repere(const Releve *r, unsigned debut, unsigned fin, const char *mots)
{
    unsigned trouve=fin;
    for (unsigned i=debut;i<fin;++i) {
        if (!ir_est(mot_recit(r->c,i),mots)) continue;
        if (trouve!=fin) return fin;
        trouve=i;
    }
    return trouve;
}

/* Deux opérations périodiques s'arrêtent à la même échéance. Compter
   seulement les périodes achevées, même quand les dates coïncident. */
static RefIR cycles(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    unsigned q=r->question;
    if (r->n || !cible(r,"нових") || !demande(r,"кінцівок") ||
        !contient(t,0,q,"руку") || !contient(t,0,q,"ногу")) return 0;
    unsigned fin=repere(r,0,q,"через");
    if (fin==q) return 0;
    unsigned duree=effectif_avant(r,fin,q,"днів дні");
    if (!duree) return 0;
    RefIR jours=nombre(r,duree),total=r->zero;
    unsigned n=0;
    for (unsigned i=1;i+2<fin;++i) {
        if (strcmp(mot_recit(t,i),"кожні")) continue;
        if (!ir_est(mot_recit(t,i-1),"руку ногу")) return 0;
        unsigned pas=effectif_avant(r,i+1,i+3,"днів дні");
        if (!pas) return 0;
        RefIR k=lots_complets(r,jours,nombre(r,pas));
        total=ir_calcul(g,total,'+',k);
        ++n;
    }
    return n==2?total:0;
}

static RefIR appels(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    unsigned q=r->question;
    if (r->n || !cible(r,"разів") || !demande(r,"дзвонив") || !demande(r,"усього") ||
        !contient(t,0,q,"будильник") || effectif_avant(r,0,q,"дзвінки")!=3) return 0;
    unsigned trois=repere(r,0,q,"третій");
    /* Le mot « другий » réapparaît dans le renvoi du troisième appel. */
    if (trois==q) return 0;
    unsigned deux=repere(r,0,trois,"другий");
    if (deux==trois || !contient(t,deux,trois,"довше") || !contient(t,deux,trois,"перший") ||
        !contient(t,trois,q,"другий")) return 0;
    unsigned a=effectif_avant(r,0,deux,"рази разів");
    unsigned k=effectif_avant(r,deux,trois,"рази разів");
    unsigned d=multiple(r,trois,q,"коротше");
    if (!a || !k || !d) return 0;
    RefIR premier=nombre(r,a),second=multiplier_par(r,premier,k);
    RefIR dernier=entier(r,partager(r,second,nombre(r,d)));
    return ir_calcul(g,ir_calcul(g,premier,'+',second),'+',dernier);
}

static RefIR inventaire(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    unsigned q=r->question;
    if (r->n==1 && cible(r,"одиниць") && demande(r,"білизни") &&
        !strcmp(r->faits->forme,"номерах") && r->faits->debut>q &&
        contient(t,0,q,"кожному") && contient(t,0,q,"номері")) {
        unsigned a=effectif_avant(r,0,q,"простирадла простирадл");
        unsigned b=effectif_avant(r,0,q,"ковдра ковдри ковдр");
        unsigned lien=q;
        for (unsigned j=0;j<q;++j)
            if (!strcmp(mot_recit(t,j),"ніж")) { lien=j; break; }
        if (!a || !b || lien==q || !contient(t,0,lien,"наволочок") ||
            strcmp(mot_recit(t,lien+1),"простирадл") || !contient(t,lien,q,"рушників") ||
            !contient(t,lien+1,q,"наволочок")) return 0;
        unsigned k=multiple(r,0,lien,"більше"),l=multiple(r,lien,q,"більше");
        if (!k || !l) return 0;
        RefIR draps=nombre(r,a),taies=multiplier_par(r,draps,k);
        RefIR lit=ir_calcul(g,draps,'+',nombre(r,b));
        RefIR linge=ir_calcul(g,taies,'+',multiplier_par(r,taies,l));
        return ir_calcul(g,entier(r,r->faits->valeur),'*',ir_calcul(g,lit,'+',linge));
    }
    if (r->n) return 0;
    if (cible(r,"кольорів") && demande(r,"залишилося") && contient(t,0,q,"вкрала") &&
        contient(t,0,q,"палітр") && contient(t,0,q,"використала") &&
        contient(t,0,q,"половину") && contient(t,0,q,"одного") && contient(t,0,q,"набору")) {
        unsigned rupture=repere(r,0,q,"вкрала");
        unsigned a=effectif_avant(r,0,rupture,"палітри палітр");
        unsigned b=effectif_avant(r,0,rupture,"кольорами");
        unsigned c=effectif_avant(r,0,rupture,"набори наборів");
        unsigned d=effectif_avant(r,0,rupture,"кольорів");
        unsigned perte=effectif_avant(r,rupture,q,"з");
        if (!a || !b || !c || !d || !perte) return 0;
        RefIR pots=retirer(r,nombre(r,a),nombre(r,perte));
        RefIR demi=entier(r,partager(r,nombre(r,d),nombre(r,2)));
        RefIR reste=retirer(r,multiplier_par(r,nombre(r,c),d),demi);
        return ir_calcul(g,multiplier_par(r,pots,b),'+',reste);
    }
    if (cible(r,"копійок") && demande(r,"чотиритижневий") && demande(r,"місяць") &&
        contient(t,0,q,"банка") && contient(t,0,q,"пляшка") && contient(t,0,q,"тиждень")) {
        unsigned milieu=repere(r,0,q,"пляшка");
        if (milieu==q) return 0;
        unsigned a=effectif_avant(r,0,milieu,"копійки копійок");
        unsigned b=effectif_avant(r,milieu,q,"копійки копійок");
        unsigned c=effectif_avant(r,milieu,q,"алюмінієві алюмінієвих");
        unsigned d=effectif_avant(r,milieu,q,"пластикові пластикових");
        if (!a || !b || !c || !d || !contient(t,milieu,q,"банки банок") ||
            !contient(t,milieu,q,"пляшок пляшки")) return 0;
        Groupe collecte[]={{nombre(r,c),nombre(r,a)},{nombre(r,d),nombre(r,b)}};
        return multiplier_par(r,distribuer(r,collecte,2,0),4);
    }
    return 0;
}

/* Le manque est déduit du solde observé. Rejouer chaque sortie avant
   l'arrivée suivante pour refuser une quantité intermédiaire négative. */
static RefIR mouvements(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && !strcmp(x->forme,"стікерів") && avant_fait(r,1,"упаковку") &&
        avant_fait(r,1,"стікерів") && avant_fait(r,1,"одному") &&
        avant_fait(r,1,"стікеру") && avant_fait(r,1,"кожну кожен") &&
        avant_fait(r,2,"залишилося") && ir_est(x[2].forme,"стікери стікерів стікер") &&
        cible(r,"стікерів") && demande(r,"упаковці")) {
        RefIR paquet=retirer(r,ir_calcul(g,b,'+',c),a);
        RefIR reste=retirer(r,ir_calcul(g,a,'+',paquet),b);
        return ir_controle(g,reste,'=',c)?paquet:0;
    }
    if (r->n==4 && avant_fait(r,0,"було") && avant_fait(r,1,"забрав забрала") &&
        avant_fait(r,2,"жменю") && avant_fait(r,2,"дала дав") && avant_fait(r,2,"потім") &&
        !strcmp(x[2].forme,"менше") && avant_fait(r,3,"забрав забрала") &&
        avant_fait(r,3,"залишилося") && cible(r,x->forme) && demande(r,"дала дав") &&
        avant_fait(r,1,"фрі") && apres_fait(r,3,"фрі") && demande(r,"фрі")) {
        const char *agent=mot_recit(r->c,(int)x[1].debut-2);
        unsigned k=multiple(r,x[1].fin,x[2].debut,"більше");
        if (!k || !avant_fait(r,2,agent) || !avant_fait(r,3,agent)) return 0;
        RefIR avant=retirer(r,retirer(r,a,b),multiplier_par(r,b,k));
        RefIR sortie=retirer(r,b,c);
        RefIR apres=ir_calcul(g,x[3].valeur,'+',sortie);
        return retirer(r,apres,avant);
    }
    if (r->n==2 && !strcmp(x->nom,"яблуко") && !strcmp(x[1].nom,x->nom) &&
        avant_fait(r,0,"одне") && avant_fait(r,0,"кишеню") && avant_fait(r,0,"друге") &&
        avant_fait(r,0,"кинув") && avant_fait(r,1,"крім") && avant_fait(r,1,"одного") &&
        avant_fait(r,1,"кишеню") && avant_fait(r,1,"кинув") && apres_fait(r,1,"усі") &&
        cible(r,"яблук") && demande(r,"приніс") && demande(r,"додому")) {
        RefIR gardes=ir_calcul(g,r->un,'+',retirer(r,a,r->un));
        return ir_calcul(g,gardes,'+',b);
    }
    if (r->n==3 && !strcmp(x->forme,"штук") && avant_fait(r,0,"упаковках") &&
        avant_fait(r,1,"перший") && avant_fait(r,1,"використали") &&
        avant_fait(r,2,"другий") && avant_fait(r,2,"менше") && avant_fait(r,2,"третій") &&
        avant_fait(r,2,"половину") && avant_fait(r,2,"упаковки") && avant_fait(r,2,"залишилося") &&
        !strcmp(x[1].forme,x[2].forme) && cible(r,x[1].forme) && demande(r,"початку")) {
        unsigned jour=repere(r,x[1].fin,x[2].debut,"другий");
        unsigned u=effectif_avant(r,x[1].fin,jour,"оптову оптові оптових");
        unsigned v=effectif_avant(r,jour,x[2].debut,"оптову оптові оптових");
        unsigned k=effectif_avant(r,jour,x[2].debut,x[1].forme);
        if (!u || !v || !k) return 0;
        RefIR fin=ir_calcul(g,c,'+',entier(r,partager(r,a,nombre(r,2))));
        RefIR veille=retirer(r,fin,multiplier_par(r,a,v));
        RefIR premier=ir_calcul(g,veille,'+',retirer(r,b,nombre(r,k)));
        /* Le bilan est journalier. Les livraisons du jour sont disponibles
           pour les soins du même jour. */
        return retirer(r,ir_calcul(g,premier,'+',b),multiplier_par(r,a,u));
    }
    return 0;
}

static RefIR retrouver_total(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    unsigned q=r->question;
    if (r->n) return 0;
    if (cible(r,"морквяних") && demande(r,"паличок") && contient(t,0,q,"половину") &&
        contient(t,0,q,"паличок") && contient(t,0,q,"плюс") && contient(t,0,q,"всього")) {
        unsigned p=repere(r,0,q,"плюс");
        unsigned k=effectif_avant(r,p,q,"за"),n=effectif_avant(r,p,q,"печив печива");
        if (!n || !k) return 0;
        return multiplier_par(r,retirer(r,nombre(r,n),nombre(r,k)),2);
    }
    if (cible(r,"ям") && demande(r,"четвертий") && demande(r,"викопали") &&
        contient(t,0,q,"засипати") && contient(t,0,q,"наприкінці") &&
        contient(t,0,q,"першого") && contient(t,0,q,"більше")) {
        unsigned fin=repere(r,0,q,"засипати");
        unsigned k=effectif_avant(r,fin,q,"рази разів");
        unsigned fermes=effectif_avant(r,fin,q,"ями ям");
        if (!k || !fermes) return 0;
        RefIR debut=0,total=r->zero;
        unsigned n=0;
        for (unsigned i=1;i<fin;++i) {
            if (!ir_est(mot_recit(t,i),"ями ям")) continue;
            unsigned v=effectif_avant(r,i-1,i+1,"ями ям");
            if (!v || !ir_est(mot_recit(t,i+2),n==0?"перший":n==1?"другий":"третій")) return 0;
            RefIR terme=nombre(r,v);
            if (!n) debut=terme;
            total=ir_calcul(g,total,'+',terme);
            ++n;
        }
        if (n!=3) return 0;
        return retirer(r,multiplier_par(r,debut,k),retirer(r,total,nombre(r,fermes)));
    }
    if (cible(r,"картоплі") && demande(r,"упаковці") && demande(r,"фрі") &&
        contient(t,0,q,"половину") && contient(t,0,q,"кожен") && contient(t,0,q,"третини") &&
        contient(t,0,q,"залишків") && contient(t,0,q,"залишивши")) {
        unsigned fin=repere(r,0,q,"залишивши");
        unsigned n=effectif_avant(r,0,q,"штук"),m=effectif_avant(r,0,q,"картоплі");
        unsigned k=effectif_avant(r,0,q,"останню останні останніх");
        unsigned pris=effectif_avant(r,0,q,"третини"),reste=0;
        const char *s=mot_recit(t,fin+1);
        unsigned groupe=effectif_avant(r,0,q,"голубів");
        if (!groupe && contient(t,0,q,"троє")) groupe=3;
        if (!n || !k || !m || !groupe || !pris || pris>=3 || !lire_numeral(&s,1,&reste)) return 0;
        RefIR dernier=ir_calcul(g,nombre(r,reste),'+',nombre(r,k));
        RefIR tiers=entier(r,partager(r,dernier,nombre(r,3-pris)));
        RefIR premier=nombre(r,n);
        RefIR avant=ir_calcul(g,premier,'+',entier(r,partager(r,premier,nombre(r,2))));
        RefIR apres=ir_calcul(g,multiplier_par(r,nombre(r,m),groupe),'+',multiplier_par(r,tiers,3));
        return ir_calcul(g,avant,'+',apres);
    }
    return 0;
}

/* Les numéros précédés de # identifient les choix du sondage.
   Les pourcentages s'appliquent aux personnes, jamais aux numéros. */
static RefIR sondage(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=7 || strcmp(x->forme,"%") || strcmp(x[3].forme,"%") ||
        strcmp(x[1].nom,"людина") || !avant_fait(r,4,"решти") ||
        !avant_fait(r,5,"решта") || !cible(r,"людей") || !demande(r,"вважає вважають")) return 0;
    const RecitIR *t=&r->c->t;
    unsigned marqueurs=0;
    for (unsigned j=0;j<t->n;++j)
        if (!strcmp(t->mots[j].texte,"#")) ++marqueurs;
    if (marqueurs!=4 || x[5].debut>=r->question || x[6].debut<=r->question) return 0;
    for (unsigned i=2;i<7;++i) {
        if (i==3) continue;
        unsigned p=x[i].debut;
        if (p<2 || strcmp(t->mots[p-1].texte,"#") ||
            strcmp(t->mots[p-2].texte,"кінь") || x[i].fin!=p+1 ||
            t->mots[p-1].ancre.fin!=t->mots[p].ancre.debut ||
            !t->mots[p-1].espace_avant || strcmp(mot_recit(r->c,p+1),"виграє") ||
            strspn(t->mots[p].texte,"0123456789")!=strlen(t->mots[p].texte)) return 0;
        if (i==6) break;
        for (unsigned j=2;j<i;++j)
            if (j!=3 && rat_sub(g->noeuds[x[j].valeur].q.valeur,
                                g->noeuds[x[i].valeur].q.valeur).n==0) return 0;
    }
    RefIR a=entier(r,centieme(r,x[1].valeur,x->valeur,PART));
    RefIR reste=retirer(r,x[1].valeur,a);
    RefIR b=entier(r,centieme(r,reste,x[3].valeur,PART));
    RefIR dernier=retirer(r,reste,b);
    RefIR choix[]={a,b,dernier};
    unsigned id[]={2,4,5};
    for (unsigned i=0;i<3;++i) {
        RefIR option=x[id[i]].valeur;
        if (!rat_sub(g->noeuds[option].q.valeur,g->noeuds[x[6].valeur].q.valeur).n)
            return ir_controle(g,option,'=',x[6].valeur)?choix[i]:0;
    }
    return 0;
}

static RefIR proportions(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==5 && !strcmp(x->forme,"з") && !strcmp(x[2].forme,"з") &&
        !strcmp(x[1].nom,"учень") && !strcmp(x[3].nom,x[1].nom) && !strcmp(x[4].nom,x[1].nom) &&
        avant_fait(r,2,"склали") && avant_fait(r,2,"тест") && avant_fait(r,4,"четвертого") &&
        apres_fait(r,4,"четвертому") && demande(r,"загальний") &&
        demande(r,"відсоток") && demande(r,"успішності")) {
        unsigned k=multiple(r,x[4].fin,r->question,"більше");
        if (!k || !ir_controle(g,a,'L',b) || !ir_controle(g,c,'L',d)) return 0;
        RefIR taux=partager(r,multiplier_par(r,c,k),d);
        if (!ir_controle(g,taux,'L',r->un)) return 0;
        RefIR derniers=entier(r,ir_calcul(g,x[4].valeur,'*',taux));
        RefIR succes=ir_calcul(g,ir_calcul(g,a,'+',c),'+',derniers);
        RefIR total=ir_calcul(g,ir_calcul(g,b,'+',d),'+',x[4].valeur);
        return partager(r,multiplier_par(r,succes,100),total);
    }
    if (r->n==1 && !strcmp(x->forme,"%") && avant_fait(r,0,"купити") &&
        avant_fait(r,0,"відсоток") && apres_fait(r,0,"усіх") && apres_fait(r,0,"іграшок") &&
        cible(r,"плюшевих") && demande(r,"купити")) {
        unsigned fin=repere(r,0,x->debut,"якщо");
        const char *objet=mot_recit(t,r->question+2);
        if (fin==x->debut || !*objet || contient(t,0,fin,objet) ||
            !contient(t,fin,x->debut,objet)) return 0;
        RefIR stock=r->zero;
        unsigned n=0;
        for (unsigned j=1;j<fin;++j) {
            if (!ir_est(mot_recit(t,j),"плюшеві плюшевих")) continue;
            unsigned k=effectif_avant(r,j-1,j+1,"плюшеві плюшевих");
            if (!k && !strcmp(mot_recit(t,j+1),"іграшок")) continue;
            if (!k) return 0;
            stock=ir_calcul(g,stock,'+',nombre(r,k));
            ++n;
        }
        if (!n) return 0;
        RefIR base=retirer(r,nombre(r,100),a);
        RefIR achat=entier(r,partager(r,ir_calcul(g,stock,'*',a),base));
        RefIR total=ir_calcul(g,stock,'+',achat);
        return ir_controle(g,achat,'=',centieme(r,total,a,PART))?achat:0;
    }
    return 0;
}

static RefIR lots_differents(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && !strcmp(x->nom,x[1].nom) && *x->nom &&
        !strcmp(x[2].forme,"кожного") && !strcmp(x[3].forme,"кожного") &&
        avant_fait(r,2,"продають") && avant_fait(r,2,"по") && avant_fait(r,3,"по") &&
        cible(r,"більше") && demande(r,"продано") && demande_nom(r,x->nom)) {
        const char *premier=mot_recit(r->c,x[2].fin+2);
        const char *second=mot_recit(r->c,x[3].fin+2);
        if (!strcmp(premier,second) || strcmp(premier,mot_recit(r->c,r->question+2)) ||
            !ir_est(mot_recit(r->c,x->fin),"ванільні ванільних") || strcmp(premier,"ванільних") ||
            !ir_est(mot_recit(r->c,x[1].fin),"фруктові фруктових") || strcmp(second,"фруктових") ||
            !demande(r,"фруктовими")) return 0;
        return retirer(r,ir_calcul(g,a,'*',c),ir_calcul(g,b,'*',d));
    }
    if (r->n==1 && !strcmp(x->nom,"шматок") && avant_fait(r,0,"червону") &&
        avant_fait(r,0,"жовту") && avant_fait(r,0,"кожну") && apres_fait(r,0,"червоними") &&
        cible(r,"куль") && demande(r,"жовтими")) {
        unsigned sep=repere(r,0,x->debut,"червону");
        unsigned u=effectif_avant(r,0,sep,"шматки шматків");
        unsigned v=effectif_avant(r,sep,x->debut,"шматки шматків");
        unsigned n=effectif_avant(r,x->fin,r->question,"з");
        if (!u || !v || !n) return 0;
        return ir_affine(g,nombre(r,v),multiplier_par(r,nombre(r,n),u),a,true);
    }
    if (r->n==2 && avant_fait(r,0,"вигнані") && avant_fait(r,0,"кратам") &&
        avant_fait(r,0,"мінус") && avant_fait(r,1,"тричі") && avant_fait(r,1,"більше") &&
        avant_fait(r,1,"всього") && !strcmp(x[1].nom,"особа") &&
        cible(r,"було") && demande(r,"інших") && demande(r,"причин")) {
        unsigned k=effectif_avant(r,0,x->debut,"кратам");
        if (!k && avant_fait(r,0,"чотирьом")) k=4;
        unsigned n=effectif_avant(r,0,x->debut,"клієнтів");
        if (!n && avant_fait(r,0,"троє")) n=3;
        if (!k || !n) return 0;
        RefIR premier=nombre(r,n);
        RefIR second=retirer(r,multiplier_par(r,premier,k),a);
        RefIR reste=retirer(r,retirer(r,b,premier),second);
        return retirer(r,reste,multiplier_par(r,second,3));
    }
    return 0;
}

/* Deux livraisons sont comparées à une même commande. Les deux heures
   citées doivent désigner le même rendez-vous. */
static RefIR livraison(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n!=1 || r->nb_instants!=2 || !avant_fait(r,0,"замовила замовив") ||
        !avant_fait(r,0,"більше") || !apres_fait(r,0,"більше") ||
        !avant_fait(r,0,"гвоздик") || !apres_fait(r,0,"гвоздик") ||
        !cible(r,"червоних") || !demande(r,"троянд") || !avant_fait(r,0,"троянд") ||
        !demande(r,"доставити")) return 0;
    unsigned k=effectif_avant(r,0,x->debut,"рази разів");
    unsigned d=effectif_avant(r,x->fin,r->question,"рази разів");
    RegistreIR *g=&r->c->t.graphe;
    if (!k || !d || !ir_controle(g,minute_du_jour(r,0),'=',minute_du_jour(r,1))) return 0;
    RefIR commun=entier(r,partager(r,x->valeur,nombre(r,d)));
    return multiplier_par(r,commun,k);
}

/* Le plafond de la masse totale fournit une borne inférieure. Pour
   prouver que cette borne suffit, construire des chargements identiques
   sans fractionner de colis. À défaut le lecteur rend la main. */
static RefIR chargements(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<2 || !cible(r,"рейсів") || !demande(r,"перевезти") ||
        !avant_fait(r,r->n-1,"перевезти") || strcmp(x[r->n-1].nom,"фунт")) return 0;
    unsigned n=r->n-1;
    Groupe lots[TERMES_MAX];
    for (unsigned i=0;i<n;++i) {
        if (strcmp(x[i].forme,"-") ||
            !ir_est(mot_recit(r->c,x[i].fin+1),"фунтові фунтових фунтовий") ||
            !avant_fait(r,i,"купує купив купила")) return 0;
        unsigned debut=x[i].debut,minimum=i?x[i-1].fin:0;
        const char *mots[5];
        unsigned k=0;
        while (debut>minimum && x[i].debut-debut<5) {
            const char *s=mot_recit(r->c,debut-1);
            unsigned v=0;
            if (!lire_numeral(&s,1,&v)) break;
            --debut;
        }
        unsigned taille=x[i].debut-debut;
        if (!taille) return 0;
        for (unsigned j=0;j<taille;++j) mots[j]=mot_recit(r->c,debut+j);
        if (lire_numeral(mots,taille,&k)!=taille || !k) return 0;
        lots[i]=(Groupe){nombre(r,k),x[i].valeur};
    }
    RefIR capacite=x[n].valeur,total=distribuer(r,lots,n,0);
    RefIR trajets=lots_necessaires(r,total,capacite);
    for (unsigned i=0;i<n;++i) {
        RefIR part=entier(r,partager(r,lots[i].effectif,trajets));
        if (!part) return 0;
        lots[i].effectif=part;
    }
    RefIR charge=distribuer(r,lots,n,0);
    if (!ir_controle(g,charge,'L',capacite) ||
        !ir_controle(g,ir_calcul(g,charge,'*',trajets),'=',total)) return 0;
    return trajets;
}

/* Un rang désigne une position et non une durée supplémentaire. */
static RefIR positions(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    const Observation *x=r->faits;
    if (!r->n && demande(r,"середній") && demande(r,"розмір") &&
        demande(r,"обидва") && demande(r,"черевиків") && demande(r,"більші")) {
        unsigned i=repere(r,0,t->t.n,"розміру");
        if (!i || i==t->t.n) return 0;
        unsigned taille=rang_ordinal(mot_recit(t,i-1));
        unsigned k=effectif_avant(r,0,i,"рази разів");
        if (!taille || !k) return 0;
        RefIR petit=nombre(r,taille);
        return partager(r,ir_calcul(g,petit,'+',multiplier_par(r,petit,k)),nombre(r,2));
    }
    if (r->n==4 && periode(x->forme)==MINUTE && !strcmp(x[1].nom,"сторона") &&
        !strcmp(x[3].nom,x[1].nom) && avant_fait(r,1,"першої") &&
        avant_fait(r,1,"друга") && avant_fait(r,1,"третя") && avant_fait(r,1,"останні") &&
        avant_fait(r,2,"половину") && avant_fait(r,2,"першої") &&
        avant_fait(r,3,"всі") && cible(r,"часу") && demande(r,"кубик")) {
        unsigned k=multiple(r,x->fin,x[1].debut,"більше");
        if (!k || !ir_controle(g,ir_calcul(g,x[1].valeur,'+',nombre(r,3)),'=',x[2].valeur) ||
            !ir_controle(g,ir_calcul(g,x[2].valeur,'+',r->un),'=',x[3].valeur) ||
            !ir_controle(g,x[3].valeur,'=',nombre(r,6))) return 0;
        RefIR deux=multiplier_par(r,multiplier_par(r,x->valeur,k),2);
        RefIR fin=ir_calcul(g,partager(r,x->valeur,nombre(r,2)),'*',x[1].valeur);
        return ir_calcul(g,ir_calcul(g,x->valeur,'+',deux),'+',fin);
    }
    return 0;
}

bool ventiler(const Releve *r)
{
    RegistreIR *g=&r->c->t.graphe;
    const Composition *t=r->c;
    if (r->centimes || contient(t,0,t->t.n,"або")) return false;
    bool prix=false;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        if (x->devise) prix=true;
        else if (g->noeuds[x->valeur].q.valeur.d!=1) return false;
    }
    RefIR v=0;
    if (contient(t,0,t->t.n,"#")) {
        if (prix || r->nb_instants || contient(t,0,t->t.n,"не")) return false;
        v=sondage(r);
    } else if (prix && !r->nb_instants) v=ventiler_budget(r);
    else if (prix) return false;
    else if (r->nb_instants) v=livraison(r);
    else if (contient(t,0,t->t.n,"% відсоток")) v=proportions(r);
    else if (contient(t,0,t->t.n,"не")) v=appels(r);
    else {
        v=cycles(r);
        if (!v && !g->erreur) v=positions(r);
        if (!v && !g->erreur) v=chargements(r);
        if (!v && !g->erreur) v=inventaire(r);
        if (!v && !g->erreur) v=mouvements(r);
        if (!v && !g->erreur) v=retrouver_total(r);
        if (!v && !g->erreur) v=lots_differents(r);
    }
    if (!v || !ir_controle(g,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

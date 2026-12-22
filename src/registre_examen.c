/* Author : Dmytro Shytyi , date 22:12:2026 */
#include "etapes.h"

/* Dans chaque paire, le premier calcul garde la relation examinée.
   Le second la modifie délibérément. Aucune branche n'est une règle
   de résolution automatique. Les prémisses communes restent visibles. */
static const char *durees(const Releve *r, RefIR *a, RefIR *b, const char **motif)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR u=x[0].valeur,v=x[1].valeur,w=x[2].valeur;
    if (r->n==6 && avant_fait(r,1,"швидше") && avant_fait(r,2,"швидкість") &&
        !strcmp(x[2].forme,"%") && periode(x[4].forme)==SECONDE && cible(r,"секунд") &&
        avant_fait(r,1,"метрові") && avant_fait(r,2,"метрові") && avant_fait(r,4,"метрові") &&
        ir_controle(g,u,'=',v) && ir_controle(g,u,'=',x[3].valeur) &&
        ir_controle(g,u,'=',x[5].valeur) && demande(r,"метрові")) {
        unsigned ecart=effectif_avant(r,x->fin,x[1].debut,"секунди секунд секунду");
        if (!ecart) return NULL;
        RefIR temps=ir_calcul(g,x[4].valeur,'+',nombre(r,ecart));
        *a=partager(r,temps,centieme(r,r->un,w,HAUSSE));
        *b=centieme(r,temps,w,BAISSE);
        *motif="Remplacer la hausse de vitesse par une baisse de même taux sur la durée.";
        return "Чи обчислити час за збільшеною швидкістю на тій самій дистанції?";
    }
    if (r->n==5 && meme_nom(x->forme,"ват") && meme_nom(x[2].forme,"ват") &&
        periode(x[1].forme)==HEURE && periode(x[3].forme)==HEURE &&
        periode(x[4].forme)==JOUR && avant_fait(r,1,"протягом") &&
        avant_fait(r,3,"зменшить скоротить") && avant_fait(r,3,"час") &&
        !strcmp(mot_recit(r->c,x[3].debut-1),"на") && x[4].debut>r->question &&
        cible(r,"кіловат") && demande(r,"заощадить зекономить") &&
        ir_controle(g,u,'=',w) && ir_controle(g,v,'L',nombre(r,24))) {
        RefIR cumul=ir_calcul(g,u,'*',x[4].valeur);
        RefIR par_heure=partager(r,cumul,nombre(r,1000));
        *a=ir_calcul(g,par_heure,'*',x[3].valeur);
        *b=ir_calcul(g,par_heure,'*',retirer(r,v,x[3].valeur));
        *motif="En kWh, prendre la réduction annoncée pour la nouvelle durée quotidienne.";
        return "Чи вказано, на скільки годин скоротять роботу приладу?";
    }
    if (r->n==3 && x->devise && x->devise==x[2].devise && periode(x[1].forme)==HEURE &&
        avant_fait(r,0,"мета ціль") && avant_fait(r,1,"після") && avant_fait(r,2,"зібрали") &&
        cible(r,"годин") && demande(r,"ще") && demande(r,"однакову") && demande(r,"годину")) {
        *b=partager(r,ir_calcul(g,u,'*',v),w);
        *a=retirer(r,*b,v);
        *motif="Donner la durée totale de la collecte au lieu du temps restant.";
        return "Чи відняти вже витрачений час?";
    }
    if (r->n==4 && !strcmp(x->forme,"кварту") && periode(x[1].forme)==MINUTE &&
        meme_nom(x[2].forme,"раз") && periode(x[3].forme)==HEURE &&
        avant_fait(r,0,"трьома") && avant_fait(r,0,"друзями") && avant_fait(r,2,"двоє") &&
        avant_fait(r,2,"половину") && avant_fait(r,3,"довше") && demande(r,"грошей") &&
        demande(r,"витратять") && entier(r,u) && ir_controle(g,r->un,'<',w)) {
        RefIR minutes=convertir(g,x[3].valeur,HEURE,MINUTE);
        RefIR normal=lots_necessaires(r,minutes,v);
        RefIR rapide=lots_necessaires(r,minutes,ir_calcul(g,v,'*',w));
        RefIR lent=lots_necessaires(r,minutes,partager(r,v,nombre(r,2)));
        RefIR prix=partager(r,u,nombre(r,4));
        RefIR trois=ir_calcul(g,ir_calcul(g,normal,'+',rapide),'+',lent);
        *a=ir_calcul(g,ir_calcul(g,trois,'+',lent),'*',prix);
        *b=ir_calcul(g,trois,'*',prix);
        *motif="En pièces de 25 cents, ne facturer qu’un seul des deux joueurs plus lents.";
        return "Чи врахувати плату за гру для обох друзів, які грають менше часу?";
    }
    return NULL;
}

/* Lire un cardinal composé à gauche du nom, sans perdre les dizaines. */
static RefIR effectif_ecrit(const Releve *r, const char *unites)
{
    RecitIR *t=&r->c->t;
    RefIR resultat=0;
    for (unsigned i=0;i<r->faits[0].debut;++i) {
        const char *mots[5];
        unsigned n=0,v=0;
        while (i+n<r->faits[0].debut && n<5) { mots[n]=t->mots[i+n].texte; ++n; }
        unsigned k=lire_numeral(mots,n,&v);
        if (!k) continue;
        if (ir_est(mot_recit(r->c,i+k),unites)) {
            if (resultat || !v) return 0;
            AncreIR ancre=t->graphe.ancre;
            t->graphe.ancre=(AncreIR){t->mots[i].ancre.debut,t->mots[i+k-1].ancre.fin};
            resultat=nombre(r,v);
            t->graphe.ancre=ancre;
        }
        i+=k-1;
    }
    return resultat;
}

static const char *groupes(const Releve *r, RefIR *a, RefIR *b, const char **motif)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR u=x->valeur,v=x[1].valeur,w=x[2].valeur;
    if (r->n==1 && meme_nom(x->forme,"група") && avant_fait(r,0,"розділені поділені") &&
        avant_fait(r,0,"однакового") && avant_fait(r,0,"розміру") && avant_fait(r,0,"вимагає") &&
        cible(r,"ще") && demande(r,"груп") && demande(r,"сформувати") && entier(r,u)) {
        RefIR eleves=effectif_ecrit(r,"учні учнів учениць");
        RefIR parts=effectif_ecrit(r,"груп групи");
        if (!eleves || !parts) return NULL;
        *a=retirer(r,u,parts);
        *b=retirer(r,u,entier(r,partager(r,eleves,parts)));
        *motif="Prendre le nombre de groupes pour le nombre d’élèves par groupe.";
        return "Чи задано саме кількість груп однакового розміру?";
    }
    if (r->n==3 && meme_nom(x->forme,"корова") && meme_nom(x[1].forme,"корова") &&
        avant_fait(r,0,"стійок стійл") && avant_fait(r,0,"по") && avant_fait(r,1,"купує придбав") &&
        avant_fait(r,2,"порівну") && avant_fait(r,2,"двадцяти") && x[2].debut>r->question &&
        cible(r,"корів") && demande(r,"стійок стійл") && entier(r,u) && entier(r,v) && entier(r,w)) {
        RefIR initial=effectif_ecrit(r,"стійок стійл");
        RefIR final=nombre(r,20); /* « двадцяти » */
        if (!initial || !ir_controle(g,w,'L',initial) || !ir_controle(g,initial,'<',final)) return NULL;
        RefIR sous_total=ir_calcul(g,u,'*',w);
        *a=ir_calcul(g,sous_total,'+',ir_calcul(g,w,'*',entier(r,partager(r,v,final))));
        *b=ir_calcul(g,sous_total,'+',ir_calcul(g,w,'*',entier(r,partager(r,v,initial))));
        *motif="Supposer les enclos choisis occupés et limiter la répartition aux enclos initiaux.";
        return "Якщо вибрані стійла були зайняті, чи розподілити нових корів між усіма двадцятьма?";
    }
    if (r->n==3 && meme_nom(x->forme,"медаль") && meme_nom(x[1].forme,"медаль") &&
        meme_nom(x[2].forme,"раз") && avant_fait(r,0,"виграв виграла") &&
        avant_fait(r,2,"менше") && avant_fait(r,2,"разом") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"вручено") && cible(r,"медалей") && demande(r,"вручено") &&
        entier(r,u) && entier(r,v) && entier(r,w)) {
        RefIR total=ir_calcul(g,u,'+',retirer(r,u,v));
        *a=partager(r,total,w);
        *b=ir_calcul(g,total,'*',w);
        *motif="Inverser le rapport. Un quotient non entier signale un effectif impossible.";
        return "Чи поділити спільну кількість медалей на множник із тексту?";
    }
    if (r->n==4 && meme_nom(x->forme,"іграшка") && meme_nom(x[1].forme,"собака") &&
        meme_nom(x[2].forme,"собака") && meme_nom(x[3].forme,"собака") &&
        avant_fait(r,0,"кожній") && avant_fait(r,0,"одна") && avant_fait(r,0,"іграшка") &&
        avant_fait(r,2,"ще") && avant_fait(r,3,"стало") && apres_fait(r,3,"зникли") &&
        cible(r,"іграшок") && demande(r,"всього цілому") && entier(r,u) && entier(r,w) &&
        entier(r,x[3].valeur) && ir_controle(g,u,'=',v)) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return NULL;
        RefIR initial=ir_calcul(g,v,'+',w);
        *a=retirer(r,multiplier_par(r,initial,k),x[3].valeur);
        *b=ir_calcul(g,*a,'+',initial);
        *motif="Ajouter encore l’effectif initial après application du multiplicateur.";
        return "Чи множник задає нову кількість собак, а не приріст?";
    }
    return NULL;
}

static const char *ecarts(const Releve *r, RefIR *a, RefIR *b, const char **motif)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR u=x->valeur,v=x[1].valeur,w=x[2].valeur;
    if (r->n==3 && ir_est(x->forme,"відсотків відсотки %") && !strcmp(x[1].forme,"%") &&
        x[2].devise && avant_fait(r,0,"зарплата") && avant_fait(r,1,"вищою") &&
        avant_fait(r,1,"зросла") && avant_fait(r,2,"більше") && avant_fait(r,2,"одночасно") &&
        demande(r,"загальну") && demande(r,"зарплату")) {
        RefIR petit=partager(r,w,centieme(r,r->un,u,HAUSSE));
        RefIR autre=centieme(r,w,u,BAISSE);
        *a=centieme(r,ir_calcul(g,w,'+',petit),v,HAUSSE);
        *b=centieme(r,ir_calcul(g,w,'+',autre),v,HAUSSE);
        *motif="Supposer deux hausses de même taux et calculer l’écart initial sur le salaire supérieur.";
        return "За однакових відсотків підвищення чи рахувати початкову різницю від меншої зарплати?";
    }
    if (r->n==2 && periode(x->forme)==AN && periode(x[1].forme)==AN &&
        avant_fait(r,0,"старший старша") && avant_fait(r,0,"тому") &&
        avant_fait(r,1,"старший старша") && avant_fait(r,1,"половину") &&
        avant_fait(r,1,"віку") && avant_fait(r,1,"має") && cible(r,"років") &&
        entier(r,u) && entier(r,v)) {

        /* Deux durées en lettres. Les lire séparément de part et d'autre du point. */
        unsigned fin=0;
        while (fin<x->debut && strcmp(mot_recit(r->c,fin),".")) ++fin;
        if (fin==x->debut) return NULL;
        unsigned avance=effectif_avant(r,0,fin,"роки років рік");
        unsigned delta=effectif_avant(r,fin+1,x->debut,"роки років рік");
        if (!avance || !delta) return NULL;
        RefIR passe=nombre(r,delta);
        RefIR avant=retirer(r,v,passe);
        RefIR moitie=partager(r,avant,nombre(r,2));
        RefIR second=ir_calcul(g,ir_calcul(g,moitie,'+',u),'+',passe);
        *a=v;
        *b=ir_calcul(g,second,'+',nombre(r,avance));
        *motif="Recalculer l’âge déjà donné. Deux valeurs différentes révèlent une contradiction.";
        return "Чи залишити прямо вказаний вік замість повторного обчислення?";
    }
    if (r->n==2 && avant_fait(r,0,"та і") && avant_fait(r,0,"сусідка сусід") &&
        avant_fait(r,0,"з'їдають їдять") && !strcmp(mot_recit(r->c,x->debut-1),"по") &&
        avant_fait(r,1,"день") && x[1].debut>r->question && periode(x[1].forme)==JOUR &&
        demande(r,"вони") && demande(r,"з'їдять") &&
        meme_nom(mot_recit(r->c,r->question+1),x->nom) &&
        entier(r,u) && entier(r,v)) {
        *a=ir_calcul(g,multiplier_par(r,u,2),'*',v);
        *b=ir_calcul(g,ir_calcul(g,u,'+',r->un),'*',v);
        *motif="Attribuer arbitrairement une seule unité par jour à la seconde personne.";
        return "Чи обидві людини щодня з’їдають однакову кількість?";
    }
    if (r->n==3 && meme_nom(x->forme,"очко") && meme_nom(x[1].forme,"очко") &&
        meme_nom(x[2].forme,"очко") && avant_fait(r,0,"першій") && avant_fait(r,0,"грі") &&
        avant_fait(r,1,"набрала набрав") && avant_fait(r,2,"менше") &&
        avant_fait(r,2,"другій") && apres_fait(r,2,"менше") && apres_fait(r,2,"першій") &&
        demande(r,"загалом") && demande(r,"очок") && demande(r,"обох") &&
        entier(r,u) && entier(r,v) && entier(r,w)) {
        const char *premier=mot_recit(r->c,(int)x[2].debut-3);
        const char *autre=mot_recit(r->c,(int)x[1].debut-3);
        if (!*premier || !*autre || !strcmp(premier,autre) || !avant_fait(r,0,premier) ||
            !apres_fait(r,2,autre) || !demande(r,premier) || demande(r,autre)) return NULL;
        RefIR score=retirer(r,u,v);
        RefIR second=retirer(r,score,w);
        *a=ir_calcul(g,u,'+',second);
        *b=ir_calcul(g,score,'+',second);
        *motif="Remplacer le premier score du joueur demandé par celui de son adversaire.";
        return "Чи додати очки тієї самої людини в обох іграх?";
    }
    if (r->n==3 && x->devise && x->devise==x[1].devise && meme_nom(x[2].forme,"раз") &&
        avant_fait(r,0,"першій") && avant_fait(r,0,"програв програла") &&
        avant_fait(r,1,"другій") && avant_fait(r,1,"виграв виграла") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"удвічі вдвічі") &&
        avant_fait(r,2,"третій") && avant_fait(r,2,"програв програла") &&
        apres_fait(r,2,"виграв виграла") && apres_fait(r,2,"другій") &&
        demande(r,"програв програла") && demande(r,"середньому")) {
        RefIR doublee=multiplier_par(r,u,2);
        RefIR gain=ir_calcul(g,doublee,'+',v);
        RefIR perte=ir_calcul(g,u,'+',ir_calcul(g,gain,'*',w));
        RefIR autre=ir_calcul(g,u,'+',ir_calcul(g,doublee,'*',w));
        RefIR courses=nombre(r,3);
        *a=partager(r,retirer(r,perte,gain),courses);
        *b=partager(r,retirer(r,autre,gain),courses);
        *motif="Omettre le supplément du deuxième gain dans la base de la troisième perte.";
        return "Чи обчислити третій програш від повного виграшу в другій гонці?";
    }
    if (r->n==4 && x->devise && x->devise==x[1].devise && x->devise==x[2].devise &&
        x->devise==x[3].devise && avant_fait(r,0,"збирає зібрала") &&
        avant_fait(r,1,"більше") && avant_fait(r,1,"яка") && avant_fait(r,1,"збирає зібрала") &&
        avant_fait(r,2,"збирає зібрала") && avant_fait(r,3,"більше") && avant_fait(r,3,"яка") &&
        avant_fait(r,3,"збирає зібрала") && demande(r,"всі усі") && demande(r,"разом") &&
        demande(r,"грошей") && demande_nom(r,x->nom) && demande(r,"зібрали")) {
        RefIR dernier=x[3].valeur;
        RefIR paire=ir_calcul(g,v,'+',ir_calcul(g,v,'+',u));
        RefIR trois=ir_calcul(g,paire,'+',ir_calcul(g,dernier,'+',w));
        *a=ir_calcul(g,trois,'+',dernier);
        *b=ir_calcul(g,trois,'+',w);
        *motif="Remplacer le dernier don par l’écart entre les deux derniers dons.";
        return "Чи врахувати внесок останньої людини замість різниці між внесками?";
    }
    return NULL;
}

const char *examiner_relations(const Releve *r, RefIR *a, RefIR *b, const char **motif)
{
    const Composition *c=r->c;
    if (!r->n || r->nb_instants || r->centimes || strcmp(mot_recit(c,c->t.n-1),"?") ||
        contient(c,0,c->t.n-1,"? або приблизно можливо # мінус крім")) return NULL;
    for (unsigned i=0;i<c->t.n;++i)
        if (!strcmp(mot_recit(c,i),"не") && (strcmp(mot_recit(c,i+1),"потрібно") ||
            strcmp(mot_recit(c,i+2),"було"))) return NULL;
    for (unsigned i=0;i<r->n;++i)
        if (!ir_controle(&r->c->t.graphe,r->zero,'<',r->faits[i].valeur)) return NULL;
    const char *question=durees(r,a,b,motif);
    if (!question) question=groupes(r,a,b,motif);
    if (!question) question=ecarts(r,a,b,motif);
    return question;
}

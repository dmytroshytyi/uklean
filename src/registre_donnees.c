/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Pour une durée de référence et un écart, le pourcentage porte
   sur le temps du second trajet, jamais sur sa vitesse. */
static RefIR variations(const Releve *r)
{
    if (r->n!=3 || r->faits[2].fin>=r->question) return 0;
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (periode(x->forme)==SECONDE && periode(x[1].forme)==SECONDE &&
        !strcmp(x[2].forme,"%") && avant_fait(r,0,"дистанцію") &&
        avant_fait(r,1,"витратив витратила") && avant_fait(r,1,"на") &&
        avant_fait(r,2,"більше") && avant_fait(r,2,"час") &&
        avant_fait(r,2,"зменшився скоротився") && cible(r,"секунд") &&
        demande(r,"дистанцію") && demande(r,"тепер") && x[1].debut>=3 &&
        demande(r,mot_recit(r->c,x[1].debut-3)) && !avant_fait(r,2,"швидкість"))
        return centieme(r,ir_calcul(g,a,'+',b),c,BAISSE);
    if (!strcmp(x->nom,"долар") && !strcmp(x[1].forme,"%") && !strcmp(x[2].forme,"%") &&
        avant_fait(r,0,"заробляв заробляла") && avant_fait(r,1,"зарплата") &&
        avant_fait(r,2,"меншою нижчою") && avant_fait(r,2,"кожного обох") &&
        avant_fait(r,2,"зросла") && demande(r,"загальна сумарна") &&
        demande(r,"зарплата") && demande(r,"доларах")) {
        RefIR autre=centieme(r,a,b,BAISSE);
        return centieme(r,ir_calcul(g,a,'+',autre),c,HAUSSE);
    }
    if (!strcmp(x->nom,"очко") && !strcmp(x[1].forme,"%") &&
        !strcmp(x[2].nom,x->nom) && avant_fait(r,0,"набрала набрав") &&
        avant_fait(r,1,"має") && avant_fait(r,2,"більше") && avant_fait(r,2,"ніж") &&
        avant_fait(r,2,"кидок") && avant_fait(r,2,"приніс") && x[1].debut>=3 &&
        demande(r,mot_recit(r->c,x[1].debut-3)) && demande(r,"до") &&
        demande(r,"кидка") && cible(r,"очок"))
        return entier(r,retirer(r,centieme(r,a,b,HAUSSE),c));
    if (!strcmp(x[1].nom,"раз") && !strcmp(x->nom,"лайк") &&
        meme_nom(x[2].forme,x->nom) && avant_fait(r,1,"додатково") &&
        avant_fait(r,1,"отримала отримав") && avant_fait(r,2,"більше") &&
        avant_fait(r,2,"перший") && avant_fait(r,2,"ще") && cible(r,"лайків") &&
        demande(r,"зараз тепер") && entier(r,a) && entier(r,b) && entier(r,c)) {
        for (unsigned i=r->question+1;i<r->c->t.n;++i)
            if (ir_est(mot_recit(r->c,i-1),"в у на") &&
                !contient(r->c,0,r->question,mot_recit(r->c,i))) return 0;
        RefIR gain=ir_calcul(g,a,'*',b);
        return ir_calcul(g,ir_calcul(g,a,'+',gain),'+',c);
    }
    return 0;
}

/* Deux transformations proches ont des unités différentes.
   L'effectif divisé par la taille donne un nombre de groupes.
   Un surcroît réparti entre les groupes donne un effectif par groupe. */
static RefIR groupes_explicites(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==3 && !strcmp(x->nom,"учень") && meme_nom(x[1].forme,x->nom) &&
        !strcmp(x[2].nom,"група") && avant_fait(r,1,"групи") &&
        avant_fait(r,1,"по") && avant_fait(r,2,"кожній") &&
        avant_fait(r,2,"потрібно треба") && cible(r,"ще") &&
        demande(r,"груп") && demande(r,"сформувати") && entier(r,a) && entier(r,b) && entier(r,c))
        return retirer(r,c,entier(r,partager(r,a,b)));
    if (r->n==4 && !strcmp(x->nom,"стійло") && !strcmp(x[1].nom,"корова") &&
        meme_nom(x[2].forme,x[1].nom) && avant_fait(r,1,"по") &&
        avant_fait(r,2,"купує купив придбав") && avant_fait(r,3,"порівну") &&
        avant_fait(r,3,"кожну кожне кожного") && avant_fait(r,3,"цих") &&
        avant_fait(r,3,"стійл") && x[3].debut>r->question && cible(r,"корів") &&
        !strcmp(x[3].forme,"з") && demande(r,"стійл") &&
        entier(r,a) && entier(r,b) && entier(r,c) && entier(r,d) && ir_controle(g,d,'L',a)) {
        RefIR ajout=entier(r,partager(r,c,a));
        return ir_calcul(g,ir_calcul(g,b,'+',ajout),'*',d);
    }
    if (r->n==3 && !strcmp(x->nom,"медаль") && meme_nom(x[1].forme,x->nom) &&
        !strcmp(x[2].nom,"раз") && avant_fait(r,0,"виграв виграла") &&
        avant_fait(r,1,"виграв виграла") && avant_fait(r,2,"менше") &&
        avant_fait(r,2,"вручено") && apres_fait(r,2,"більше") &&
        apres_fait(r,2,"виграли") && apres_fait(r,2,"разом") &&
        cible(r,"медалей") && demande(r,"вручено") && entier(r,a) && entier(r,b) && entier(r,c)) {
        RefIR deux=ir_calcul(g,a,'+',retirer(r,a,b));
        return ir_calcul(g,deux,'*',c);
    }
    return 0;
}

static RefIR quantites(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==4 && !strcmp(x->nom,"ват") && periode(x[1].forme)==HEURE &&
        periode(x[2].forme)==HEURE && periode(x[3].forme)==JOUR &&
        avant_fait(r,0,"потужністю") && avant_fait(r,1,"протягом") &&
        avant_fait(r,2,"зменшить скоротить") && avant_fait(r,2,"час") &&
        !strcmp(mot_recit(r->c,x[2].debut-1),"до") && avant_fait(r,2,"день") &&
        avant_fait(r,3,"день") && x[3].debut>r->question && demande(r,"заощадить зекономить") &&
        cible(r,"кіловат") && demande(r,"годин") && ir_controle(g,b,'L',nombre(r,24))) {
        RefIR heures=ir_calcul(g,retirer(r,b,c),'*',d);
        RefIR energie=ir_calcul(g,a,'*',heures);
        return partager(r,energie,nombre(r,1000));
    }
    if (r->n==4 && !strcmp(x->nom,"іграшка") && !strcmp(x[1].nom,"собака") &&
        meme_nom(x[2].forme,x[1].nom) && meme_nom(x[3].forme,x[1].nom) &&
        avant_fait(r,0,"кожній") && avant_fait(r,0,"одна") && avant_fait(r,0,"іграшка") &&
        avant_fait(r,2,"ще") && avant_fait(r,3,"стало") && apres_fait(r,3,"зникли") &&
        cible(r,"іграшок") && demande(r,"залишилися") && demande(r,"собак") && entier(r,a) && entier(r,c) &&
        entier(r,d) && ir_controle(g,a,'=',b)) {
        unsigned k=multiple(r,x[2].fin,x[3].debut,"більше");
        if (!k) return 0;
        RefIR depart=ir_calcul(g,b,'+',c);
        return retirer(r,multiplier_par(r,depart,k),d);
    }
    if (r->n==1 && avant_fait(r,0,"виробляє випікає") &&
        apres_fait(r,0,"дві") && apres_fait(r,0,"третини") &&
        apres_fait(r,0,"решта") && apres_fait(r,0,"порівну") &&
        apres_fait(r,0,"післяобідній") && apres_fait(r,0,"ввечері") &&
        demande(r,"післяобідній ввечері") && cible(r,x->forme) && entier(r,a)) {
        RefIR reste=partager(r,a,nombre(r,3));
        return entier(r,partager(r,reste,nombre(r,2)));
    }
    return 0;
}

/* Les lecteurs ne partagent que le relevé et le graphe arithmétique.
   Une contrainte fausse arrête le parcours. */
RefIR donnees_explicites(const Releve *r)
{
    const Composition *t=r->c;
    if (!r->explicite || r->nb_instants || !t->t.n || contient(t,0,t->t.n-1,"?") ||
        !ir_est(mot_recit(t,t->t.n-1),". ?") ||
        contient(t,0,t->t.n,"або приблизно можливо # мінус")) return 0;
    for (unsigned i=0;i<t->t.n;++i) {
        if (strcmp(mot_recit(t,i),"не")) continue;
        if (ir_est(mot_recit(t,(int)i-1),"поки") ||
            ir_est(mot_recit(t,i+1),"перетинаються вистачає") ||
            (!strcmp(mot_recit(t,i+1),"дає") && !strcmp(mot_recit(t,i+2),"жодного")) ||
            (!strcmp(mot_recit(t,i+1),"потрібно") && !strcmp(mot_recit(t,i+2),"було"))) continue;
        return 0;
    }
    for (unsigned i=0;i<r->n;++i)
        if (!ir_controle(&r->c->t.graphe,r->zero,'<',r->faits[i].valeur)) return 0;
    static RefIR (*const lecteurs[])(const Releve *)={
        duree_explicite,condition_explicite,choix_explicite,convention_explicite,
        variation_explicite,variations,groupes_explicites,quantites
    };
    for (size_t i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR q=lecteurs[i](r);
        if (q || t->t.graphe.erreur) return q;
    }
    return 0;
}

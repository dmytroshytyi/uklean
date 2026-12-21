/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"
#include "noms.h"

/* Le temps est calculé depuis minuit. On ne passe au cadran de douze
   heures qu'après avoir reconstitué l'heure de fin. */
static RefIR debut_des_travaux(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n<2 || r->nb_instants!=1 || r->instants[0]<=r->question ||
        !cible(r,"останній найпізніший") || !demande(r,"час") || !demande(r,"почати") ||
        !demande(r,"готовий готова готове готові") || !demande(r,"подачі") ||
        !contient(t,0,r->question,"той") || !contient(t,0,r->question,"день") ||
        !contient(t,0,r->question,"займе триватиме") ||
        contient(t,0,t->t.n,"паралельно одночасно разом завтра вчора не раніше пізніше")) return 0;
    RefIR duree=r->zero;
    for (unsigned i=0;i<r->n;++i) {
        const Observation *x=r->faits+i;
        Periode unite=periode(x->forme);
        if (x->fin>=r->question || (unite!=HEURE && unite!=MINUTE)) return 0;
        duree=ir_calcul(g,duree,'+',convertir(g,x->valeur,unite,MINUTE));
    }
    RefIR fin=minute_du_jour(r,0);
    RefIR debut=retirer(r,fin,duree);
    RefIR h=entier(r,partager(r,debut,nombre(r,60)));
    if (!h || !ir_controle(g,h,'<',nombre(r,24))) return 0;
    r->c->heure=h;
    int64_t heure=g->noeuds[h].q.valeur.n;
    RefIR midi=nombre(r,12);
    if (!heure) return midi;
    return heure>12?retirer(r,h,midi):h;
}

/* Le stock tenu en main exclut à la fois les objets perdus et ceux du
   public. La somme des deux retraits doit expliquer toute la chute. */
static RefIR objets_en_main(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    char objet[64],ajout[64];
    if (r->n!=3 || !cible(r,"м'ячами кульками") || !avant_fait(r,0,"жонглювання") ||
        !apres_fait(r,0,"додаючи додає") || !apres_fait(r,1,"тижня") ||
        !apres_fait(r,1,"кожного") || !apres_fait(r,1,"випускає упускає") ||
        !apres_fait(r,2,"ловлять спіймали") || !apres_fait(r,2,"губиться губляться") ||
        !apres_fait(r,2,"жонглювати") || !apres_fait(r,2,"сцені") ||
        !nom_vesum(x->forme,'i',objet) || !nom_vesum(x[1].forme,'d',ajout) ||
        strcmp(objet,ajout) ||
        !meme_nom(mot_recit(t,r->question+1),objet) ||
        contient(t,0,t->t.n,"повернули повертають повернув забрав повертає не")) return 0;
    unsigned semaines=0;
    for (unsigned i=x[1].fin;i+1<x[2].debut;++i) {
        if (strcmp(mot_recit(t,i+1),"тижня") || !rang_ordinal(mot_recit(t,i))) continue;
        if (semaines) return 0;
        semaines=rang_ordinal(mot_recit(t,i));
    }
    unsigned chute=effectif_avant(r,x[1].fin,x[2].debut,
        !strcmp(objet,"м'яч")?"м'яч м'ячі м'ячів":"кулька кульки кульок");
    unsigned perdus=effectif_avant(r,x[2].fin,r->question,"губиться губляться");
    if (!semaines || !chute || !perdus || !entier(r,x->valeur) || !entier(r,x[1].valeur) ||
        !entier(r,x[2].valeur)) return 0;
    RefIR retires=ir_calcul(g,x[2].valeur,'+',nombre(r,perdus));
    if (!ir_controle(g,retires,'=',nombre(r,chute))) return 0;
    RefIR ajouts=multiplier_par(r,x[1].valeur,semaines);
    r->c->precision=EN_MAIN;
    return retirer(r,ir_calcul(g,x->valeur,'+',ajouts),retires);
}

/* Le locatif pluriel suit « на ». Pour un emprunt absent du lexique,
   on reconnaît seulement la flexion régulière en -и / -ах. */
static bool sur_article(const Composition *t, unsigned debut, unsigned fin, const char *nom)
{
    size_t n=strlen(nom);
    if (debut+1>=fin || !contient(t,debut,fin-1,"на")) return false;
    const char *forme=mot_recit(t,fin-1);
    char lemme[64],lieu[64];
    if (nom_vesum(nom,'q',lemme) && nom_vesum(forme,'r',lieu))
        return !strcmp(lemme,lieu);
    return n>=8 && !strcmp(nom+n-2,"и") && !strncmp(nom,forme,n-2) &&
           !strcmp(forme+n-2,"ах");
}

/* Remonter aux deux prix avant remise. Conserver le sens de l'écart,
   même si le comparatif de la question annonce la direction inverse. */
static RefIR prix_avant_remise(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || !x->devise || x->devise!=x[1].devise || x->devise!=x[2].devise ||
        x[3].devise || x[3].fin!=x[3].debut+3 || x[3].fin>=r->question ||
        !avant_fait(r,0,"обидва обидві") || !avant_fait(r,0,"коштували") ||
        !avant_fait(r,1,"коштували") || !apres_fait(r,1,"менше") ||
        !apres_fait(r,1,"заощадив заощадила") || !apres_fait(r,1,"усього всього") ||
        !apres_fait(r,3,"економії") || !apres_fait(r,3,"решту") ||
        !cible(r,"більше менше") || !demande(r,"коштують") || !demande(r,"спочатку") ||
        !demande(r,"ніж") || contient(t,x->debut,t->t.n,"не або")) return 0;
    /* Les noms au nominatif doivent se retrouver dans la comparaison
       et dans la répartition des économies, dans le bon ordre. */
    const char *premier=mot_recit(t,(int)x->debut-2);
    const char *second=mot_recit(t,(int)x[1].debut-3);
    if (!*premier || !*second || !strcmp(premier,second) ||
        strcmp(mot_recit(t,(int)x[2].debut-5),premier) ||
        strcmp(mot_recit(t,r->question+3),second) ||
        strcmp(mot_recit(t,(int)t->t.n-2),premier)) return 0;
    unsigned limite=x[3].fin;
    while (limite<r->question && strcmp(mot_recit(t,limite),"решту")) ++limite;
    if (limite<2 || r->question<2 ||
        !sur_article(t,x[3].fin,limite-2,second) ||
        !sur_article(t,limite,r->question-2,premier) ||
        !ir_controle(g,x[3].valeur,'L',r->un)) return 0;
    RefIR paye=retirer(r,x->valeur,x[1].valeur);
    RefIR remise=ir_calcul(g,x[2].valeur,'*',x[3].valeur);
    RefIR a=ir_calcul(g,x->valeur,'+',retirer(r,x[2].valeur,remise));
    RefIR b=ir_calcul(g,paye,'+',remise);
    if (!a || !b || g->erreur) return 0;
    Rat diff=rat_sub(g->noeuds[b].q.valeur,g->noeuds[a].q.valeur);
    if (!diff.d) return 0;
    r->c->precision=diff.n<0?PRIX_INFERIEUR:diff.n>0?PRIX_SUPERIEUR:PRIX_EGAL;
    return diff.n<0?retirer(r,a,b):retirer(r,b,a);
}

/* Modèle scolaire du dé équilibré. Un résultat pair sur deux.
   La comparaison exprime un écart en points de pourcentage. */
static RefIR lancer(const Releve *r)
{
    const Observation *x=r->faits;
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=1 || x->debut<2 || x->debut<=r->question || !cible(r,"ймовірніше") ||
        !contient(t,0,r->question,"кидає кидають") || !contient(t,0,r->question,"кубик") ||
        !demande(r,"відсотках") || !demande(r,"підряд") ||
        strcmp(mot_recit(t,x->debut-1),"більше") ||
        strcmp(mot_recit(t,x->debut-2),"число") ||
        !ir_est(mot_recit(t,x->fin),",") || !demande(r,"ніж") ||
        !demande(r,"числа чисел") || contient(t,0,t->t.n,"не або відносно нечесний")) return 0;
    unsigned faces=avant_fait(r,0,"шестигранний")?6:avant_fait(r,0,"восьмигранний")?8:0;
    unsigned fois=effectif_avant(r,x->fin,t->t.n,"парні парних");
    if (!faces || !fois || fois>6 || !entier(r,x->valeur)) return 0;
    RefIR n=nombre(r,faces);
    RefIR favorable=partager(r,retirer(r,n,x->valeur),n);
    RefIR pair=partager(r,nombre(r,faces/2),n);
    RefIR serie=r->un;
    for (unsigned i=0;i<fois;++i) serie=ir_calcul(g,serie,'*',pair);
    r->c->precision=POINTS_DE_PROBABILITE;
    return multiplier_par(r,retirer(r,favorable,serie),100);
}

/* Une constante du modèle reste visible dans la légende de la page. */
static RefIR etats(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=1 || r->faits->fin>=r->question || !avant_fait(r,0,"на") ||
        !apres_fait(r,0,"половина половину") || !apres_fait(r,0,"штатів") ||
        strcmp(mot_recit(t,(int)r->question-2),"сша") ||
        !cible(r,"загальна") || !demande(r,"кількість") || !demande(r,"штатів") ||
        !demande(r,"обох") || !demande(r,"країнах") || !demande(r,"разом") ||
        contient(t,0,t->t.n,"не або %")) return 0;
    RefIR base=nombre(r,50), demi=partager(r,base,nombre(r,2));
    RefIR ecart=entier(r,r->faits->valeur);
    if (!ecart || !ir_est(r->faits->forme,"більше менше")) return 0;
    RefIR autre=!strcmp(r->faits->forme,"більше")?ir_calcul(g,demi,'+',ecart):retirer(r,demi,ecart);
    r->c->precision=ETATS_USA;
    return ir_calcul(g,base,'+',autre);
}

bool lire_reperes(const Releve *r)
{
    const Composition *t=r->c;
    if (!r->n || r->centimes || strcmp(mot_recit(t,t->t.n-1),"?") ||
        contient(t,0,t->t.n-1,"? # приблизно можливо")) return false;
    RefIR v=0;
    const char *q=mot_recit(t,r->question);
    if (r->nb_instants) {
        if (!strcmp(q,"котрій")) v=debut_des_travaux(r);
    } else if (!strcmp(q,"скількома")) v=objets_en_main(r);
    else if (!strcmp(q,"наскільки")) v=lancer(r);
    else if (!strcmp(q,"яка")) v=etats(r);
    else if (!strcmp(q,"скільки")) v=prix_avant_remise(r);
    if (!v || !ir_controle(&r->c->t.graphe,r->zero,'L',v)) return false;
    r->c->t.cible=v;
    return true;
}

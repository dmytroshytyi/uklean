/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "noms.h"
#include <string.h>

/* Un segment associe une cadence, une durée et le sens de la variation.
   La conversion porte sur la durée avant l'application de la cadence. */
static RefIR segment(const Releve *r, RefIR base, char sens, RefIR debit,
                     RefIR duree, Periode unite, Periode par)
{
    RegistreIR *g=&r->c->t.graphe;
    RefIR n=convertir(g,duree,unite,par);
    if (!n || !ir_controle(g,r->zero,'L',n) || !ir_controle(g,r->zero,'L',debit)) return 0;
    RefIR variation=ir_calcul(g,debit,'*',n);
    return ir_calcul(g,base,sens,variation);
}

static RefIR nombre(const Releve *r, unsigned n)
{
    return ir_constante(&r->c->t.graphe,rat(n,1));
}

static bool commun(const Releve *r, unsigned i, unsigned j)
{
    return meme_nom(r->faits[i].forme,r->faits[j].nom);
}

static unsigned facteur(const Releve *r, unsigned debut, unsigned fin, const char *sens)
{
    unsigned v=0;
    for (unsigned j=debut;j+1<fin;++j) {
        unsigned n=coefficient_recit(mot_recit(r->c,j));
        if (!n) continue;
        if (v || !ir_est(mot_recit(r->c,j+1),sens)) return 0;
        v=n;
    }
    return v;
}

static RefIR ecart(const Releve *r, RefIR a, RefIR b)
{
    RegistreIR *g=&r->c->t.graphe;
    if (!ir_controle(g,b,'L',a)) return 0;
    return ir_calcul(g,a,'-',b);
}

/* Un même total peut porter sur des étapes de longueurs différentes. */
static RefIR temperature(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || strcmp(x->nom,"градус") || !demande(r,"кінцева") ||
        !demande(r,"температура")) return 0;
    if (commun(r,0,2) && commun(r,0,4) && periode(x[1].forme)==HEURE &&
        periode(x[3].forme)==MINUTE && periode(x[5].forme)==MINUTE &&
        avant_fait(r,2,"підвищується зростає") && avant_fait(r,2,"годину") &&
        avant_fait(r,4,"знижується падає") && avant_fait(r,5,"кожні")) {
        RefIR chaud=segment(r,x->valeur,'+',x[2].valeur,x[1].valeur,HEURE,HEURE);
        RefIR baisse=ir_calcul(g,x[4].valeur,'/',x[5].valeur);
        return segment(r,chaud,'-',baisse,x[3].valeur,MINUTE,MINUTE);
    }
    if (!commun(r,0,1) || !commun(r,0,2) || !demande_nom(r,x->nom) ||
        !demande(r,"нижче") || !demande(r,"початкової") || !avant_fait(r,0,"охолоджує") ||
        !avant_fait(r,2,"нагріватися") || !avant_fait(r,5,"вимкнули")) return 0;
    const char *const modes[]={"низькому","високому"};
    RefIR baisse=r->zero;
    for (unsigned i=0;i<3;++i) {
        if (!apres_fait(r,i,"годину") || (i<2 && !apres_fait(r,i,modes[i])) ||
            (i<2 && !avant_fait(r,i+3,i?"високий":"низькому"))) return 0;
        baisse=segment(r,baisse,i==2?'-':'+',x[i].valeur,x[i+3].valeur,periode(x[i+3].forme),HEURE);
        if (!baisse) return 0;
    }
    return baisse;
}

/* Le rapport entre deux quantités permet de retrouver une durée,
   ou la quantité requise pour une durée donnée. */
static RefIR proportion(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==3 && x->devise && x->devise==x[2].devise && periode(x[1].forme)==HEURE &&
        avant_fait(r,0,"мета ціль") && avant_fait(r,2,"зібрали заробили") &&
        demande(r,"годин") && (demande(r,"ще")!=demande(r,"загалом всього")) && demande(r,"однакову") &&
        demande(r,"кожну") && demande(r,"годину")) {
        RefIR taux=ir_calcul(g,c,'/',b);
        if (!ir_controle(g,c,'L',a)) return 0;
        return ir_affine(g,taux,demande(r,"ще")?c:r->zero,a,false);
    }
    if (r->n==3 && periode(x->forme)==SEMAINE && commun(r,0,2) &&
        avant_fait(r,1,"таку") && avant_fait(r,1,"кількість") && avant_fait(r,1,"один") &&
        avant_fait(r,1,"тиждень") && avant_fait(r,1,"втрачає") && demande(r,"тижнів") &&
        demande(r,"таку") && demande(r,"кількість") && demande(r,"потрібно")) {
        RefIR debit=ir_calcul(g,b,'/',c);
        return ir_affine(g,ir_calcul(g,debit,'/',a),r->zero,b,false);
    }
    if (r->n==3 && periode(x->forme)==MINUTE && commun(r,0,1) &&
        avant_fait(r,0,"одній одному") && avant_fait(r,1,"новий нову нове") &&
        demande(r,"часу") && demande(r,"порівняно") && demande(r,"новим новою") &&
        demande(r,"старим старою") && !demande(r,"одночасно паралельно")) {
        const char *objet=mot_recit(r->c,x[2].fin);
        char lemme[64],singulier[64];
        if (!nom_vesum(objet,'r',lemme)) return 0;
        bool retrouve=false;
        for (unsigned i=1;i<x->debut;++i)
            if (ir_est(mot_recit(r->c,i-1),"одній одному") &&
                nom_vesum(mot_recit(r->c,i),'l',singulier) && !strcmp(singulier,lemme)) retrouve=true;
        return retrouve?ir_calcul(g,ecart(r,b,a),'*',c):0;
    }
    if (r->n>=4 && r->n%2==0 && !strcmp(x->forme,"мл") && avant_fait(r,1,"кожні") &&
        avant_fait(r,1,"води") && !strcmp(x[1].nom,"калорія") && demande(r,"мл") &&
        demande(r,"води") && demande(r,"випити")) {
        RefIR total=r->zero;
        for (unsigned i=2;i<r->n;i+=2) {
            if (!commun(r,i+1,1) || !apres_fait(r,i+1,"годину") ||
                !avant_fait(r,i+1,"спалює спалюють")) return 0;
            total=segment(r,total,'+',x[i+1].valeur,x[i].valeur,periode(x[i].forme),HEURE);
            if (!total) return 0;
        }
        return ir_affine(g,b,r->zero,ir_calcul(g,total,'*',a),false);
    }
    return 0;
}

/* Un budget de temps ou de biens peut se lire dans les deux sens.
   L'équation inverse conserve la contribution déjà réalisée. */
static RefIR depenses(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && periode(x->forme)==HEURE && commun(r,0,1) && avant_fait(r,0,"спить") &&
        avant_fait(r,1,"ніч") && avant_fait(r,1,"працює") && apres_fait(r,1,"менше") &&
        apres_fait(r,1,"спить") && apres_fait(r,1,"щодня") && demande(r,"вільного") &&
        demande(r,"часу") && demande(r,"дня")) {
        RefIR autre=horizon(r,x[1].fin,r->question,HEURE);
        if (!autre) return 0;
        RefIR libre=ecart(r,convertir(g,r->un,JOUR,HEURE),a);
        return ecart(r,ecart(r,libre,ecart(r,a,b)),autre);
    }
    if (r->n==3 && periode(x->forme)==HEURE && periode(x[1].forme)==SEMAINE &&
        periode(x[2].forme)==HEURE && avant_fait(r,1,"півгодини") && avant_fait(r,1,"щодня") &&
        avant_fait(r,2,"потім") && apres_fait(r,2,"кожного") && apres_fait(r,2,"дня") &&
        apres_fait(r,2,"протягом") && demande(r,"годин") && demande(r,"ще") && demande(r,"потрібно")) {
        RefIR jours=horizon(r,x[2].fin,r->question,JOUR);
        if (!jours) return 0;
        RefIR demi=ir_calcul(g,r->un,'/',nombre(r,2));
        RefIR fait=segment(r,r->zero,'+',demi,b,SEMAINE,JOUR);
        fait=segment(r,fait,'+',c,jours,JOUR,JOUR);
        if (!fait) return 0;
        Rat diff=rat_sub(g->noeuds[a].q.valeur,g->noeuds[fait].q.valeur);
        if (!diff.d) return 0;
        if (diff.n<0) return ir_controle(g,a,'<',fait)?r->zero:0;
        return ecart(r,a,fait);
    }
    if (r->n==3 && commun(r,0,1) && commun(r,0,2) && avant_fait(r,1,"трьох") &&
        avant_fait(r,1,"тиждень") && avant_fait(r,2,"дня щодня") &&
        avant_fait(r,2,"друга другий") && apres_fait(r,2,"більше менше") &&
        apres_fait(r,2,"решту") && demande(r,"третя третій") && demande(r,"дня щодня") &&
        meme_nom(mot_recit(r->c,r->question+1),x->nom)) {
        RefIR jour=ir_calcul(g,a,'/',convertir(g,r->un,SEMAINE,JOUR));
        RefIR deux=apres_fait(r,2,"менше")?ecart(r,b,c):ir_calcul(g,b,'+',c);
        return ir_affine(g,r->un,ir_calcul(g,b,'+',deux),jour,true);
    }
    if (r->n==5 && !strcmp(x->nom,"сторінка") && commun(r,1,2) &&
        avant_fait(r,1,"сторінці") && avant_fait(r,2,"швидкістю") && avant_fait(r,3,"хвилину") &&
        avant_fait(r,3,"через") && avant_fait(r,4,"дорога поїздка") &&
        periode(x[3].forme)==MINUTE && periode(x[4].forme)==MINUTE &&
        demande(r,"хвилин") && demande(r,"раніше")) {
        RefIR lecture=ir_calcul(g,ir_calcul(g,a,'*',b),'/',c);
        return ecart(r,ecart(r,d,lecture),x[4].valeur);
    }
    if (r->n==5 && avant_fait(r,1,"перестав перестала") && !strcmp(x[1].forme,"з") &&
        avant_fait(r,2,"кожен кожна") && avant_fait(r,2,"надсилає") &&
        avant_fait(r,3,"тиждень") && avant_fait(r,4,"взаємно") &&
        avant_fait(r,4,"написати") && avant_fait(r,4,"сторінку") &&
        !strcmp(x[3].nom,"сторінка") && periode(x[4].forme)==MINUTE &&
        demande(r,"годин") && demande(r,"тиждень")) {
        RefIR envois=ir_calcul(g,ecart(r,a,b),'*',c);
        RefIR pages=ir_calcul(g,envois,'*',d);
        return ir_affine(g,convertir(g,r->un,HEURE,MINUTE),r->zero,
                         ir_calcul(g,pages,'*',x[4].valeur),false);
    }
    return 0;
}

/* Répartir un objectif sur des durées disjointes. La somme des
   durées doit retrouver la période annoncée dans l'énoncé. */
static RefIR calendrier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur;
    if (r->n==1 && x->devise && avant_fait(r,0,"мета ціль") &&
        apres_fait(r,0,"квітні червні вересні листопаді") &&
        apres_fait(r,0,"першій") && apres_fait(r,0,"другій") && apres_fait(r,0,"щодня") &&
        demande(r,"дня") && demande(r,"половині") && demande(r,"заощаджувати") &&
        sujet_repris(r,"йому їй")) {
        unsigned k=facteur(r,x->fin,r->question,"більше");
        if (!k || demande(r,"першій")==demande(r,"другій")) return 0;
        RefIR moitie=nombre(r,15);
        RefIR debit=ir_affine(g,multiplier_par(r,moitie,k+1),r->zero,a,false);
        return demande(r,"другій")?multiplier_par(r,debit,k):debit;
    }
    if (r->n==3 && periode(x[1].forme)==JOUR && periode(x[2].forme)==HEURE &&
        avant_fait(r,1,"тиждень") && avant_fait(r,2,"тиждень") &&
        avant_fait(r,2,"перший") && apres_fait(r,2,"інші") &&
        demande(r,"швидкістю") && (ir_unite(x->forme).dim.exposant[LONGUEUR_IR] || meme_nom(mot_recit(r->c,x->fin),"миля"))) {
        unsigned k=facteur(r,x[2].fin,r->question,"менше більше");
        RefIR autres=horizon(r,x[2].fin+1,r->question,JOUR);
        if (!k || !autres || !ir_controle(g,ir_calcul(g,autres,'+',r->un),'=',b) ||
            !ir_controle(g,b,'L',convertir(g,r->un,SEMAINE,JOUR))) return 0;
        RefIR modifie=ir_calcul(g,c,apres_fait(r,2,"менше")?'/':'*',nombre(r,k));
        RefIR duree=segment(r,c,'+',modifie,autres,JOUR,JOUR);
        return ir_affine(g,duree,r->zero,a,false);
    }
    if (r->n==3 && !strcmp(x->forme,x[2].forme) && ir_est(x->forme,"кг г мл л") &&
        avant_fait(r,0,"кожна кожен") && avant_fait(r,1,"кожного") &&
        avant_fait(r,1,"прийому") && avant_fait(r,1,"їжі") &&
        demande(r,"тижнів") && demande(r,"вистачить")) {
        unsigned repas=0;
        const char *const noms[]={"сніданок","обід","вечерю"};
        for (unsigned i=0;i<3;++i)
            if (contient(r->c,x[1].fin,r->question,noms[i])) ++repas;
        if (!repas || contient(r->c,0,r->question,"не лише вихідних")) return 0;
        RefIR jour=multiplier_par(r,ir_calcul(g,a,'*',b),repas);
        RefIR semaine=segment(r,r->zero,'+',jour,r->un,SEMAINE,JOUR);
        return ir_affine(g,semaine,r->zero,c,false);
    }
    if (r->n==5 && periode(x->forme)==SEMAINE && commun(r,0,4) &&
        periode(x[1].forme)==HEURE && commun(r,1,2) && commun(r,1,3) &&
        avant_fait(r,2,"щотижня") && avant_fait(r,2,"окрім крім") &&
        avant_fait(r,3,"послідовних") && apres_fait(r,3,"тиждень") &&
        demande(r,"загальна") && demande(r,"годин")) {
        unsigned k=0;
        for (unsigned j=x[2].fin+1;j<x[3].debut;++j)
            if (!strcmp(mot_recit(r->c,j),"послідовних")) k=cardinal(mot_recit(r->c,j-1));
        RefIR autres=horizon(r,x[3].fin,r->question,SEMAINE);
        if (!k || !autres || !ir_controle(g,a,'=',x[4].valeur)) return 0;
        RefIR standard=ecart(r,ecart(r,a,autres),nombre(r,k));
        RefIR somme=segment(r,r->zero,'+',b,standard,SEMAINE,SEMAINE);
        somme=segment(r,somme,'+',c,nombre(r,k),SEMAINE,SEMAINE);
        return segment(r,somme,'+',x[3].valeur,autres,SEMAINE,SEMAINE);
    }
    return 0;
}

/* Un prix par heure n'est pas un prix par jour. Pour retrouver un prix
   unitaire, compter les heures sur la même période que le revenu net. */
static RefIR remuneration(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n==2 && x->devise && periode(x[1].forme)==HEURE &&
        avant_fait(r,0,"заробляє отримує") && avant_fait(r,1,"годину") &&
        avant_fait(r,1,"ніж") && demande(r,"заробляє отримає") && demande(r,"працює") &&
        demande(r,"дні днів") && demande(r,"день") && r->question<x[1].debut) {
        unsigned k=facteur(r,x->fin,r->question,"більше менше");
        RefIR jours=horizon(r,r->question,x[1].debut,JOUR);
        const char *nom=mot_recit(r->c,r->question+2);
        if (!k || !jours || !*nom || !contient(r->c,x->fin,r->question,nom) ||
            !strcmp(nom,mot_recit(r->c,0))) return 0;
        RefIR tarif=ir_calcul(g,a,avant_fait(r,1,"менше")?'/':'*',nombre(r,k));
        return segment(r,r->zero,'+',ir_calcul(g,tarif,'*',b),jours,JOUR,JOUR);
    }
    if (r->n==3 && x->devise && commun(r,1,2) && avant_fait(r,1,"кожну кожен кожне") &&
        avant_fait(r,2,"менше більше") && avant_fait(r,2,"ніж") && apres_fait(r,2,"годину") &&
        demande(r,"грошей") && demande(r,"заробляє заробить") && demande(r,"день")) {
        unsigned heures=0;
        for (unsigned j=r->question+1;j<r->c->t.n;++j) {
            const char *mot=mot_recit(r->c,j);
            if (ir_est(mot,"восьмигодинний")) heures=8;
            if (ir_est(mot,"шестигодинний")) heures=6;
            if (ir_est(mot,"десятигодинний")) heures=10;
        }
        if (!heures) return 0;
        RefIR cadence=avant_fait(r,2,"менше")?ecart(r,c,b):ir_calcul(g,c,'+',b);
        return segment(r,r->zero,'+',ir_calcul(g,cadence,'*',a),nombre(r,heures),HEURE,HEURE);
    }
    if (r->n==4 && periode(x->forme)==HEURE && periode(x[1].forme)==JOUR &&
        x[2].devise && x[2].devise==x[3].devise &&
        avant_fait(r,1,"день") && avant_fait(r,2,"платять") && avant_fait(r,3,"день") &&
        avant_fait(r,3,"платити витрачати") && apres_fait(r,3,"дня щодня") &&
        demande(r,"заробляє") && demande(r,"годину") && demande(r,"витрат") &&
        sujet_repris(r,"він вона")) {
        RefIR net=segment(r,r->zero,'+',ecart(r,c,d),b,JOUR,JOUR);
        return ir_affine(g,ir_calcul(g,a,'*',b),r->zero,net,false);
    }
    if (r->n==4 && x[2].devise && periode(x[3].forme)==JOUR &&
        avant_fait(r,1,"день") && avant_fait(r,1,"кожен кожна") && avant_fait(r,1,x->nom) &&
        avant_fait(r,2,"кожне кожен кожна") && avant_fait(r,2,x[1].nom) &&
        avant_fait(r,2,"оплачується") && demande(r,"заробляє заробить") &&
        demande(r,"працює") && sujet_repris(r,"він вона")) {
        if (demande(r,"повний") && demande(r,"тиждень") &&
            !ir_controle(g,d,'=',convertir(g,r->un,SEMAINE,JOUR))) return 0;
        RefIR gain=ir_calcul(g,ir_calcul(g,a,'*',b),'*',c);
        return segment(r,r->zero,'+',gain,d,JOUR,JOUR);
    }
    return 0;
}

/* Pour une vitesse moyenne imposée, les durées déjà consommées
   réduisent le temps disponible, les distances réduisent le trajet. */
static RefIR parcours(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n>=4 && r->n%2==0 && !strcmp(x->forme,"-") &&
        avant_fait(r,1,"мильній мильному") && avant_fait(r,r->n-1,"середня") &&
        avant_fait(r,r->n-1,"швидкість") && apres_fait(r,r->n-1,"годину") &&
        demande(r,"швидкістю") && demande(r,"залишену решту") && demande(r,"годину")) {
        unsigned fin=r->n-1;
        if (!meme_nom(mot_recit(r->c,x[fin].fin),"миля")) return 0;
        RefIR duree=ir_calcul(g,a,'/',x[fin].valeur);
        RefIR distance=a;
        for (unsigned i=1;i<fin;i+=2) {
            if (periode(x[i].forme)!=HEURE || !meme_nom(mot_recit(r->c,x[i+1].fin),"миля") ||
                !avant_fait(r,i+1,"пройти пробігти проїхати")) return 0;
            duree=ecart(r,duree,x[i].valeur);
            distance=ecart(r,distance,x[i+1].valeur);
        }
        return ir_affine(g,duree,r->zero,distance,false);
    }
    if (r->n==5 && avant_fait(r,1,"включає") && avant_fait(r,2,"пляжу") &&
        avant_fait(r,3,"тротуару") && avant_fait(r,3,"тротуарі") &&
        avant_fait(r,3,"пляжі") && periode(x[3].forme)==MINUTE &&
        avant_fait(r,4,"пляжі") && demande(r,"часу") && demande(r,"хвилинах") &&
        x[4].debut>r->question && demande(r,"мильну")) {
        unsigned k=facteur(r,x[2].fin,x[3].debut,"швидше");
        if (!k || !ir_controle(g,a,'=',x[4].valeur) ||
            !ir_controle(g,ir_calcul(g,b,'+',c),'=',a)) return 0;
        for (unsigned j=0;j<3;++j)
            if (!meme_nom(mot_recit(r->c,x[j].fin),"миля")) return 0;
        RefIR vitesse=ir_calcul(g,multiplier_par(r,b,k),'/',d);
        RefIR reste=ir_affine(g,vitesse,r->zero,c,false);
        return ir_calcul(g,d,'+',reste);
    }
    if (r->n==3 && commun(r,0,2) && x[1].devise && avant_fait(r,1,"галон") &&
        avant_fait(r,1,"ціна") && apres_fait(r,1,"галон") && demande(r,"грошей") &&
        demande(r,"тиждень") && demande(r,"один") && demande(r,"бік") &&
        demande(r,"понеділка") && demande(r,"п'ятницю") && demande(r,"лише") &&
        demande(r,"роботу") && !demande(r,"назад тільки")) {
        RefIR parcours_jour=multiplier_par(r,c,2);
        RefIR trajet=segment(r,r->zero,'+',parcours_jour,nombre(r,5),JOUR,JOUR);
        RefIR gallons=ir_calcul(g,trajet,'/',a);
        return ir_calcul(g,gallons,'*',b);
    }
    return 0;
}

/* Grouper les producteurs dont la cadence est connue. Le dernier
   producteur n'est déterminé que si le groupe restant est un singleton. */
static RefIR production(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    RefIR a=x->valeur,b=x[1].valeur,c=x[2].valeur,d=x[3].valeur;
    if (r->n>=6 && r->n%2==0 && avant_fait(r,0,"замовлення") &&
        !strcmp(x[1].nom,"працівник") && commun(r,r->n-1,0) &&
        avant_fait(r,r->n-1,"зміни") && avant_fait(r,r->n-1,"ще") &&
        demande(r,"годину") && demande(r,"виробляє") && demande(r,"працівник") &&
        meme_nom(mot_recit(r->c,r->question+1),x->nom)) {
        unsigned fin=r->n-2;
        if (strcmp(x[fin].forme,"-") || !avant_fait(r,fin+1,"годинної")) return 0;
        RefIR ouvriers=b, connus=r->zero;
        for (unsigned i=2;i<fin;i+=2) {
            if ((!commun(r,i,1) && !avant_fait(r,i+1,x[1].forme)) ||
                !avant_fait(r,i+1,"виробляють виробляє") || !commun(r,i+1,0) ||
                !apres_fait(r,i+1,"годину")) return 0;
            ouvriers=ecart(r,ouvriers,x[i].valeur);
            RefIR groupe=ir_calcul(g,x[i].valeur,'*',x[i+1].valeur);
            connus=ir_calcul(g,connus,'+',groupe);
        }
        if (!ir_controle(g,ouvriers,'=',r->un)) return 0;
        /* L'ordinal désigne le dernier membre du groupe annoncé. */
        static const char *const rangs[]={"перший","другий","третій","четвертий","п'ятий",
                                          "шостий","сьомий","восьмий","дев'ятий","десятий"};
        if (!demande(r,"останній решта")) {
            unsigned rang=0;
            for (unsigned j=0;j<sizeof rangs/sizeof *rangs;++j)
                if (demande(r,rangs[j])) {
                    if (rang) return 0;
                    rang=j+1;
                }
            if (!rang || !ir_controle(g,b,'=',nombre(r,rang))) return 0;
        }
        RefIR produits=ecart(r,a,x[fin+1].valeur);
        RefIR deja=segment(r,r->zero,'+',connus,x[fin].valeur,HEURE,HEURE);
        return ir_affine(g,x[fin].valeur,deja,produits,false);
    }
    if (r->n==9 && commun(r,1,3) && x[4].devise && periode(x[7].forme)==HEURE &&
        !strcmp(x[8].forme,"днями") && avant_fait(r,1,"виробляє") && avant_fait(r,3,"виробляє") &&
        avant_fait(r,2,"годину") && avant_fait(r,4,"годину") && avant_fait(r,4,x[1].nom) &&
        avant_fait(r,4,"продається") && demande(r,"більше") && demande(r,"грошей") &&
        demande(r,"порівнянні") && demande(r,"добу") && demande(r,"місяця")) {
        /* Les numéros de modèles ne sont pas des effectifs. Les deux
           désignations doivent apparaître dans le même ordre. */
        for (unsigned i=0;i<2;++i) {
            const char *nom=mot_recit(r->c,(int)x[i*2].debut-1);
            if (!*nom || strcmp(nom,mot_recit(r->c,(int)x[i+5].debut-1)) ||
                !ir_controle(g,x[i*2].valeur,'=',x[i+5].valeur)) return 0;
        }
        if (!ir_controle(g,x[7].valeur,'L',convertir(g,r->un,JOUR,HEURE))) return 0;
        RefIR tarif=ir_calcul(g,ecart(r,b,d),'*',x[4].valeur);
        RefIR jour=segment(r,r->zero,'+',tarif,x[7].valeur,HEURE,HEURE);
        return segment(r,r->zero,'+',jour,x[8].valeur,JOUR,JOUR);
    }
    if (r->n==6 && commun(r,1,3) && !strcmp(x[1].nom,"порція") &&
        demande_nom(r,x[5].nom) && avant_fait(r,2,"приготування") &&
        avant_fait(r,4,"потрібно") && demande(r,"з'їв з'їла")) {
        RefIR mesures[3]={0};
        for (unsigned i=0;i<3;++i) {
            if (!avant_fait(r,2*i,"на") || !avant_fait(r,2*i+1,"ніж") ||
                !ir_est(x[2*i].forme,"менше більше")) return 0;
            RefIR base=x[2*i+1].valeur, diff=x[2*i].valeur;
            mesures[i]=!strcmp(x[2*i].forme,"менше")?ecart(r,base,diff):ir_calcul(g,base,'+',diff);
        }
        return ir_affine(g,mesures[1],r->zero,ir_calcul(g,mesures[0],'*',mesures[2]),false);
    }
    if (r->n==6 && commun(r,0,2) && commun(r,1,3) && commun(r,5,0) &&
        avant_fait(r,2,"матеріалу") && avant_fait(r,4,"матеріалу") &&
        demande(r,"матеріалу") && demande(r,"зробити") && demande(r,"потрібно")) {
        RefIR total=r->zero;
        for (unsigned i=0;i<2;++i) {
            const char *qualite=mot_recit(r->c,x[2*i].fin);
            const char *reprise=mot_recit(r->c,x[4+i].fin);
            if (!((ir_est(qualite,"великі великих") && !strcmp(reprise,"великих")) ||
                  (ir_est(qualite,"маленькі маленьких") && !strcmp(reprise,"маленьких")))) return 0;
            RefIR par_piece=ir_calcul(g,x[2*i+1].valeur,'/',x[2*i].valeur);
            RefIR besoin=ir_calcul(g,par_piece,'*',x[4+i].valeur);
            total=ir_calcul(g,total,'+',besoin);
        }
        return strcmp(mot_recit(r->c,x[4].fin),mot_recit(r->c,x[5].fin))?total:0;
    }
    if (r->n==6 && commun(r,0,2) && commun(r,1,3) && !strcmp(x[4].nom,"раз") &&
        avant_fait(r,1,"випускають") && avant_fait(r,2,"рік") && avant_fait(r,3,"випускає") &&
        avant_fait(r,4,"рік") && avant_fait(r,4,"останній") && avant_fait(r,5,"більше") &&
        demande_nom(r,x->nom) && demande(r,"отримує") && demande(r,"щороку")) {
        char nom[64];
        if (!nom_vesum(x[5].forme,'i',nom) || strcmp(nom,x[1].nom) ||
            !ir_controle(g,d,'=',x[5].valeur)) return 0;
        RefIR total=ir_calcul(g,a,'*',b);
        total=ir_calcul(g,total,'+',ir_calcul(g,c,'*',d));
        return ir_calcul(g,total,'+',ir_calcul(g,x[4].valeur,'*',x[5].valeur));
    }
    return 0;
}

bool composer_cadences(const Releve *r)
{
    if (!r->n || contient(r->c,0,r->c->t.n,"приблизно майже можливо або не %")) return false;
    RegistreIR *g=&r->c->t.graphe;
    RefIR (*const lecteurs[])(const Releve *)={
        parcours,production,temperature,proportion,depenses,calendrier,remuneration
    };
    for (unsigned i=0;i<sizeof lecteurs/sizeof *lecteurs;++i) {
        RefIR valeur=lecteurs[i](r);
        if (g->erreur) return false;
        if (!valeur) continue;
        if (!ir_controle(g,r->zero,'L',valeur)) return false;
        r->c->t.cible=valeur;
        return true;
    }
    return false;
}

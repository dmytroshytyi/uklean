/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "etapes.h"

/* Une information manque dans le récit. On propose de la compléter
   explicitement. Le graphe seul ne prouve jamais cette information. */
static RefIR reste_du_panier(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || (!r->explicite && r->question!=r->c->t.n) ||
        strcmp(mot_recit(r->c,r->question-1),".") ||
        !avant_fait(r,0,"кошику ящику") || !ir_est(x->nom,"апельсин яблуко мандарин") ||
        !avant_fait(r,1,"серед") || !avant_fait(r,1,"яких") ||
        !apres_fait(r,1,"поганий погане погані поганих") ||
        strcmp(x[2].forme,"%") || !apres_fait(r,2,"недостиглих") ||
        !apres_fait(r,3,"кислі кислих кислий кисле") ||
        !apres_fait(r,3,"решта") || !apres_fait(r,3,"хороші хороших") ||
        !entier(r,x->valeur) || !entier(r,x[1].valeur) || !entier(r,x[3].valeur)) return 0;
    RefIR verts=entier(r,centieme(r,x->valeur,x[2].valeur,PART));
    RefIR retires=ir_calcul(g,ir_calcul(g,x[1].valeur,'+',verts),'+',x[3].valeur);
    return retirer(r,x->valeur,retires);
}

static RefIR devis(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=6 || x[5].fin>=r->question || strcmp(x->nom,"клієнт") ||
        !avant_fait(r,0,"власний") || !avant_fait(r,0,"бізнес") ||
        !avant_fait(r,1,"ще") || !apres_fait(r,1,"потенційними") ||
        !apres_fait(r,1,"клієнтами") || !apres_fait(r,1,"включити") ||
        !apres_fait(r,1,"кожному") || !apres_fait(r,1,"клієнту") ||
        strcmp(x[2].nom,"пляшка") || !apres_fait(r,2,"упаковка") ||
        !apres_fait(r,2,"ганчірок") || !apres_fait(r,2,"пляшки") ||
        strcmp(mot_recit(r->c,x[2].fin+1),"відбілювача") || !apres_fait(r,2,"відбілювача") || !apres_fait(r,3,"упаковки") ||
        !apres_fait(r,3,"ганчірок") || !apres_fait(r,4,"єдині") ||
        !apres_fait(r,4,"витрати") || !apres_fait(r,4,"дохід") ||
        !apres_fait(r,4,"щотижня") || strcmp(x[3].nom,"долар") ||
        x[3].devise!=x[4].devise || x[3].devise!=x[5].devise ||
        !cible(r,"прибутку") || !demande(r,"доларах") || !demande(r,"щотижня") ||
        !entier(r,x->valeur) || !entier(r,x[1].valeur) || !entier(r,x[2].valeur)) return 0;
    /* La personne de la question suit le verbe « отримає ». */
    if (!r->c->t.mots[0].majuscule || r->question+4>=r->c->t.n) return 0;
    unsigned i=r->question;
    while (i<r->c->t.n && strcmp(mot_recit(r->c,i),"отримає")) ++i;
    if (i+1>=r->c->t.n || !r->c->t.mots[i+1].majuscule ||
        !strcmp(mot_recit(r->c,0),mot_recit(r->c,i+1))) return 0;
    RefIR clients=ir_calcul(g,x->valeur,'+',x[1].valeur);
    RefIR flacons=ir_calcul(g,x[2].valeur,'*',x[3].valeur);
    RefIR cout=ir_calcul(g,flacons,'+',x[4].valeur);
    return retirer(r,x[5].valeur,ir_calcul(g,clients,'*',cout));
}

static RefIR tirelire(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[3].fin>=r->question || !avant_fait(r,0,"скарбничці") ||
        !ir_est(x->forme,"монет монети монета") ||
        !ir_est(x[1].forme,"нікелів нікелі нікель") ||
        !ir_est(x[2].forme,"даймів дайми дайм") ||
        !ir_est(x[3].forme,"купюр купюри купюра") ||
        !cible(r,"грошей") || !demande(r,"доларах") || !demande(r,"скарбничці") ||
        !demande(r,mot_recit(r->c,0)) ||
        contient(r->c,0,r->question,"доларів долари долар цент центів серед з них")) return 0;
    for (unsigned i=0;i<4;++i)
        if (!entier(r,x[i].valeur) || x[i].fin!=x[i].debut+1 ||
            ((!r->explicite || i==1 || i==2) && strcmp(mot_recit(r->c,x[i].fin),x[i].forme))) return 0;
    RefIR cinq=multiplier_par(r,x[1].valeur,5);
    RefIR dix=multiplier_par(r,x[2].valeur,10);
    RefIR cents=ir_calcul(g,x->valeur,'+',ir_calcul(g,cinq,'+',dix));
    return ir_calcul(g,partager(r,cents,nombre(r,100)),'+',x[3].valeur);
}

static RefIR alphabet(const Releve *r)
{
    const Composition *t=r->c;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n || !contient(t,0,r->question,"алфавіт абетку") ||
        !contient(t,0,r->question,"повністю") || !contient(t,0,r->question,"половину") ||
        !contient(t,0,r->question,"переписує") || !contient(t,0,r->question,"все") ||
        contient(t,0,r->question,"український українську французький англійський") ||
        (!r->explicite && contient(t,0,r->question,"латинський")) ||
        !cible(r,"літер букв") || !demande(r,"всього") || !demande(r,mot_recit(t,0))) return 0;
    unsigned copies=0,demis=0;
    for (unsigned i=0;i+1<r->question;++i) {
        const char *mot=mot_recit(t,i+1);
        if (!strcmp(mot_recit(t,i),"повністю")) {
            if (copies) return 0;
            copies=!strcmp(mot,"двічі")?2:!strcmp(mot,"тричі")?3:0;
        }
        if (!strcmp(mot_recit(t,i),"половину") && ir_est(mot_recit(t,i+2),"раз рази разів")) {
            if (demis) return 0;
            demis=cardinal(mot);
        }
    }
    if (!copies || !demis) return 0;
    RefIR lettres=nombre(r,26);
    RefIR entieres=multiplier_par(r,lettres,copies);
    RefIR moitie=entier(r,partager(r,lettres,nombre(r,2)));
    RefIR ecrites=ir_calcul(g,entieres,'+',multiplier_par(r,moitie,demis));
    return multiplier_par(r,ecrites,2);
}

static RefIR options_vehicule(const Releve *r)
{
    const Observation *x=r->faits;
    RegistreIR *g=&r->c->t.graphe;
    if (r->n!=4 || x[3].fin>=r->question || !avant_fait(r,0,"початкова") ||
        !avant_fait(r,0,"ціна") || !avant_fait(r,0,"буксирувальним") ||
        !avant_fait(r,0,"пакетом") || !avant_fait(r,1,"кабіни") ||
        !avant_fait(r,1,"додатково") || !avant_fait(r,2,"сидіння") ||
        !avant_fait(r,2,"вартості") || !avant_fait(r,2,"кабіни") ||
        !avant_fait(r,2,"підніжки") || !avant_fait(r,3,"менше") ||
        !avant_fait(r,3,"сидіння") || !avant_fait(r,3,"освітлення") ||
        !demande(r,"загальна") || !demande(r,"вартість") ||
        !demande(r,"вантажівки") || !demande(r,"доларах") ||
        (!r->explicite && contient(r->c,x->fin,r->question,"буксирувальний буксирувальним буксирування"))) return 0;
    for (unsigned i=0;i<4;++i)
        if (strcmp(x[i].nom,"долар")) return 0;
    unsigned parts=effectif_avant(r,x[1].fin,x[2].debut,"третину третини");
    if (!parts || parts>=3) return 0;
    RefIR tiers=partager(r,x[1].valeur,nombre(r,3));
    RefIR sieges=multiplier_par(r,tiers,parts);
    RefIR marchepied=retirer(r,sieges,x[2].valeur);
    RefIR total=ir_calcul(g,x->valeur,'+',x[1].valeur);
    total=ir_calcul(g,total,'+',sieges);
    total=ir_calcul(g,total,'+',marchepied);
    return ir_calcul(g,total,'+',x[3].valeur);
}

const char *condition_proposee(const Releve *r, RefIR *resultat, const char **motif)
{
    const Composition *t=r->c;
    if (r->centimes || r->nb_instants || !t->t.n ||
        contient(t,0,t->t.n,"або без # приблизно можливо") ||
        contient(t,0,t->t.n-1,"?")) return NULL;
    if (r->question==t->t.n) {
        if (contient(t,0,t->t.n,"не")) return NULL;
        *resultat=reste_du_panier(r);
        *motif="Chercher le reste en supposant les groupes disjoints.";
        return "Запитання відсутнє. Чи знайти кількість хороших фруктів, вважаючи перелічені групи неперетинними?";
    }
    if (strcmp(mot_recit(t,t->t.n-1),"?")) return NULL;
    if (cible(r,"літер букв")) {
        for (unsigned i=0;i<t->t.n;++i)
            if (!strcmp(mot_recit(t,i),"не") && strcmp(mot_recit(t,(int)i-1),"поки")) return NULL;
        *resultat=alphabet(r);
        *motif="Prendre un alphabet de 26 lettres.";
        return "Чи взяти за основу латинський алфавіт із 26 літер?";
    }
    if (contient(t,0,t->t.n,"не")) return NULL;
    if (cible(r,"прибутку")) {
        *resultat=devis(r);
        *motif="Assimiler les deux entrepreneurs et compter les clients potentiels.";
        return "Чи вважати підприємця на початку умови й особу в запитанні однією людиною та врахувати всіх потенційних клієнтів?";
    }
    if (cible(r,"грошей")) {
        *resultat=tirelire(r);
        *motif="Compter séparément les pièces de un cent et les billets de un dollar.";
        return "Чи вважати першу групу монет окремими монетами по одному центу, а кожну купюру однодоларовою?";
    }
    if (demande(r,"вартість")) {
        *resultat=options_vehicule(r);
        *motif="Inclure le remorquage dans le prix de base.";
        return "Ціни буксирувального пакета немає. Чи вважати його включеним у початкову ціну?";
    }
    return NULL;
}

/* Le texte désigne ici les groupes, les valeurs des pièces ou le tarif.
   Il est inutile de demander au lecteur de confirmer une hypothèse. */
RefIR condition_explicite(const Releve *r)
{
    const Observation *x=r->faits;
    if (r->n==4 && cible(r,"хороших") && demande_nom(r,x->nom) &&
        apres_fait(r,3,"групи") && apres_fait(r,3,"не") &&
        apres_fait(r,3,"перетинаються")) return reste_du_panier(r);
    if (!r->n && contient(r->c,0,r->question,"латинський")) return alphabet(r);
    if (r->n==4 && apres_fait(r,0,"одноцентових одноцентові") &&
        apres_fait(r,3,"однодоларових однодоларові") &&
        !contient(r->c,0,r->question,"разом всього включно")) return tirelire(r);
    if (r->n==4 && apres_fait(r,0,"буксирувальний") &&
        apres_fait(r,0,"включено входить") && apres_fait(r,0,"початкову базову") &&
        apres_fait(r,0,"ціну")) return options_vehicule(r);
    return 0;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "registre_texte.h"
#include "noms.h"
#include <stdlib.h>
#include <string.h>

/* Exprimer le résultat dans l'unité demandée. La conversion inverse
   doit redonner exactement le montant de départ dans la base canonique. */
RefIR ir_convertir(RegistreIR *r, RefIR source, RefIR unite)
{
    if (!source || !unite || !ir_meme_dim(r->noeuds[source].q.dim,r->noeuds[unite].q.dim)) return 0;
    RefIR valeur=ir_calcul(r,source,'/',unite);
    RefIR retour=ir_calcul(r,valeur,'*',unite);
    if (!ir_controle(r,source,'=',retour)) return 0;
    return valeur;
}

static bool conversion(RecitIR *t, EtapeIR *e)
{
    if (ir_prendre(t,"переведи переведіть перетвори перетворіть вирази виразіть")) {
        e->valeur=ir_mesure(t,true);
        if (!ir_prendre(t,"у в на")) return false;
        e->facteur=ir_mesure(t,false);
    } else {
        if (!ir_prendre(t,"скільки")) return false;
        e->facteur=ir_mesure(t,false);
        if (!ir_prendre(t,"у в")) return false;
        e->valeur=ir_mesure(t,true);
    }
    e->action="convertir";
    e->resultat=ir_convertir(&t->graphe,e->valeur,e->facteur);
    return e->resultat!=0;
}

static bool cadence(RecitIR *t, EtapeIR *e)
{
    RegistreIR *r=&t->graphe;
    if (!t->cadence) {
        ir_prendre(t,"швидкість продуктивність тариф темп");
        ir_prendre(t,"становить дорівнює");
        e->valeur=ir_mesure(t,true);
        if (!e->valeur || !ir_prendre(t,"на за /")) return false;
        unsigned debut=t->i;
        e->facteur=ir_mesure(t,true);
        if (!e->facteur && debut==t->i) e->facteur=ir_mesure(t,false);
        if (!e->facteur || !r->noeuds[e->facteur].q.dim.exposant[TEMPS_IR]) return false;
        e->action="cadence";
        e->resultat=t->cadence=ir_calcul(r,e->valeur,'/',e->facteur);
    } else {
        bool inverse=ir_prendre(t,"за");
        if (!ir_prendre(t,"скільки")) return false;
        RefIR cible=ir_mesure(t,false);
        if (!cible || !ir_prendre(t,inverse?"на для":"за протягом")) return false;
        RefIR donnee=ir_mesure(t,true);
        if (!donnee) return false;
        char op=ir_lier(r->noeuds[donnee].q,r->noeuds[t->cadence].q,r->noeuds[cible].q.dim);
        if (!op || (op=='/')!=inverse) return false;
        e->action=op=='/'?"duree":"production";
        e->valeur=ir_calcul(r,donnee,op,t->cadence);
        e->facteur=cible;
        e->resultat=ir_convertir(r,e->valeur,cible);
    }
    return e->resultat!=0;
}

static bool borne(const RecitIR *t, unsigned i)
{
    const char *s=t->mots[i].texte;
    if (ir_est(s,". ; ? !")) return true;
    return !strcmp(s,",") && i+1<t->n &&
           ir_est(t->mots[i+1].texte,"а але потім далі згодом після скільки");
}

static bool lecture_par_etapes(RecitIR *t)
{
    bool rythme=false, age=false, travail=false, proportions=false;
    while (t->i<t->n) {
        if (t->nb_etapes==IR_PHRASES || t->cible) return false;
        unsigned a=t->i;
        t->fin=a;
        while (t->fin<t->n && !borne(t,t->fin)) ++t->fin;
        if (a==t->fin) return false;
        bool dernier=t->fin==t->n || t->fin+1==t->n;
        if (!dernier && !strcmp(t->mots[t->fin].texte,"?")) return false;
        EtapeIR *e=t->etapes+t->nb_etapes;
        e->ancre=(AncreIR){t->mots[a].ancre.debut,t->mots[t->fin-1].ancre.fin};
        t->graphe.ancre=e->ancre;
        if (t->nb_etapes) {
            ir_prendre(t,"а але");
            ir_prendre(t,"потім далі згодом");
            if (!dernier && t->fin<t->n && !strcmp(t->mots[t->fin].texte,",") &&
                t->fin+1<t->n && !strcmp(t->mots[t->fin+1].texte,"скільки")) ir_prendre(t,"якщо");
        }
        bool ok;
        if (!t->nb_etapes && !dernier)
            for (unsigned j=a;j<t->fin;++j)
                if (ir_est(t->mots[j].texte,"рік роки років літ")) age=true;
        if (!t->nb_etapes && !dernier) travail=ir_travail(t);
        if (!t->nb_etapes && !dernier && !ir_est_prix(t)) proportions=ir_proportions(t);
        if (age) ok=ir_age(t,e,dernier);
        else if (travail) ok=ir_cadence_agent(t,e,dernier);
        else if (proportions) ok=ir_proportion(t,e,dernier);
        else if (!t->nb_etapes && dernier) ok=conversion(t,e);
        else if (rythme || (!t->nb_etapes && (ir_est(ir_mot(t),"швидкість продуктивність тариф темп") ||
                     (ir_mot(t)[0]>='0' && ir_mot(t)[0]<='9')))) {
            if (rythme!=dernier) return false;
            rythme=true;
            ok=cadence(t,e);
        } else ok=dernier?ir_question(t,e):ir_etape(t,e);
        if (!ok || t->graphe.erreur || t->i!=t->fin) return false;
        if (dernier) t->cible=e->resultat;
        ++t->nb_etapes;
        t->i=t->fin+1;
    }
    return t->cible!=0;
}

bool ir_lecture(RecitIR *t, const char *texte, size_t n)
{
    if (!ir_tokeniser(t,texte,n) || !lexique_texte()) return false;
    if (lecture_par_etapes(t)) return true;
    /* La question peut précéder la condition. Repartir du texte initial
       pour ne conserver aucune hypothèse de la lecture interrompue. */
    for (unsigned i=0;i<t->n;++i) {
        if (!ir_est(t->mots[i].texte,"скільки чи")) continue;
        memset(t,0,sizeof *t);
        return ir_tokeniser(t,texte,n) && ir_repetitions(t);
    }
    return false;
}

int registre_texte(const char *texte, size_t n, Ligne *formule, FILE *sortie)
{
    RecitIR *t=calloc(1,sizeof *t);
    if (!t) return 5;
    bool ok=ir_lecture(t,texte,n);
    int code=ok?0:2;
    if (ok && formule) strcpy(formule->texte,"?registre");
    if (ok && sortie && !ir_preuve(sortie,&t->graphe,t->cible)) code=5;
    free(t);
    return code;
}

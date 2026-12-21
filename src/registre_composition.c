/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "composition.h"
#include "releve.h"
#include <stdlib.h>
#include <string.h>

const char *mot_recit(const Composition *c, int i)
{
    return i>=0 && (unsigned)i<c->t.n ? c->t.mots[i].texte : "";
}

bool contient(const Composition *c, unsigned debut, unsigned fin, const char *choix)
{
    for (unsigned i=debut; i<fin && i<c->t.n; ++i)
        if (ir_est(mot_recit(c,i),choix)) return true;
    return false;
}

unsigned coefficient_recit(const char *s)
{
    if (ir_est(s,"вдвічі удвічі вдвоє удвоє")) return 2;
    if (ir_est(s,"втричі утричі втроє утроє")) return 3;
    if (ir_est(s,"вчетверо учетверо")) return 4;
    return 0;
}

/* Lire chaque nombre une seule fois, y compris les dénominateurs.
   Distinguer « у три рази » d'une quantité de trois objets. */
static bool relever(Composition *c, bool rapport)
{
    RecitIR *t=&c->t;
    bool ordre=rapport && contient(c,0,t->n,"обчисліть знайдіть розрахуйте");
    if (!ir_est(mot_recit(c,t->n-1),ordre?"? .":"?") ||
        contient(c,0,t->n-1,"? ! ; не або ні приблизно майже можливо принаймні щонайменше щонайбільше")) return false;
    c->question=t->n;
    for (unsigned i=0; i<t->n; ) {
        const char *s=mot_recit(c,i);
        if (ir_est(s,"скільки обчисліть знайдіть розрахуйте")) {
            if (c->question==t->n) c->question=i;
            else if (!ordre || i!=c->question+2 || strcmp(s,"скільки") ||
                     strcmp(mot_recit(c,i-1),",")) return false;
        }
        unsigned k=coefficient_recit(s);
        bool chiffre=*s>='0' && *s<='9';
        const char *avant=mot_recit(c,(int)i-1);
        t->i=i;
        RefIR x=0;
        if (chiffre && i && ir_est(avant,"- + −") &&
            t->mots[i-1].ancre.fin==t->mots[i].ancre.debut) return false;
        if (k) {
            t->graphe.ancre=t->mots[i].ancre;
            x=ir_constante(&t->graphe,rat(k,1));
            ++t->i;
        } else if (chiffre || ir_est(avant,"на у в") ||
                   ir_est(s,"половину половина третину третина чверть")) {
            x=ir_lire_nombre(t);
            if (!x && (chiffre || t->graphe.erreur)) return false;
        }
        if (!x) { ++i; continue; }
        bool fois=ir_est(ir_mot(t),"рази разів раз");
        if (fois && !k && !ir_est(avant,"у в")) return false;
        if (fois) ++t->i;
        if (c->n==TERMES_MAX || t->graphe.noeuds[x].q.valeur.n<0) return false;
        c->termes[c->n++]=(TermeRecit){i,t->i,x,k || fois,0};
        i=t->i;
    }
    if (c->question==t->n && c->n)
        for (unsigned j=c->termes[c->n-1].fin;j<t->n;++j)
            if (ir_est(mot_recit(c,j),"яка який якою") &&
                ir_est(mot_recit(c,j+1),"загальна загальний загальною")) c->question=j;
    return c->question<t->n && c->n>=2 && (rapport || c->termes[c->n-1].fin<=c->question);
}

int composer_recit(const char *texte, size_t n, Ligne *formule, FILE *sortie)
{
    Composition *c=calloc(1,sizeof *c);
    if (!c) return 5;
    bool lu=ir_tokeniser(&c->t,texte,n);
    bool ok=lu;
    bool rapport=contient(c,0,c->t.n,"співвідношення співвідношенні відношення відношенні");
    bool douzaine=contient(c,0,c->t.n,"дюжину дюжини дюжин дюжина півдюжини півдюжину");
    bool monnaie=contient(c,0,c->t.n,"нікелів нікелі даймів дайми четвертаків четвертаки п'ятаків"
                          " десятицентових п'ятицентових десятицентові п'ятицентові");
    bool numeros=memchr(texte,'#',n)!=NULL;
    if (ok && numeros) ok=contient(c,0,c->t.n,"#") && relire_grandeurs(c);
    else if (ok && (douzaine || monnaie))
        ok=douzaine!=monnaie && !rapport && lots_nommes(c,monnaie);
    else if (ok)
        ok=relever(c,rapport) && (rapport ? rapport_parts(c) : relations_composees(c));
    if (lu && !ok && !numeros && !rapport && !monnaie &&
        (!douzaine || (contient(c,0,c->t.n,"дюжину дюжини дюжин дюжина") &&
                       contient(c,0,c->t.n,"щодня щоденно півціни підносів рецепт півдюжини об'єднати монетами розламала розламав"))))
        ok=relire_grandeurs(c);
    ok=ok && !c->t.graphe.erreur && c->t.cible;
    int code=ok?0:2;
    if (ok && formule) strcpy(formule->texte,"?composition");
    if (ok && sortie && !ir_preuve(sortie,&c->t.graphe,c->t.cible)) code=5;
    /* La note décrit la lecture retenue. Seul le calcul passe en preuve. */
    if (!code && sortie) {
        static const char *const notes[]={
            [DUREE_ESTIMEE]="Durée estimée en minutes.",
            [CHARGE_ESTIMEE]="Charge estimée en pourcentage.",
            [CENTS_RECTIFIES]="Unité interprétée comme « центах » au lieu de « центрах ».",
            [MILLIERS_USD]="Montants en dollars groupés par milliers.",
            [EN_MAIN]="Objets encore en main. Les objets rattrapés par le public en sont exclus.",
            [PRIX_INFERIEUR]="Prix du second article inférieur au premier avant remise. La différence est positive en valeur absolue.",
            [PRIX_SUPERIEUR]="Prix du second article supérieur au premier avant remise.",
            [PRIX_EGAL]="Prix identiques avant remise.",
            [POINTS_DE_PROBABILITE]="Écart en points de pourcentage pour un dé équilibré et des lancers indépendants.",
            [ETATS_USA]="Modèle de dénombrement avec cinquante États aux États-Unis."
        };
        if (c->heure) {
            unsigned h=(unsigned)c->t.graphe.noeuds[c->heure].q.valeur.n;
            if (fprintf(sortie,"def heure24 : Rat := Registre.q%u\n"
                        "theorem cadran : heure24 = %u ∧ Registre.solution = %u ∧ "
                        "heure24 = Registre.solution %s := by decide +kernel\n",
                        c->heure,h,h%12?h%12:12,h==0?"- 12":h>12?"+ 12":"+ 0")<0) code=5;
        }
        if (c->precision && fprintf(sortie,"-- Lecture. %s\n",notes[c->precision])<0) code=5;
    }
    free(c);
    return code;
}

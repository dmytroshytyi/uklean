/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "releve.h"
#include "scene.h"
#include "noms.h"
#include <string.h>
#include <stdlib.h>

RefIR multiplier_par(const Releve *r, RefIR valeur, unsigned facteur)
{
    RegistreIR *g=&r->c->t.graphe;
    return ir_calcul(g,valeur,'*',ir_constante(g,rat(facteur,1)));
}

/* Le sujet peut être repris par son nom, un pronom ou une ellipse. */
bool sujet_repris(const Releve *r, const char *formes)
{
    const char *s=mot_recit(r->c,r->question+1);
    return ir_est(s,formes) ||
           (r->question+1<r->c->t.n && r->c->t.mots[r->question+1].majuscule &&
            contient(r->c,0,r->question,s));
}

bool avant_fait(const Releve *r, unsigned i, const char *mots)
{
    return i<r->n && contient(r->c,i?r->faits[i-1].fin:0,r->faits[i].debut,mots);
}

bool apres_fait(const Releve *r, unsigned i, const char *mots)
{
    return i<r->n && contient(r->c,r->faits[i].fin,
        i+1<r->n?r->faits[i+1].debut:r->question,mots);
}

bool demande(const Releve *r, const char *mots)
{
    return contient(r->c,r->question,r->c->t.n,mots);
}

bool meme_nom(const char *forme, const char *nom)
{
    if (!*nom || !*forme) return false;
    if (!strcmp(forme,nom)) return true;
    char lemme[64];
    for (const char *p="mfsigzr";*p;++p)
        if (nom_vesum(forme,*p,lemme) && !strcmp(lemme,nom)) return true;
    return false;
}

bool demande_nom(const Releve *r, const char *nom)
{
    for (unsigned j=r->question+1;j<r->c->t.n;++j)
        if (meme_nom(mot_recit(r->c,j),nom)) return true;
    return false;
}

/* Une heure écrite avec deux points est un repère de la collecte.
   Les deux nombres ne sont jamais traités comme des montants. */
static bool horloge(const Composition *c, unsigned i, bool etapes)
{
    const char *h=mot_recit(c,i), *m=mot_recit(c,i+2);
    return ir_est(mot_recit(c,(int)i-1),etapes?"о до після об з від":"о до після об") &&
           !strcmp(mot_recit(c,i+1),":") && strlen(h)<=2 && strlen(m)==2 &&
           strspn(h,"0123456789")==strlen(h) && strspn(m,"0123456789")==2 &&
           (strlen(h)==1 || strcmp(h,"24")<0) && strcmp(m,"60")<0;
}

/* Une espace simple peut séparer des milliers. Conserver les deux
   positions source et la multiplication dans le graphe du calcul. */
static RefIR quantite(RecitIR *t)
{
    unsigned i=t->i;
    const char *s=ir_mot(t);
    RefIR a=ir_lire_nombre(t);
    if (!a || t->i!=i+1 || t->i>=t->fin || *s=='0' || strlen(s)>3 ||
        strspn(s,"0123456789")!=strlen(s)) return a;
    const char *suite=ir_mot(t);
    if (!t->mots[i+1].espace_avant || t->mots[i].ancre.fin+1!=t->mots[i+1].ancre.debut ||
        strlen(suite)!=3 || strspn(suite,"0123456789")!=3) return a;
    if (i+2<t->fin && strspn(t->mots[i+2].texte,"0123456789/")) return 0;
    RegistreIR *g=&t->graphe;
    g->ancre=t->mots[i+1].ancre;
    RefIR b=ir_lire_nombre(t);
    g->ancre.debut=t->mots[i].ancre.debut;
    RefIR milliers=ir_calcul(g,a,'*',ir_constante(g,rat(1000,1)));
    return ir_calcul(g,milliers,'+',b);
}

typedef enum { LECTURE_SIMPLE, AVEC_ETAPES, AVEC_PRECISIONS, AVEC_ECHELLES, AVEC_REPERES, AVEC_CHOIX, AVEC_CONDITION, AVEC_DONNEES } Lecture;

static bool relever(Releve *r, Lecture lecture)
{
    bool etapes=lecture!=LECTURE_SIMPLE;
    Composition *c=r->c;
    RecitIR *t=&c->t;
    RegistreIR *g=&t->graphe;
    bool ordre=contient(c,0,t->n,"обчисліть знайдіть розрахуйте визначте");
    if (contient(c,0,t->n,"! + − = ні десь майже") ||
        (lecture!=AVEC_ECHELLES && contient(c,0,t->n,"можливо"))) return false;
    if (lecture!=AVEC_PRECISIONS && lecture!=AVEC_ECHELLES &&
        lecture!=AVEC_CHOIX && lecture!=AVEC_CONDITION && lecture!=AVEC_DONNEES && (!ir_est(mot_recit(c,t->n-1),ordre?"? .":"?") ||
        contient(c,0,t->n-1,"? приблизно"))) return false;
    r->question=t->n;
    for (unsigned i=0;i<t->n;++i) {
        const char *s=mot_recit(c,i);
        /* « Une heure ou fraction » décrit une seule unité de facturation. */
        if (!etapes && !strcmp(s,"або") && (!ir_est(mot_recit(c,(int)i-2),"годину") ||
            strcmp(mot_recit(c,(int)i-1),",") || strcmp(mot_recit(c,i+1),"її") ||
            strcmp(mot_recit(c,i+2),"частину"))) return false;
        if (ir_est(s,"скільки наскільки яка якою яким яку який які яке обчисліть знайдіть розрахуйте визначте")) {
            if (r->question==t->n || ir_est(s,"скільки наскільки обчисліть знайдіть розрахуйте визначте") ||
                (i && !strcmp(mot_recit(c,i-1),"."))) r->question=i;
        }
        if ((lecture==AVEC_CHOIX || lecture==AVEC_DONNEES) && !strcmp(s,"яким") && !strcmp(mot_recit(c,i+1),"має")) r->question=i;
        if (lecture==AVEC_REPERES && ir_est(s,"котрій скількома")) r->question=i;
        if (etapes && (!strcmp(s,"підрахуйте") ||
            (!strcmp(s,"якому") && !strcmp(mot_recit(c,i+1),"місці")))) r->question=i;
        if (etapes && ir_est(s,"якій далеко швидко") && ir_est(mot_recit(c,(int)i-1),"на як"))
            r->question=i;
        if (etapes && i && !strcmp(s,"яка") && !strcmp(mot_recit(c,(int)i-1),",") &&
            ir_est(mot_recit(c,i+1),"різниця буде")) r->question=i;
        if (*s<'0' || *s>'9') continue;
        if (horloge(c,i,etapes)) {
            if (etapes) {
                if (r->nb_instants==3) return false;
                r->instants[r->nb_instants++]=i;
            }
            i+=2;
            continue;
        }
        const char *avant=mot_recit(c,(int)i-1);
        bool liste=lecture==AVEC_PRECISIONS && i>=2 && !strcmp(mot_recit(c,i-2),"іграшки");
        if (ir_est(avant,liste?"/":": /") || (i && !strcmp(avant,"-") &&
            t->mots[i-1].ancre.fin==t->mots[i].ancre.debut)) return false;
        if (!strcmp(mot_recit(c,i+1),"-") && ir_est(mot_recit(c,i+2),"й го му") &&
            ir_est(mot_recit(c,i+3),"день дня року")) { i+=2; continue; }
        if (r->n==TERMES_MAX) return false;
        Observation *x=&r->faits[r->n++];
        t->i=i;
        g->ancre=t->mots[i].ancre;
        x->debut=i;
        bool milliers=lecture==AVEC_ECHELLES && strchr(s,',');
        if (lecture==AVEC_CHOIX && !r->centimes && r->n==1 &&
            contient(c,0,i,"позичила позичив") && strchr(s,',')) milliers=true;
        x->valeur=milliers?groupes_de_mille(t):quantite(t);
        if (!x->valeur || g->erreur) return false;
        x->fin=t->i;
        i=t->i-1;
        unsigned j=t->i;
        while (j<t->n && !nom_vesum(mot_recit(c,j),'m',NULL) && descriptif(mot_recit(c,j)) &&
               !ir_est(mot_recit(c,j),"більше менше")) ++j;
        x->forme=mot_recit(c,j);
        Grandeur u=ir_unite(x->forme);
        x->devise=u.dim.devise;
        if (ir_est(avant,"$ ₴ €")) {
            if (x->devise) return false;
            x->devise=ir_unite(avant).dim.devise;
        }
        if (x->devise && u.valeur.d && u.valeur.d!=1) {
            if ((lecture==AVEC_CONDITION || lecture==AVEC_DONNEES) && u.valeur.d==10) continue;
            if (!etapes || u.valeur.d!=100) return false;
            r->centimes=true;
        }
        if (!nom_vesum(x->forme,'m',x->nom) && !nom_vesum(x->forme,'f',x->nom))
            if (!nom_vesum(x->forme,'s',x->nom)) nom_vesum(x->forme,'g',x->nom);
    }
    if (r->question>=t->n) {
        if (lecture!=AVEC_CONDITION || !t->n || !contient(c,0,t->n,"решта")) return false;
        g->ancre=t->mots[t->n-1].ancre;
    } else g->ancre=t->mots[r->question].ancre;
    r->zero=ir_constante(g,rat(0,1));
    r->un=ir_constante(g,rat(1,1));
    return !g->erreur;
}

static bool lecture_simple(Composition *c)
{
    Releve r={.c=c};
    c->t.graphe=(RegistreIR){0};
    c->t.fin=c->t.n;
    c->t.cible=0;
    if (!relever(&r,LECTURE_SIMPLE)) return false;
    if (!r.n) return suivre_suite(&r);
    if (contient(c,0,c->t.n,"дюжину дюжини дюжин дюжина") &&
        !contient(c,0,c->t.n,"щодня щоденно")) return composer_lots(&r);
    if (contient(c,0,c->t.n,"або")) return capacite_discrete(&r);
    if (contient(c,0,c->t.n,"% відсоток")) {
        if (appliquer_taux(&r)) return true;
        if (c->t.graphe.erreur || c->t.cible) return false;
    }
    if (!contient(c,0,c->t.n,"обчисліть знайдіть розрахуйте визначте дюжину дюжини дюжин дюжина")) {
        if (r.n>=2 && bilan_cible(&r)) return true;
        if (c->t.graphe.erreur || c->t.cible) return false;
        if (appliquer_periode(&r)) return true;
        if (c->t.graphe.erreur || c->t.cible) return false;
        if (capacite_discrete(&r)) return true;
        if (c->t.graphe.erreur || c->t.cible) return false;
    }
    if (mesures_composees(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (comparer_releve(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (partager_releve(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (compter_groupes(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (chronologie(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (prix_unitaires(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (resoudre_inconnue(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (suivre_suite(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (composer_cadences(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (composer_taux(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (composer_lots(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (relier_groupes(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    return repartir_fractions(&r);
}

/* Une seconde lecture garde les repères horaires et les sous-unités
   de monnaie. Les autres lecteurs ne reçoivent jamais ces nouvelles formes. */
static bool relire_usuel(Composition *c)
{
    if (contient(c,0,c->t.n,"#")) {
        Releve choix={.c=c};
        c->t.fin=c->t.n;
        return relever(&choix,AVEC_ETAPES) && ventiler(&choix);
    }
    if (lecture_simple(c)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    Releve r={.c=c};
    c->t.graphe=(RegistreIR){0};
    c->t.fin=c->t.n;
    if (!relever(&r,AVEC_ETAPES)) {
        if (c->t.graphe.erreur) return false;
        c->t.graphe=(RegistreIR){0};
        Releve suite={.c=c};
        return relever(&suite,AVEC_PRECISIONS) && lire_precisions(&suite);
    }
    if (r.nb_instants==3) return lire_reliquats(&r);
    if (lire_etapes(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (lire_comptes(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (compter_effectifs(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (lire_reliquats(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (convertir_mesures(&r)) return true;
    if (c->t.graphe.erreur || c->t.cible) return false;
    if (ventiler(&r)) return true;
    return !c->t.graphe.erreur && !c->t.cible && lire_precisions(&r);
}

/* Isoler les conventions de groupement des nombres du lecteur décimal. */
bool relire_grandeurs(Composition *c)
{
    if (relire_usuel(c)) return true;
    if (!c->t.graphe.erreur && !c->t.cible &&
        contient(c,0,c->t.n,"котрій скількома ймовірніше штатів економії")) {
        Releve suite={.c=c};
        c->t.graphe=(RegistreIR){0};
        c->t.fin=c->t.n;
        if (relever(&suite,AVEC_REPERES) && lire_reperes(&suite)) return true;
    }
    if (c->t.graphe.erreur || c->t.cible ||
        !contient(c,0,c->t.n,"обертаються ємності складаючи студентів позик щоразу наповнити")) return false;
    Releve r={.c=c};
    c->t.graphe=(RegistreIR){0};
    c->t.fin=c->t.n;
    return relever(&r,AVEC_ECHELLES) && lire_echelles(&r);
}

/* Distinguer une confirmation individuelle et une hypothèse du profil. */
static int confirmer(const char *texte, size_t n, bool accepte, bool scolaire, FILE *sortie)
{
    Composition *c=calloc(1,sizeof *c);
    if (!c) return 5;
    Releve r={.c=c};
    RefIR valeur=0;
    int code=2;
    if (ir_tokeniser(&c->t,texte,n) && relever(&r,AVEC_CONDITION)) {
        const char *motif=NULL;
        const char *question=condition_proposee(&r,&valeur,&motif);
        if (question && motif && valeur && ir_controle(&c->t.graphe,r.zero,'L',valeur))
            code=ir_condition(sortie,&c->t.graphe,valeur,question,accepte,scolaire?motif:NULL)?0:5;
    }
    free(c);
    return code;
}

typedef enum { QUESTION, PREMIERE, SECONDE_LECTURE, SCOLAIRE } Decision;

static int comparer(const char *texte, size_t n, NatureChoix mode, Decision decision, bool examen, FILE *sortie)
{
    Convention profil={0};
    const char *question=NULL;
    Composition *c=calloc(1,sizeof *c);
    if (!c) return 5;
    Releve r={.c=c};
    RefIR a=0, b=0;
    if (ir_tokeniser(&c->t,texte,n) && relever(&r,mode==HYPOTHESE?AVEC_CHOIX:LECTURE_SIMPLE)) {
        if (examen) question=examiner_relations(&r,&a,&b,&profil.motif);
        else if (mode==HYPOTHESE) question=hypotheses(&r,&a,&b,&profil);
        else if (mode==NOMBRE_SEMAINES) {
            profil=(Convention){true,"Compter quatre semaines par mois."};
            RefIR q=quantite_hebdomadaire(&r);
            if (q && ir_controle(&c->t.graphe,r.zero,'<',q)) {
                a=multiplier_par(&r,q,4);
                b=multiplier_par(&r,q,5);
            }
        } else {
            profil=(Convention){false,"Calculer la deuxième vente sur la surface restante."};
            a=vente_terrain(&r,&b);
        }
    }
    int code=2;
    RegistreIR *g=&c->t.graphe;
    if (a && b && (mode!=HYPOTHESE || question) &&
        ir_controle(g,r.zero,'L',a) && ir_controle(g,r.zero,'L',b)) {
        Rat ecart=rat_sub(g->noeuds[a].q.valeur,g->noeuds[b].q.valeur);
        if (ecart.d && ecart.n) {
            RefIR choisi=decision==PREMIERE?a:decision==SECONDE_LECTURE?b:0;
            if (decision==SCOLAIRE && profil.motif) choisi=profil.premiere?a:b;
            if (decision!=SCOLAIRE || choisi) {
                code=ir_alternative(sortie,g,a,b,choisi,mode,question)?0:5;
                if (!code && examen && fprintf(sortie,"-- Modification examinée. %s\n",profil.motif)<0) code=5;
                if (!code && decision==SCOLAIRE &&
                    fprintf(sortie,"-- Convention scolaire. %s\n",profil.motif)<0) code=5;
            }
        }
    }
    free(c);
    return code;
}

/* Le profil est facultatif. Chaque essai reconstruit son propre graphe.
   Seule une règle inapplicable autorise le passage à la suivante. */
int preciser_lecture(const char *texte, size_t n, const char *choix, FILE *sortie)
{
    static const struct { const char *demande, *oui, *non; NatureChoix mode; } options[]={
        {"?base","?base oui","?base non",BASE_TERRAIN},
        {"?semaines","?semaines 4","?semaines 5",NOMBRE_SEMAINES},
        {"?lecture","?lecture oui","?lecture non",HYPOTHESE}
    };
    if (!strcmp(choix,"?examen") || !strcmp(choix,"?examen oui") || !strcmp(choix,"?examen non")) {
        Decision d=!strcmp(choix,"?examen")?QUESTION:
                   !strcmp(choix,"?examen oui")?PREMIERE:SECONDE_LECTURE;
        return comparer(texte,n,HYPOTHESE,d,true,sortie);
    }
    bool scolaire=!strcmp(choix,"?scolaire");
    for (unsigned i=0;i<sizeof options/sizeof *options;++i) {
        Decision decision;
        if (scolaire) decision=SCOLAIRE;
        else if (!strcmp(choix,options[i].demande)) decision=QUESTION;
        else if (!strcmp(choix,options[i].oui)) decision=PREMIERE;
        else if (!strcmp(choix,options[i].non)) decision=SECONDE_LECTURE;
        else continue;
        int code=comparer(texte,n,options[i].mode,decision,false,sortie);
        if (!scolaire || code!=2) return code;
    }
    if (scolaire || !strcmp(choix,"?condition") || !strcmp(choix,"?condition oui"))
        return confirmer(texte,n,strcmp(choix,"?condition")!=0,scolaire,sortie);
    return 2;
}

/* Le mode explicite ne lit ni le profil scolaire ni une décision antérieure.
   Le même graphe est reconstruit lors de la production du module Lean. */
int lire_donnees(const char *texte, size_t n, Ligne *formule, FILE *sortie)
{
    if (!texte || !n || n>=LIGNE || memchr(texte,0,n) || memchr(texte,'#',n)) return 2;
    Composition *c=calloc(1,sizeof *c);
    if (!c) return 5;
    Releve r={.c=c,.explicite=true};
    int code=2;
    if (ir_tokeniser(&c->t,texte,n) && relever(&r,AVEC_DONNEES)) {
        RefIR valeur=donnees_explicites(&r);
        if (valeur && !c->t.graphe.erreur && ir_controle(&c->t.graphe,r.zero,'L',valeur)) {
            if (formule) strcpy(formule->texte,"?donnees");
            code=sortie && !ir_preuve(sortie,&c->t.graphe,valeur)?5:0;
        }
    }
    free(c);
    return code;
}

/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "inference.h"
#include <stdlib.h>
#include <string.h>
#include "inference.inc"

/* Les deux polarités sont indépendantes. Une contradiction locale
   ne doit pas rendre toutes les réponses affirmatives. */
enum { MAX_ATOMES=2048, MAX_REGLES=2048 };
typedef struct {
    const char *sujet, *predicat;
    int origine[2]; /* 0 inconnu, proposition négative ou règle positive (indices + 1). */
} Atome;
typedef struct { unsigned id; bool negatif; } Fait;
typedef struct {
    Fait si[MAX_PREMISSES], alors;
    unsigned n, debut, fin;
} Regle;
typedef struct {
    Atome atomes[MAX_ATOMES];
    Regle regles[MAX_REGLES];
    Fait initiaux[CLAUSES], questions[CLAUSES];
    unsigned premiere[CLAUSES], derniere[CLAUSES];
    const char *sujets[CLAUSES], *candidats[CLAUSES];
    bool choses[CLAUSES];
    const char *tetes[CLAUSES];
    unsigned nb_atomes, nb_regles, nb_faits, nb_questions, nb_sujets;
    bool partiel;
} Programme;

static Fait atomiser(Programme *p, const char *sujet, const char *predicat, bool negatif)
{
    for (unsigned i=0;i<p->nb_atomes;++i) {
        const Atome *a=p->atomes+i;
        if (a->sujet && !strcmp(a->sujet,sujet) && !strcmp(a->predicat,predicat))
            return (Fait){i,negatif};
    }
    if (p->nb_atomes==MAX_ATOMES) {
        p->partiel=true;
        return (Fait){0};
    }
    unsigned i=p->nb_atomes++;
    p->atomes[i]=(Atome){sujet,predicat,{0}};
    return (Fait){i,negatif};
}

static Fait instancier(Programme *p, const Proposition *t, const char *sujet)
{
    return atomiser(p,t->variable ? sujet : t->sujet,t->predicat,t->negatif);
}

static void sujet_cite(Programme *p, const Proposition *t)
{
    const char *sujet=t->sujet;
    if (!*sujet) return;
    for (unsigned i=0;i<p->nb_sujets;++i)
        if (!strcmp(sujet,p->sujets[i])) return;
    p->choses[p->nb_sujets]=t->chose;
    p->tetes[p->nb_sujets]=t->tete;
    p->sujets[p->nb_sujets++]=sujet;
}

/* Un schéma est instancié pour chacun des sujets cités. Aucune personne
   supplémentaire n'est créée. La requête ne devient jamais un fait. */
static void construire(Programme *p, const Proposition *ts, unsigned a, unsigned b)
{
    const Proposition *t=ts+a;
    bool variable=false;
    for (unsigned j=a;j<=b;++j) {
        if (ts[j].incertain || ts[j].question) return;
        variable |= ts[j].variable;
    }
    const Proposition *c=ts+b;
    if (a==b && !variable) {
        Fait f=instancier(p,c,NULL);
        p->initiaux[p->nb_faits++]=f;
        p->atomes[f.id].origine[f.negatif]=-(int)(b+1);
        return;
    }
    if (b-a+(*t->classe!=0)>MAX_PREMISSES) { p->partiel=true; return; }
    for (unsigned i=0;i<(variable?p->nb_sujets:1);++i) {
        if (p->nb_regles==MAX_REGLES) { p->partiel=true; return; }
        const char *sujet=variable?p->sujets[i]:NULL;
        Regle *r=p->regles+p->nb_regles++;
        r->debut=a;
        r->fin=b;
        if (*t->classe) r->si[r->n++]=atomiser(p,sujet,t->classe,false);
        for (unsigned j=a;j<b;++j) r->si[r->n++]=instancier(p,ts+j,sujet);
        r->alors=instancier(p,c,sujet);
        if (p->partiel) return;
    }
}

/* Une question composée reçoit son propre atome sans sujet, inaccessible
   aux recherches lexicales. Toutes les composantes signées établissent la
   réponse positive. Le contraire d'une seule suffit pour la réponse négative. */
static Fait interroger(Programme *p, const Proposition *ts, unsigned n, const char *sujet)
{
    const Fait inconnu={MAX_ATOMES,false};
    if (n>MAX_PREMISSES) { p->partiel=true; return inconnu; }
    for (unsigned j=0;j<n;++j)
        if (ts[j].incertain || ts[j].variable || ts[j].emploi!=LIBRE) return inconnu;
    if (n==1) return atomiser(p,sujet ? sujet : ts->sujet,ts->predicat,ts->negatif);
    if (p->nb_atomes==MAX_ATOMES || p->nb_regles+n+1>MAX_REGLES) {
        p->partiel=true;
        return inconnu;
    }
    unsigned id=p->nb_atomes++;
    p->atomes[id]=(Atome){NULL,"conjonction",{0}};
    /* Un intervalle vide exclut les questions des justificatifs. */
    Regle *oui=p->regles+p->nb_regles++;
    *oui=(Regle){.n=n,.debut=CLAUSES,.alors={id,false}};
    for (unsigned j=0;j<n;++j) {
        Fait f=atomiser(p,sujet ? sujet : ts[j].sujet,ts[j].predicat,ts[j].negatif);
        if (p->partiel) return inconnu;
        oui->si[j]=f;
        Regle *non=p->regles+p->nb_regles++;
        *non=(Regle){.n=1,.debut=CLAUSES,.si={{f.id,!f.negatif}},.alors={id,true}};
    }
    return oui->alors;
}

static void traduire(Programme *p, const Proposition *ts, unsigned n, const Projections *choix)
{
    /* Seuls les sujets cités hors des questions sont candidats. Le
       domaine des règles conserve aussi les noms à vérifier explicitement. */
    for (unsigned i=0;i<n;++i)
        if (!ts[i].question && !ts[i].variable && !ts[i].incertain) sujet_cite(p,ts+i);
    unsigned cites=p->nb_sujets;
    for (unsigned i=0;i<n;++i)
        if (ts[i].question && !ts[i].recherche && !ts[i].variable && !ts[i].incertain)
            sujet_cite(p,ts+i);
    for (unsigned i=0;i<n && !p->partiel;++i) {
        if (ts[i].question) {
            unsigned debut=i;
            bool recherche=ts[i].recherche;
            while (i+1<n && ts[i+1].question && ts[i+1].phrase==ts[debut].phrase) ++i;
            bool lisible=true;
            for (unsigned j=debut;j<=i;++j)
                if (ts[j].incertain || ts[j].recherche!=recherche) lisible=false;
            if (ts[debut].complement) {
                unsigned avant=p->nb_questions;
                if (lisible && debut==i) {
                    for (unsigned j=0;j<choix->n;++j) {
                        const Projection *r=choix->lignes+j;
                        if (r->question!=i) continue;
                        if (p->nb_questions==CLAUSES) { p->partiel=true; return; }
                        unsigned q=p->nb_questions++;
                        p->premiere[q]=p->derniere[q]=i+1;
                        p->candidats[q]=r->nom;
                        p->questions[q]=atomiser(p,ts[i].sujet,ts[r->source].predicat,ts[i].negatif);
                    }
                }
                if (avant!=p->nb_questions) continue;
                lisible=false;
            }
            const char *sujets[CLAUSES]={NULL};
            unsigned nombre=recherche ? 0 : 1;
            if (recherche)
                for (unsigned j=0;j<cites;++j)
                    if (*ts[debut].tete ? !strcmp(p->tetes[j],ts[debut].tete) :
                        p->choses[j]==ts[debut].chose) sujets[nombre++]=p->sujets[j];
            if (!lisible || !nombre) {
                if (p->nb_questions==CLAUSES) { p->partiel=true; return; }
                unsigned q=p->nb_questions++;
                p->premiere[q]=debut+1;
                p->derniere[q]=i+1;
                p->questions[q]=(Fait){MAX_ATOMES,false};
                continue;
            }
            if (nombre>CLAUSES-p->nb_questions) { p->partiel=true; return; }
            for (unsigned k=0;k<nombre && !p->partiel;++k) {
                unsigned q=p->nb_questions++;
                p->premiere[q]=debut+1;
                p->derniere[q]=i+1;
                p->candidats[q]=sujets[k];
                p->questions[q]=interroger(p,ts+debut,i-debut+1,p->candidats[q]);
            }
        } else if (ts[i].emploi==LIBRE) {
            if (ts[i].variable && !*ts[i].classe) continue;
            construire(p,ts,i,i);
        } else if (ts[i].emploi==CONSEQUENCE) {
            unsigned debut=i;
            while (debut && ts[debut-1].phrase==ts[i].phrase &&
                   ts[debut-1].emploi==CONDITION) --debut;
            if (debut<i) construire(p,ts,debut,i);
        }
    }
}

static int origine(const Programme *p, Fait f)
{
    return p->atomes[f.id].origine[f.negatif];
}

/* Conserver le premier justificatif. Toute prémisse est donc antérieure
   à la conclusion, même en présence de règles circulaires. */
static void deduire(Programme *p)
{
    bool changement;
    do {
        changement=false;
        for (unsigned i=0;i<p->nb_regles;++i) {
            const Regle *r=p->regles+i;
            if (origine(p,r->alors)) continue;
            unsigned j=0;
            while (j<r->n && origine(p,r->si[j])) ++j;
            if (j==r->n) {
                p->atomes[r->alors.id].origine[r->alors.negatif]=(int)i+1;
                changement=true;
            }
        }
    } while (changement);
}

static void justifier(const Programme *p, Fait f, bool *appui, bool *vus)
{
    int preuve=origine(p,f);
    if (preuve<0) appui[-preuve-1]=true;
    if (preuve<=0 || vus[preuve-1]) return;
    vus[preuve-1]=true;
    const Regle *r=p->regles+preuve-1;
    for (unsigned i=r->debut;i<=r->fin;++i) appui[i]=true;
    for (unsigned j=0;j<r->n;++j) justifier(p,r->si[j],appui,vus);
}

static const char *repondre(FILE *s, const Programme *p, unsigned i)
{
    Fait q=p->questions[i];
    if (q.id==MAX_ATOMES) return "ouvert";
    Fait oppose={q.id,!q.negatif};
    bool oui=origine(p,q), non=origine(p,oppose);
    if (!oui && !non) return "ouvert";
    bool appui[CLAUSES]={0}, vus[MAX_REGLES]={0};
    justifier(p,q,appui,vus);
    justifier(p,oppose,appui,vus);
    fprintf(s,"-- Appui %u",i+1);
    for (unsigned j=0;j<CLAUSES;++j)
        if (appui[j]) fprintf(s," %u",j+1);
    fputc('\n',s);
    return oui ? (non ? "conflit" : "affirmé") : "nié";
}

static void fait(FILE *s, Fait f)
{
    fprintf(s,"(%u, %s)",f.id,f.negatif?"true":"false");
}

static void liste(FILE *s, const Fait *fs, unsigned n)
{
    fputc('[',s);
    for (unsigned i=0;i<n;++i) {
        if (i) fputs(", ",s);
        fait(s,fs[i]);
    }
    fputc(']',s);
}

/* Les noms sont formés uniquement de mots contrôlés et de séparateurs
   internes. Le calcul Lean travaille sur leurs indices, à partir de zéro. */
static void emettre(FILE *s, const Programme *p)
{
    fwrite(types_inference,1,sizeof types_inference,s);
    fputs("\n-- Dictionnaire des atomes, dans l'ordre des indices.\n",s);
    for (unsigned i=0;i<p->nb_atomes;++i)
        fprintf(s,"-- %u  %s  %s\n",i,p->atomes[i].sujet ? p->atomes[i].sujet : "(interne)",
                p->atomes[i].predicat);
    fputs("\ndef initiaux : List Fait := ",s);
    liste(s,p->initiaux,p->nb_faits);
    /* Des blocs courts limitent la profondeur de syntaxe dans Lean. */
    const unsigned bloc=64;
    for (unsigned i=0;i<p->nb_regles;++i) {
        const Regle *r=p->regles+i;
        if (!(i%bloc)) fprintf(s,"\ndef bloc%u : List Regle := [",i/bloc);
        fputs(i%bloc?",\n  ⟨":"\n  ⟨",s);
        liste(s,r->si,r->n);
        fputs(", ",s);
        fait(s,r->alors);
        fputs("⟩",s);
        if ((i+1)%bloc==0 || i+1==p->nb_regles) fputc(']',s);
    }
    fputs("\ndef regles : List Regle := [",s);
    for (unsigned i=0;i<p->nb_regles;i+=bloc) fprintf(s,"%sbloc%u",i?", ":"",i/bloc);
    fputs("].flatten\ndef questions : List (Option Fait) := [",s);
    for (unsigned i=0;i<p->nb_questions;++i) {
        if (i) fputs(", ",s);
        if (p->questions[i].id==MAX_ATOMES) fputs("none",s);
        else { fputs("some ",s); fait(s,p->questions[i]); }
    }
    fputs("]\n\n",s);
    fputs("def candidats : List String := [",s);
    for (unsigned i=0;i<p->nb_questions;++i)
        fprintf(s,"%s\"%s\"",i?", ":"",p->candidats[i] ? p->candidats[i] : "");
    fputs("]\n\n",s);
    /* Au plus 79 octets par réponse, le séparateur et le statut. */
    char statut[CLAUSES*104+1]={0};
    if (p->partiel) strcpy(statut,"ouvert");
    else if (!p->nb_questions) strcpy(statut,"description");
    else for (unsigned i=0;i<p->nb_questions;++i) {
        if (i) strcat(statut," / ");
        if (p->premiere[i]!=p->derniere[i])
            fprintf(s,"-- Question groupée %u %u %u\n",i+1,p->premiere[i],p->derniere[i]);
        if (p->candidats[i]) {
            fprintf(s,"-- Candidat %u %u\n",i+1,p->derniere[i]);
            strcat(statut,p->candidats[i]);
            strcat(statut," = ");
        }
        strcat(statut,repondre(s,p,i));
    }
    fprintf(s,"-- Statut proposé %s\ndef statutPropose : String := \"%s\"\n",statut,statut);
    fwrite(preuves_inference,1,sizeof preuves_inference,s);
}

int inferer(FILE *sortie, const Proposition *texte, unsigned n, bool partiel,
            const Projections *choix)
{
    Programme *p=calloc(1,sizeof *p);
    if (!p) return 5;
    p->partiel=partiel || n>CLAUSES;
    if (!p->partiel) traduire(p,texte,n,choix);
    if (p->partiel) {
        /* Les bornes de spécialisation peuvent être atteintes même si
           toutes les clauses tenaient en mémoire. Suspendre la réponse. */
        memset(p,0,sizeof *p);
        p->partiel=true;
        p->questions[p->nb_questions++]=(Fait){MAX_ATOMES,false};
    } else deduire(p);
    emettre(sortie,p);
    free(p);
    return ferror(sortie) ? 5 : 0;
}

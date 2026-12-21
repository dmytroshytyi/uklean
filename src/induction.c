/* Author : Dmytro Shytyi , date 21:12:2026 */
#include "exemples.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Synthèse énumérative par coût. Une colonne contient les valeurs d'un
   programme sur les exemples, puis sa prédiction sur la demande. Deux
   colonnes égales sont interchangeables pour toutes les opérations. */
enum { MAX_PROGRAMMES=24000, CASES=65536, COUT_MAX=3, BORNE=100000000 };
typedef struct {
    int32_t valeurs[17];
    unsigned a,b;
    char op;
} Programme;
typedef struct {
    Programme table[MAX_PROGRAMMES];
    unsigned index[CASES], n;
    Programme solutions[2];
    unsigned trouve;
} Recherche;

/* La limite des valeurs garantit que même le produit tient sur 64 bits. */
static bool composer(Programme *p, const Programme *a, const Programme *b, unsigned n)
{
    for (unsigned i=0;i<=n;++i) {
        int64_t x=a->valeurs[i],y=b->valeurs[i],v;
        switch (p->op) {
        case '+': v=x+y; break;
        case '-': v=x-y; break;
        case '*': v=x*y; break;
        case 'm': v=x<y?x:y; break;
        case 'M': v=x>y?x:y; break;
        default: return false;
        }
        if (v>BORNE || v< -BORNE) return false;
        p->valeurs[i]=(int32_t)v;
    }
    return true;
}

static bool inserer(Recherche *r, const Exemples *e, Programme p, bool garder)
{
    unsigned h=0;
    bool ok=true;
    for (unsigned i=0;i<=e->n;++i) {
        if (i<e->n && p.valeurs[i]!=(int32_t)e->sorties[i]) ok=false;
        h=31*h+(unsigned)p.valeurs[i];
    }
    if (ok && (!r->trouve || p.valeurs[e->n]!=r->solutions[0].valeurs[e->n]))
        r->solutions[r->trouve++]=p;
    if (!garder || r->trouve) return true;
    for (unsigned i=h%CASES;;i=(i+1)%CASES) {
        unsigned indice=r->index[i];
        if (!indice) {
            if (r->n==MAX_PROGRAMMES) return false;
            r->index[i]=r->n+1;
            r->table[r->n++]=p;
            return true;
        }
        if (!memcmp(r->table[indice-1].valeurs,p.valeurs,(e->n+1)*sizeof(int32_t))) return true;
    }
}

static bool chercher(Recherche *r, const Exemples *e)
{
    for (unsigned i=0;i<e->arite+11 && r->trouve<2;++i) {
        Programme p={.op=i<e->arite?'x':'#',.a=i<e->arite?i:i-e->arite};
        for (unsigned j=0;j<=e->n;++j)
            p.valeurs[j]=(int32_t)(p.op=='#'?p.a:j==e->n?e->demande[i]:e->entrees[j][i]);
        if (!inserer(r,e,p,true)) return false;
    }
    unsigned debut[COUT_MAX+2]={0,r->n};
    for (unsigned cout=1;cout<=COUT_MAX && !r->trouve;++cout) {
        for (unsigned g=0;g<cout;++g) {
            unsigned d=cout-1-g;
            for (unsigned a=debut[g];a<debut[g+1];++a)
                for (unsigned b=debut[d];b<debut[d+1];++b)
                    for (const char *op="+-*mM";*op;++op) {
                        if (*op!='-' && a>b) continue;
                        Programme p={.op=*op,.a=a,.b=b};
                        if (!composer(&p,r->table+a,r->table+b,e->n)) continue;
                        if (!inserer(r,e,p,cout<COUT_MAX)) return false;
                        if (r->trouve==2) return true;
                    }
        }
        debut[cout+1]=r->n;
    }
    return r->trouve!=0;
}

static void expression(FILE *f, const Recherche *r, const Programme *p)
{
    if (p->op=='x') fprintf(f,"_x%u",p->a+1);
    else if (p->op=='#') fprintf(f,"%u",p->a);
    else {
        bool borne=p->op=='m' || p->op=='M';
        fputc('(',f);
        if (borne) fputs(p->op=='m'?"min ":"max ",f);
        expression(f,r,r->table+p->a);
        if (borne) fputc(' ',f);
        else fprintf(f," %c ",p->op);
        expression(f,r,r->table+p->b);
        fputc(')',f);
    }
}

static void appliquer(FILE *f, unsigned modele, unsigned n, const unsigned *x)
{
    fprintf(f,"regle%u",modele);
    for (unsigned i=0;i<n;++i) fprintf(f," %u",x[i]);
}

/* Lean vérifie chaque observation. La prédiction est conditionnelle à la
   règle retenue. Un ensemble fini d'exemples ne prouve pas une loi. */
static int emettre(FILE *f, const Exemples *e, const Recherche *r)
{
    fputs("-- Author : Dmytro Shytyi , date 21:12:2026\nimport Std\n\nnamespace Synthese\n"
          "-- Hypothèses minimales dans la grammaire choisie.\n",f);
    for (unsigned j=1;j<=r->trouve;++j) {
        const Programme *p=&r->solutions[j-1];
        fprintf(f,"def regle%u (",j);
        for (unsigned k=1;k<=e->arite;++k) fprintf(f,"%s_x%u",k>1?" ":"",k);
        fputs(" : Int) : Int := ",f);
        expression(f,r,p);
        fputs("\n\n",f);
        for (unsigned i=0;i<e->n;++i) {
            fprintf(f,"theorem exemple%u_%u : ",j,i+1);
            appliquer(f,j,e->arite,e->entrees[i]);
            fprintf(f," = %u := by decide +kernel\n",e->sorties[i]);
        }
        fprintf(f,"def proposition%u := ",j);
        appliquer(f,j,e->arite,e->demande);
        fprintf(f,"\ntheorem controle%u : proposition%u = %d := by decide +kernel\n\n",j,j,p->valeurs[e->n]);
    }
    if (r->trouve==2)
        fputs("theorem ambiguite : proposition1 ≠ proposition2 := by decide +kernel\n",f);
    for (unsigned j=1;j<=r->trouve;++j) fprintf(f,"#eval proposition%u\n",j);
    fputs("end Synthese\n",f);
    return ferror(f)?5:0;
}

int induire(const char *texte, size_t taille, Ligne *f, FILE *sortie)
{
    Exemples e={0};
    int code=lire_exemples(texte,taille,&e);
    if (code) return code;
    if (e.n<2 || e.n>16 || !e.arite || e.arite>4) return 3;
    Recherche *r=calloc(1,sizeof *r);
    if (!r) return 5;
    if (!chercher(r,&e)) code=3;
    else {
        snprintf(f->texte,sizeof f->texte,"?synthese %u %d %d",r->trouve,
                 r->solutions[0].valeurs[e.n],r->solutions[r->trouve-1].valeurs[e.n]);
        if (sortie) code=emettre(sortie,&e,r);
    }
    free(r);
    return code;
}

/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_pareto.h"
#include <inttypes.h>

static const unsigned char preuve[]={
#include "pareto.inc"
    0
};

static void nombre(FILE *f, Rat v)
{
    fprintf(f,"%" PRId64,v.n);
    if (v.d!=1) fprintf(f,"/%" PRId64,v.d);
}

static void liste(FILE *f, const Rat *v, unsigned n)
{
    fputc('[',f);
    for (unsigned j=0;j<n;++j) {
        if (j) fputs(", ",f);
        nombre(f,v[j]);
    }
    fputc(']',f);
}

static void expr(FILE *f, const ProgrammePareto *p, CalculPareto e)
{
    unsigned a=e.a,b=e.b;
    switch (e.op) {
        case '#': nombre(f,e.k); break;
        case 't': fprintf(f,"table%u[i]!",a); break;
        case 'x': {
            AxePareto x=p->axes[a];
            nombre(f,x.origine);
            fputs(" + (",f);
            nombre(f,x.pas);
            fprintf(f,") * ((i / %u %% %u : Nat) : Rat)",x.rang,x.taille);
            break;
        }
        case '~': fprintf(f,"-_v%u",a); break;
        case '^': fprintf(f,"_v%u ^ %u",a,b); break;
        case 'a': fprintf(f,"if _v%u < 0 then -_v%u else _v%u",a,a,a); break;
        case 'm': case 'M': fprintf(f,"%s _v%u _v%u",e.op=='m'?"min":"max",a,b); break;
        default: fprintf(f,"_v%u %c _v%u",a,e.op,b);
    }
}

static const char *relation(char op)
{
    switch (op) {
        case '<': return "<";
        case '>': return ">";
        case 'L': return "≤";
        case 'G': return "≥";
        case '!': return "≠";
        default: return "=";
    }
}

static void modele(FILE *f, const ProgrammePareto *p)
{
    for (unsigned j=0;j<p->nt;++j) {
        fprintf(f,"def table%u : List Rat := ",j);
        liste(f,p->tables[j],p->taille);
        fprintf(f,"\ntheorem taille%u : table%u.length = %u := by decide +kernel\n",j,j,p->taille);
    }
    fprintf(f,"def calcul (%s : Nat) : Bool × Option Point :=\n  let c0 := true\n",p->na?"i":"_i");
    unsigned k=0,divisions=0;
    for (unsigned j=1;j<=p->n;++j) {
        CalculPareto e=p->calculs[j];
        fprintf(f,"  let _v%u : Rat := ",j);
        expr(f,p,e);
        fputc('\n',f);
        if (e.op=='/')
            fprintf(f,"  let d%u := !c%u || decide (_v%u ≠ 0)\n",++divisions,k,e.b);
        while (k<p->nc && p->conditions[k].fin==j) {
            ConditionPareto c=p->conditions[k];
            fprintf(f,"  let c%u := c%u && decide (_v%u %s _v%u)\n",k+1,k,c.a,relation(c.op),c.b);
            ++k;
        }
    }
    fputs("  (true",f);
    for (unsigned j=1;j<=divisions;++j) fprintf(f," && d%u",j);
    fprintf(f,", if c%u then some ([",k);
    for (unsigned j=0;j<p->na;++j) fprintf(f,"%s_v%u",j?", ":"",p->axes[j].ref);
    fputs("], [",f);
    for (unsigned j=0;j<p->nb;++j) fprintf(f,"%s_v%u",j?", ":"",p->cibles[j]);
    fprintf(f,"]) else none)\n"
              "def lignes := (List.range %u).map calcul\n"
              "theorem domaine : lignes.all Prod.fst = true := by decide +kernel\n"
              "def admissibles := lignes.filterMap Prod.snd\n",p->taille);
}

int preuve_pareto(FILE *f, const ProgrammePareto *p, const FrontPareto *front)
{
    fputs((const char *)preuve,f);
    fputs("\nnamespace Pareto\n-- Axes",f);
    for (unsigned i=0;i<p->na;++i) fprintf(f," %s",p->axes[i].nom);
    fputs("\n-- Critères",f);
    for (unsigned i=0;i<p->nb;++i) fprintf(f," %c",p->sens[i]);
    fprintf(f,"\n-- Grille %u\n",p->taille);
    modele(f,p);
    fputs("def reponse : List Point := [\n",f);
    for (unsigned i=0;i<front->n;++i) {
        fputs("  (",f);
        liste(f,front->points[i].x,p->na);
        fputs(", ",f);
        liste(f,front->points[i].y,p->nb);
        fputs(i+1==front->n?")\n":"),\n",f);
    }
    fputs("]\n",f);
    if (p->enumerer)
        fputs("theorem evaluations : admissibles = reponse := by decide +kernel\n",f);
    else {
        fputs("def domine (a b : Point) : Bool :=\n"
              "  let u := a.2\n  let v := b.2\n",f);
        for (unsigned j=0;j<p->nb;++j)
            fprintf(f,"  decide (u[%u]! %s v[%u]!) &&\n",j,p->sens[j]=='+'?"≥":"≤",j);
        fputs("  !(u == v)\n"
              "theorem couverture : admissibles.filter (libre domine reponse) = reponse := by decide +kernel\n"
              "theorem nonDomination : reponse.all (libre domine admissibles) = true := by decide +kernel\n"
              "theorem optimalite : admissibles.filter (libre domine admissibles) = reponse :=\n"
              "  certifier domine admissibles reponse couverture nonDomination\n",f);
    }
    fputs("#eval IO.println (rendre reponse)\nend Pareto\n",f);
    return ferror(f)?5:0;
}

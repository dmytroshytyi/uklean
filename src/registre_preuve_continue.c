/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "registre_continu.h"
#include <inttypes.h>

static const unsigned char preuve[]={
#include "continu.inc"
    0
};

static void nombre(FILE *f, Rat x)
{
    fprintf(f,"%" PRId64,x.n);
    if (x.d!=1) fprintf(f,"/%" PRId64,x.d);
}

static void points(FILE *f, const Rat *x, unsigned n)
{
    fputc('[',f);
    for (unsigned j=0;j<n;++j) {
        if (j) fputs(", ",f);
        nombre(f,x[j]);
    }
    fputc(']',f);
}

static void instruction(FILE *f, CalculPareto e)
{
    unsigned a=e.a,b=e.b;
    if (e.op=='-' && a==b) { fprintf(f,"differenceIdentique _v%u",a); return; }
    if (e.op=='*' && a==b) { fprintf(f,"puissance _v%u 2",a); return; }
    switch (e.op) {
        case 'x': fprintf(f,"axe %u",a); break;
        case '#': fputs("constante (",f); nombre(f,e.k); fputc(')',f); break;
        case '+': fprintf(f,"plus _v%u _v%u",a,b); break;
        case '-': fprintf(f,"plus _v%u (oppose _v%u)",a,b); break;
        case '*': fprintf(f,"fois _v%u _v%u",a,b); break;
        case '/': fprintf(f,"fois _v%u (inverse _v%u)",a,b); break;
        case 'a': fprintf(f,"module _v%u",a); break;
        case '~': fprintf(f,"oppose _v%u",a); break;
        case 'm': fprintf(f,"petit _v%u _v%u",a,b); break;
        case 'M': fprintf(f,"grand _v%u _v%u",a,b); break;
        case '^': fprintf(f,"puissance _v%u %u",a,b); break;
    }
}

static void ecrire_plan(FILE *f, const Coupe *plan, unsigned i)
{
    if (!plan[i].gauche) { fputs("Plan.fin",f); return; }
    fprintf(f,"(Plan.coupe %u ",plan[i].axe);
    ecrire_plan(f,plan,plan[i].gauche);
    fputc(' ',f);
    ecrire_plan(f,plan,plan[i].gauche+1);
    fputc(')',f);
}

int prouver_optimum(FILE *f, const ProgrammePareto *p, const Optimum *r,
                    const Coupe *plan, const CertificatVariation *v)
{
    bool maximum=p->sens[0]=='+';
    fputs((const char *)preuve,f);
    fputs("\nnamespace Continu\n-- Axes",f);
    for (unsigned j=0;j<p->na;++j) fprintf(f," %s",p->axes[j].nom);
    fprintf(f,"\n-- Sens %c\n-- Boîtes %u\ndef domaine : List I := [",p->sens[0],r->feuilles);
    for (unsigned j=0;j<p->na;++j) {
        if (j) fputs(", ",f);
        fputs("⟨",f);
        nombre(f,p->axes[j].origine);
        fputs(", ",f);
        nombre(f,p->bornes[j]);
        fputs(", true⟩",f);
    }
    fputs("]\n",f);
    if (v) v->ecrire(f,p,v->lip);
    else {
        fputs("def objectif : Formule :=\n",f);
        for (unsigned j=1;j<=p->n;++j) {
            fprintf(f,"  let _v%u := ",j);
            instruction(f,p->calculs[j]);
            fputc('\n',f);
        }
        fprintf(f,"  _v%u\n",p->cibles[0]);
    }
    fputs("def partition : Plan := ",f);
    ecrire_plan(f,plan,0);
    fputs("\ndef tolerance : Rat := ",f);
    nombre(f,p->tolerance);
    fputs("\ndef bas : Rat := ",f);
    nombre(f,r->optimum.bas);
    fputs("\ndef haut : Rat := ",f);
    nombre(f,r->optimum.haut);
    fputs("\ndef choix : List Rat := ",f);
    points(f,r->position,p->na);
    fputs("\ndef reponse : List Point := [\n  (",f);
    points(f,r->position,p->na);
    Rat limites[]={r->optimum.bas,r->optimum.haut};
    fputs(", ",f);
    points(f,limites,2);
    fputs(")\n]\n"
          "theorem temoin : Dans (coord choix) (boite domaine) := inclus (by decide +kernel)\n"
          "theorem precision : 0 < tolerance ∧ bas ≤ haut ∧ haut - bas ≤ tolerance := by decide +kernel\n"
          "theorem affichage : reponse = [(choix, [bas, haut])] := by decide +kernel\n",f);
    fprintf(f,"theorem atteint : objectif.valeur (coord choix) = %s := by decide +kernel\n"
              "theorem controle : couverture %s (boite domaine) partition = true := by decide +kernel\n"
              "theorem optimalite (x : Position) (hx : Dans x (boite domaine)) :\n"
              "    %s := %s controle hx\n",maximum?"bas":"haut",
              maximum?"(oppose objectif) (-haut)":"objectif bas",
              maximum?"objectif.valeur x ≤ haut":"bas ≤ objectif.valeur x",
              maximum?"maximum":"partout");
    fprintf(f,"theorem extensionContinue (v : Nat → Rat) (hv : Approche (boite domaine) objectif v) :\n"
              "    ∀ e : Rat, 0 < e → ∃ k : Nat, ∀ n ≥ k, %s :=\n"
              "  %s optimalite v hv\n",maximum?"v n ≤ haut + e":"bas - e ≤ v n",
              maximum?"limiteSup":"limiteInf");
    fputs("#eval IO.println (rendre reponse)\nend Continu\n",f);
    return ferror(f)?5:0;
}

/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "apprentissage.h"
#include <inttypes.h>

static const unsigned char preuve[]={
#include "variation.inc"
    0
};

static void nombre(FILE *f, Rat x)
{
    fprintf(f,"%" PRId64,x.n);
    if (x.d!=1) fprintf(f,"/%" PRId64,x.d);
}

static void instruction(FILE *f, CalculPareto e)
{
    unsigned a=e.a,b=e.b;
    if (e.op=='-' && a==b) { fprintf(f,"annule _v%u",a); return; }
    if (e.op=='*' && a==b) { fprintf(f,"exposant _v%u 2",a); return; }
    switch (e.op) {
        case 'x': fprintf(f,"variableI %u",a); break;
        case '#': fputs("nombre (",f); nombre(f,e.k); fputc(')',f); break;
        case '+': fprintf(f,"somme _v%u _v%u",a,b); break;
        case '-': fprintf(f,"somme _v%u (neg _v%u)",a,b); break;
        case '*': fprintf(f,"produit _v%u _v%u",a,b); break;
        case '/': fprintf(f,"produit _v%u (reciproque _v%u)",a,b); break;
        case 'a': fprintf(f,"absolu _v%u",a); break;
        case '~': fprintf(f,"neg _v%u",a); break;
        case 'm': fprintf(f,"petitR _v%u _v%u",a,b); break;
        case 'M': fprintf(f,"grandR _v%u _v%u",a,b); break;
        case '^': fprintf(f,"exposant _v%u %u",a,b); break;
    }
}

void preuve_variation(FILE *f, const ProgrammePareto *p, Rat lip)
{
    fputs("end Continu\n",f);
    fputs((const char *)preuve,f);
    fputs("\ndef regle : Regle :=\n",f);
    for (unsigned j=1;j<=p->n;++j) {
        fprintf(f,"  let _v%u := ",j);
        instruction(f,p->calculs[j]);
        fputc('\n',f);
    }
    fprintf(f,"  _v%u\ndef majorant : Rat := ",p->cibles[0]);
    nombre(f,lip);
    fputs("\nend Variation\nnamespace Continu\nopen Variation\ndef objectif : Formule := regle.f\n"
          "theorem valeurL : regle.lip (boite domaine) = majorant := by decide +kernel\n"
          "theorem variation (x y : Position) (r : Rat) (hx : Dans x (boite domaine))\n"
          "    (hy : Dans y (boite domaine)) (hr : 0 ≤ r) (h : ∀ i, Ecart (x i) (y i) r) :\n"
          "    Ecart (objectif.valeur x) (objectif.valeur y) (majorant * r) := by\n"
          "  rw [← valeurL]\n"
          "  exact regle.preuve _ x y r hx hy hr h (by decide +kernel)\n",f);
}

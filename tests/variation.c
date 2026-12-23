/* Author : Dmytro Shytyi , date 23:12:2026 */
#include "optimisation_continue.h"
#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <string.h>

static void verifier(const char *texte, Rat l)
{
    VariationAutomatique v;
    assert(uklean_variation_expression(texte,strlen(texte),&v)==CONTINU_OK);
    assert(rat_egal(v.lipschitz,l));
}

int main(void)
{
    assert(setlocale(LC_CTYPE,"C.UTF-8"));
    const char *f="Знайди глобальний мінімум 100*(y-x^2)^2+(1-x)^2 для x від -3 до 4 і y від -3 до 4?";
    VariationAutomatique v;
    assert(uklean_variation_expression(f,strlen(f),&v)==CONTINU_OK);
    assert(v.dimensions==2 && rat_egal(v.lipschitz,rat(34208,1)));
    assert(rat_egal(v.image.bas,rat(0,1)) && rat_egal(v.image.haut,rat(36116,1)));
    Optimum r={0};
    assert(uklean_optimiser_expression(f,strlen(f),1,&r)==CONTINU_OK);
    assert(r.feuilles==1 && rat_egal(r.position[0],rat(1,1)) && rat_egal(r.position[1],rat(1,1)));
    assert(rat_egal(r.optimum.bas,rat(0,1)) && rat_egal(r.optimum.haut,r.optimum.bas));
    verifier("Знайди глобальний максимум мін(модуль(x); x^3) для x від -2 до 1?",rat(12,1));
    verifier("Знайди глобальний максимум 2/x для x від -4 до -2?",rat(1,2));
    verifier("Знайди глобальний мінімум x-x для x від 0 до 1?",rat(0,1));
    verifier("Знайди глобальний мінімум x*x для x від -3 до 1?",rat(6,1));
    verifier("Знайди глобальний мінімум x^0 для x від -3 до 1?",rat(0,1));
    verifier("Знайди глобальний мінімум макс(-x; x/(x+1)) для x від 0 до 1?",rat(2,1));
    f="Знайди глобальний максимум 1/(x-0,3) для x від 0 до 1?";
    assert(uklean_variation_expression(f,strlen(f),&v)==CONTINU_INDEFINI);
    assert(v.dimensions==2);
    f="Знайди глобальний мінімум (x^2-2)^2 для x від 0 до 2 з точністю 0,001?";
    assert(uklean_optimiser_expression(f,strlen(f),0,&r)==CONTINU_INVALIDE);
    assert(uklean_optimiser_expression(f,strlen(f),1,&r)==CONTINU_LIMITE);
    assert(rat_egal(r.position[0],rat(1,1)));
    assert(uklean_optimiser_expression(f,strlen(f),256,&r)==CONTINU_OK);
    assert(r.feuilles>1 && rat_egal(r.position[0],rat(45,32)));
    assert(uklean_variation_expression(NULL,0,&v)==CONTINU_INVALIDE);
    assert(uklean_optimiser_expression(f,strlen(f),1,NULL)==CONTINU_INVALIDE);
    puts("Variation automatique et optimisation exacte vérifiées.");
    return 0;
}
